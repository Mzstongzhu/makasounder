package com.makasounder.mcmusic

import javazoom.jl.decoder.JavaLayerException
import javazoom.jl.player.AudioDeviceBase
import javazoom.jl.player.Player
import net.minecraft.client.Minecraft
import java.io.BufferedInputStream
import java.nio.file.Files
import java.nio.file.Path
import javax.sound.sampled.AudioFormat
import javax.sound.sampled.AudioSystem
import javax.sound.sampled.DataLine
import javax.sound.sampled.FloatControl
import javax.sound.sampled.SourceDataLine

/**
 * 音频播放引擎。
 *
 * JDK 自带的 Java Sound 不包含 MP3 解码器，因此 MP3 用 JLayer 解码
 * （由 mod 自带，不依赖其他模组），WAV 等格式走 Java Sound。
 *
 * 输出使用独立的 SourceDataLine，不受游戏音量影响。
 */
object MusicPlayer {

    enum class State { STOPPED, PLAYING, PAUSED }

    @Volatile private var state: State = State.STOPPED
    private var line: SourceDataLine? = null
    private var thread: Thread? = null
    private var mp3Player: Player? = null

    @Volatile private var currentPath: Path? = null
    @Volatile private var volume: Float = 0.7f
    @Volatile private var stopRequested = false
    @Volatile private var pauseRequested = false
    @Volatile private var progress: Float = 0f

    /** 最近一次播放失败的原因，供界面显示 */
    @Volatile var lastError: String? = null

    private fun log(msg: String) = println("[MAKASOUNDER/Player] $msg")

    val isPlaying: Boolean get() = state == State.PLAYING
    val isPaused: Boolean get() = state == State.PAUSED
    val current: Path? get() = currentPath
    val progressRatio: Float get() = progress

    private fun gainFor(v: Float): Float =
        if (v <= 0.0001f) -80f
        else (20.0 * kotlin.math.log10(v.toDouble())).toFloat().coerceIn(-80f, 6f)

    fun setVolume(v: Float) {
        volume = v.coerceIn(0f, 1f)
        runCatching {
            val dl = line ?: return@runCatching
            val c = dl.getControl(FloatControl.Type.MASTER_GAIN) as FloatControl
            c.value = gainFor(volume)
        }
    }

    /** JLayer 输出设备：把解码后的 PCM 写入我们自己的 SourceDataLine */
    private class MksAudioDevice(
        private val gain: Float,
        private val shouldStop: () -> Boolean,
        private val shouldPause: () -> Boolean,
    ) : AudioDeviceBase() {
        var dl: SourceDataLine? = null
        private var bytes = ByteArray(0)

        /**
         * openImpl 时解码器还没解出第一帧，采样率/声道数都是 0，
         * 因此这里不做任何事，等第一次 write 时再懒建输出线。
         */
        override fun openImpl() = Unit

        /** 首次写入时按解码器实际输出参数建立输出线 */
        private fun ensureLine(): SourceDataLine? {
            dl?.let { return it }
            val decoder = getDecoder() ?: return null
            val freq = decoder.outputFrequency
            val channels = decoder.outputChannels
            if (freq <= 0 || channels <= 0) return null
            val format = AudioFormat(freq.toFloat(), 16, channels, true, false)
            val info = DataLine.Info(SourceDataLine::class.java, format)
            val l = AudioSystem.getLine(info) as SourceDataLine
            l.open(format)
            runCatching {
                val c = l.getControl(FloatControl.Type.MASTER_GAIN) as FloatControl
                c.value = gain
            }
            l.start()
            dl = l
            return l
        }

        override fun write(buf: ShortArray, off: Int, len: Int) {
            val l = ensureLine() ?: return
            while (shouldPause() && !shouldStop()) Thread.sleep(30)
            if (shouldStop()) return
            val need = len * 2
            if (bytes.size < need) bytes = ByteArray(need)
            var i = 0
            for (k in off until off + len) {
                val v = buf[k].toInt()
                bytes[i++] = (v and 0xFF).toByte()
                bytes[i++] = ((v shr 8) and 0xFF).toByte()
            }
            l.write(bytes, 0, need)
        }

        override fun flushImpl() {
            runCatching { dl?.flush() }
        }

        override fun closeImpl() {
            runCatching { dl?.stop() }
            runCatching { dl?.close() }
            dl = null
        }

        override fun getPosition(): Int = runCatching { dl?.framePosition ?: 0 }.getOrDefault(0)
    }

    fun play(path: Path) {
        stop()
        log("play: $path")
        if (!Files.exists(path)) {
            log("missing file")
            return
        }
        currentPath = path
        lastError = null
        stopRequested = false
        pauseRequested = false
        state = State.PLAYING
        progress = 0f

        thread = Thread({
            var failed = false
            try {
                if (path.fileName.toString().lowercase().endsWith(".mp3")) {
                    playMp3(path)
                } else {
                    playWithJavaSound(path)
                }
            } catch (t: Throwable) {
                failed = true
                log("FAILED: ${t::class.java.simpleName}: ${t.message}")
                t.printStackTrace()
            } finally {
                runCatching { line?.stop() }
                runCatching { line?.close() }
                line = null
                mp3Player = null
                val wasStopped = stopRequested
                stopRequested = true
                if (failed) {
                    // 解码/设备出错时不要自动切歌，否则会连续跳到底
                    log("playback failed, stopping instead of skipping")
                    progress = 0f
                    state = State.STOPPED
                    lastError = "播放失败：${path.fileName}"
                } else if (!wasStopped) {
                    log("track ended, advancing")
                    progress = 0f
                    state = State.STOPPED
                    Minecraft.getInstance().execute { MusicController.onTrackFinished() }
                } else {
                    state = State.STOPPED
                }
            }
        }, "MKS-Audio").apply {
            isDaemon = true
            start()
        }
    }

    private fun openLine(format: AudioFormat): SourceDataLine {
        val info = DataLine.Info(SourceDataLine::class.java, format)
        val dl = AudioSystem.getLine(info) as SourceDataLine
        dl.open(format)
        runCatching {
            val c = dl.getControl(FloatControl.Type.MASTER_GAIN) as FloatControl
            c.value = gainFor(volume)
        }
        dl.start()
        return dl
    }

    private fun playMp3(path: Path) {
        val device = MksAudioDevice(gainFor(volume), { stopRequested }, { pauseRequested })

        BufferedInputStream(Files.newInputStream(path), 64 * 1024).use { input ->
            val player = Player(input, device)
            mp3Player = player
            log("jlayer started")
            // 分段播放以便响应暂停/停止
            while (!stopRequested && !player.isComplete) {
                if (!player.play(1)) break
                // 输出线是在首次 write 时创建的，这里同步给音量控制用
                line = device.dl
            }
            line = device.dl
            mp3Player = null
        }
    }

    private fun playWithJavaSound(path: Path) {
        val stream = AudioSystem.getAudioInputStream(path.toFile())
        val base = stream.format
        val pcm = if (base.encoding == AudioFormat.Encoding.PCM_SIGNED) base
        else AudioFormat(AudioFormat.Encoding.PCM_SIGNED, base.sampleRate, 16, base.channels,
            base.channels * 2, base.sampleRate, false)
        val decoded = if (base.encoding == AudioFormat.Encoding.PCM_SIGNED) stream
        else AudioSystem.getAudioInputStream(pcm, stream)

        val dl = openLine(pcm)
        line = dl
        val total = runCatching { decoded.frameLength * pcm.frameSize }.getOrDefault(-1L)
        val buffer = ByteArray(8192)
        var written = 0L
        while (!stopRequested) {
            if (pauseRequested) {
                if (state == State.PLAYING) {
                    dl.stop()
                    state = State.PAUSED
                }
                Thread.sleep(40)
                continue
            } else if (state == State.PAUSED) {
                dl.start()
                state = State.PLAYING
            }
            val read = decoded.read(buffer, 0, buffer.size)
            if (read <= 0) break
            dl.write(buffer, 0, read)
            written += read
            if (total > 0) progress = (written.toFloat() / total).coerceIn(0f, 1f)
        }
        runCatching { decoded.close() }
    }

    fun pause() {
        if (state == State.PLAYING) {
            pauseRequested = true
            state = State.PAUSED
        }
    }

    fun resume() {
        if (state == State.PAUSED) {
            pauseRequested = false
            state = State.PLAYING
        }
    }

    fun togglePause() {
        when (state) {
            State.PLAYING -> pause()
            State.PAUSED -> resume()
            else -> MusicController.playCurrentOrFirst()
        }
    }

    fun stop() {
        stopRequested = true
        pauseRequested = false
        runCatching { mp3Player?.close() }
        mp3Player = null
        runCatching { line?.flush() }
        runCatching { line?.stop() }
        thread?.let { runCatching { it.join(600) } }
        thread = null
        state = State.STOPPED
        progress = 0f
    }

    fun seekTo(ratio: Float) {
        // 解码流不支持精确定位，这里仅更新进度显示
        progress = ratio.coerceIn(0f, 1f)
    }
}
