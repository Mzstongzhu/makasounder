package com.makasounder.mcmusic

import java.nio.file.Path
import kotlin.random.Random

/**
 * 播放列表与播放模式控制。
 *
 * 播放模式：
 *   SEQUENCE    顺序播放
 *   REPEAT_ONE  单曲循环
 *   SHUFFLE     随机播放
 *   SMART       伪随机（iPod 风格，避开最近播放）
 */
object MusicController {

    enum class Mode(val displayName: String) {
        SEQUENCE("顺序播放"),
        REPEAT_ONE("单曲循环"),
        SHUFFLE("随机播放"),
        SMART("伪随机"),
    }

    private val playlist = mutableListOf<Path>()
    private var index = -1
    private val recent = ArrayDeque<Path>()
    private val recentLimit = 20

    var mode: Mode = Mode.SEQUENCE
        private set

    val currentIndex: Int get() = index
    val size: Int get() = playlist.size
    fun tracks(): List<Path> = playlist.toList()
    fun currentTrack(): Path? = playlist.getOrNull(index)

    fun setMode(newMode: Mode) {
        mode = newMode
    }

    fun cycleMode() {
        mode = Mode.entries[(mode.ordinal + 1) % Mode.entries.size]
    }

    /** 重新扫描本地音乐并替换播放列表 */
    fun reloadLocal() {
        val found = MksPaths.scanLocalMusic()
        playlist.clear()
        playlist.addAll(found)
        if (index >= playlist.size) index = -1
    }

    fun setPlaylist(paths: List<Path>) {
        playlist.clear()
        playlist.addAll(paths)
        index = -1
        recent.clear()
    }

    fun playAt(i: Int) {
        if (i !in playlist.indices) return
        index = i
        val track = playlist[i]
        remember(track)
        MusicPlayer.play(track)
    }

    fun playCurrentOrFirst() {
        if (playlist.isEmpty()) {
            reloadLocal()
            if (playlist.isEmpty()) return
        }
        if (index !in playlist.indices) index = 0
        playAt(index)
    }

    private fun remember(path: Path) {
        recent.remove(path)
        recent.addLast(path)
        while (recent.size > recentLimit) recent.removeFirst()
    }

    fun next() {
        if (playlist.isEmpty()) return
        val target = when (mode) {
            Mode.SEQUENCE, Mode.REPEAT_ONE -> (index + 1).mod(playlist.size)
            Mode.SHUFFLE -> {
                if (playlist.size == 1) 0
                else generateSequence { Random.nextInt(playlist.size) }.first { it != index }
            }
            Mode.SMART -> smartNext()
        }
        playAt(target)
    }

    fun previous() {
        if (playlist.isEmpty()) return
        val target = if (index <= 0) playlist.size - 1 else index - 1
        playAt(target)
    }

    /** iPod 式伪随机：优先挑最近没放过的 */
    private fun smartNext(): Int {
        if (playlist.size == 1) return 0
        val candidates = playlist.indices.filter { it != index }
        val unplayed = candidates.filter { playlist[it] !in recent }
        val pool = unplayed.ifEmpty { candidates }
        return pool.random()
    }

    /** 由 MusicPlayer 在自然播放结束时回调 */
    fun onTrackFinished() {
        when (mode) {
            Mode.REPEAT_ONE -> playAt(index.coerceAtLeast(0))
            else -> next()
        }
    }

    fun togglePlayPause() {
        if (MusicPlayer.isPlaying || MusicPlayer.isPaused) {
            MusicPlayer.togglePause()
        } else {
            playCurrentOrFirst()
        }
    }

    fun shutdown() {
        MusicPlayer.stop()
    }
}
