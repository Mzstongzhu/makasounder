package com.makasounder.mcmusic

import net.minecraft.client.Minecraft
import net.minecraft.client.gui.GuiGraphicsExtractor
import net.minecraft.client.gui.components.Button
import net.minecraft.client.gui.components.EditBox
import net.minecraft.client.gui.screens.Screen
import net.minecraft.client.input.MouseButtonEvent
import net.minecraft.network.chat.Component
import java.nio.file.Path

/**
 * 游戏内音乐界面。
 *
 * 顶部可搜索服务器曲库；列表展示本地或在线曲目，单击播放。
 */
class MusicScreen : Screen(Component.literal("MAKASOUNDER")) {

    private val localTracks = mutableListOf<Path>()
    private val remoteTracks = mutableListOf<MusicRemote.Track>()
    private var showingRemote = false

    private var searchBox: EditBox? = null
    private var statusText: String = ""

    private var listX = 0
    private var listY = 0
    private var listW = 0
    private var listH = 0
    private var scroll = 0

    override fun init() {
        localTracks.clear()
        localTracks.addAll(MksPaths.scanLocalMusic())

        val panelW = minOf(420, width - 40)
        listX = (width - panelW) / 2
        listY = 60
        listW = panelW
        listH = height - listY - 60

        val box = EditBox(font, listX, 34, panelW - 70, 18, Component.literal("搜索"))
        box.value = ""
        searchBox = box
        addRenderableWidget(box)

        addRenderableWidget(
            Button.builder(Component.literal("搜索服务器")) {
                val q = searchBox?.value?.trim().orEmpty()
                if (q.isNotEmpty()) doSearch(q)
            }.bounds(listX + panelW - 64, 34, 64, 18).build()
        )

        val btnY = height - 46
        addRenderableWidget(
            Button.builder(Component.literal(if (showingRemote) "本地" else "服务器")) {
                showingRemote = !showingRemote
                rebuildWidgets()
            }.bounds(listX, btnY, 56, 20).build()
        )
        addRenderableWidget(
            Button.builder(Component.literal("播放/暂停")) {
                MusicController.togglePlayPause()
            }.bounds(listX + 60, btnY, 72, 20).build()
        )
        addRenderableWidget(
            Button.builder(Component.literal("上一首")) {
                MusicController.previous()
            }.bounds(listX + 136, btnY, 56, 20).build()
        )
        addRenderableWidget(
            Button.builder(Component.literal("下一首")) {
                MusicController.next()
            }.bounds(listX + 196, btnY, 56, 20).build()
        )
        addRenderableWidget(
            Button.builder(Component.literal(MusicController.mode.displayName)) {
                MusicController.cycleMode()
                rebuildWidgets()
            }.bounds(listX + listW - 84, btnY, 84, 20).build()
        )
    }

    private fun doSearch(query: String) {
        if (!MusicRemote.configured) {
            statusText = "未配置服务器，请编辑 mods/mksdr/remotemusic.ini"
            return
        }
        statusText = "搜索中..."
        Thread({
            val result = MusicRemote.search(query)
            Minecraft.getInstance().execute {
                remoteTracks.clear()
                remoteTracks.addAll(result)
                showingRemote = true
                statusText = if (result.isEmpty()) "没有结果" else "找到 ${result.size} 首"
            }
        }, "MKS-Search").apply { isDaemon = true }.start()
    }

    override fun extractRenderState(graphics: GuiGraphicsExtractor, mouseX: Int, mouseY: Int,
                                    delta: Float) {
        val titleText = title.string
        graphics.text(font, titleText, (width - font.width(titleText)) / 2, 14,
            0xFFFFFFFF.toInt(), true)

        graphics.fill(listX - 2, listY - 2, listX + listW + 2, listY + listH + 2,
            0x80000000.toInt())

        if (showingRemote) {
            if (remoteTracks.isEmpty()) {
                graphics.text(font, "输入关键词后点击「搜索服务器」", listX + 4, listY + 4,
                    0xFFAAAAAA.toInt(), false)
            } else {
                var y = listY + 4
                for (t in remoteTracks.drop(scroll)) {
                    if (y > listY + listH - 12) break
                    val line = "${t.title} - ${t.artist}  ${t.duration}"
                    graphics.text(font, line.take(60), listX + 4, y, 0xFFFFFFFF.toInt(), false)
                    y += 12
                }
            }
        } else {
            if (localTracks.isEmpty()) {
                graphics.text(font, "把音乐放入 mods/mksdr/localmusic", listX + 4, listY + 4,
                    0xFFAAAAAA.toInt(), false)
            } else {
                var y = listY + 4
                for (p in localTracks.drop(scroll)) {
                    if (y > listY + listH - 12) break
                    val active = MusicController.currentTrack() == p
                    graphics.text(font, p.fileName.toString().take(60), listX + 4, y,
                        if (active) 0xFF55FF55.toInt() else 0xFFFFFFFF.toInt(), false)
                    y += 12
                }
            }
        }

        val err = MusicPlayer.lastError
        if (err != null) {
            graphics.text(font, err, listX, height - 70, 0xFFFF5555.toInt(), true)
        }
        if (statusText.isNotEmpty()) {
            graphics.text(font, statusText, listX, height - 58, 0xFFFFFF55.toInt(), false)
        }
        super.extractRenderState(graphics, mouseX, mouseY, delta)
    }

    override fun mouseClicked(event: MouseButtonEvent, doubleClick: Boolean): Boolean {
        val mx = event.x()
        val my = event.y()
        if (event.button() == 0 && mx >= listX && mx <= listX + listW &&
            my >= listY && my <= listY + listH
        ) {
            val row = ((my - listY - 4) / 12).toInt() + scroll
            if (showingRemote) {
                val t = remoteTracks.getOrNull(row) ?: return true
                statusText = "下载中：${t.title}"
                Thread({
                    val file = MusicRemote.download(t)
                    Minecraft.getInstance().execute {
                        if (file != null) {
                            val list = mutableListOf(file)
                            list.addAll(localTracks)
                            MusicController.setPlaylist(list)
                            MusicController.playAt(0)
                            statusText = "正在播放：${t.title}"
                        } else {
                            statusText = "下载失败"
                        }
                    }
                }, "MKS-Download").apply { isDaemon = true }.start()
            } else {
                val p = localTracks.getOrNull(row) ?: return true
                MusicController.setPlaylist(localTracks)
                MusicController.playAt(row)
            }
            return true
        }
        return super.mouseClicked(event, doubleClick)
    }

    override fun mouseScrolled(mouseX: Double, mouseY: Double, dx: Double, dy: Double): Boolean {
        val total = if (showingRemote) remoteTracks.size else localTracks.size
        val visible = listH / 12
        scroll = (scroll - dy.toInt()).coerceIn(0, maxOf(0, total - visible))
        return true
    }

    override fun isPauseScreen(): Boolean = false
}
