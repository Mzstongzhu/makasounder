package com.makasounder.mcmusic

import com.mojang.blaze3d.platform.InputConstants
import net.fabricmc.api.ClientModInitializer
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents
import net.fabricmc.fabric.api.client.keymapping.v1.KeyMappingHelper
import net.fabricmc.fabric.api.client.rendering.v1.hud.HudElementRegistry
import net.fabricmc.fabric.api.client.rendering.v1.hud.VanillaHudElements
import net.minecraft.client.KeyMapping
import net.minecraft.client.Minecraft
import net.minecraft.resources.Identifier

/**
 * 客户端入口：注册按键、HUD 与生命周期。
 *
 * 默认按键：
 *   M  播放/暂停
 *   N  下一首
 *   B  上一首
 *   R  循环切换播放模式
 *   J  打开音乐界面
 */
object MakaSounderClient : ClientModInitializer {

    private val CATEGORY: KeyMapping.Category =
        KeyMapping.Category.register(Identifier.fromNamespaceAndPath("makasounder", "music"))

    private lateinit var keyToggle: KeyMapping
    private lateinit var keyNext: KeyMapping
    private lateinit var keyPrev: KeyMapping
    private lateinit var keyMode: KeyMapping
    private lateinit var keyOpen: KeyMapping

    var hudVisible = true
    private var hudHintTicks = 0

    private val hudId = Identifier.fromNamespaceAndPath("makasounder", "now_playing")

    private fun log(msg: String) = println("[MAKASOUNDER] $msg")

    override fun onInitializeClient() {
        log("onInitializeClient START")
        try {
            MksPaths.ensureDirectories()
            log("directories ready: ${MksPaths.localMusic}")
        } catch (t: Throwable) {
            log("ensureDirectories FAILED: $t")
        }
        MusicController.reloadLocal()
        log("local tracks: ${MusicController.size}")
        MusicRemote.reloadConfig()

        if (MusicRemote.configured) {
            Thread({
                runCatching {
                    if (MusicRemote.ping()) MusicRemote.login()
                }
            }, "MKS-RemoteInit").apply { isDaemon = true }.start()
        }

        keyToggle = register("toggle", InputConstants.KEY_M)
        keyNext = register("next", InputConstants.KEY_N)
        keyPrev = register("prev", InputConstants.KEY_B)
        keyMode = register("mode", InputConstants.KEY_R)
        keyOpen = register("open", InputConstants.KEY_J)

        ClientTickEvents.END_CLIENT_TICK.register(ClientTickEvents.EndTick { client ->
            while (keyToggle.consumeClick()) {
                MusicController.togglePlayPause()
                hudHintTicks = 200
            }
            while (keyNext.consumeClick()) {
                MusicController.next()
                hudHintTicks = 200
            }
            while (keyPrev.consumeClick()) {
                MusicController.previous()
                hudHintTicks = 200
            }
            while (keyMode.consumeClick()) {
                MusicController.cycleMode()
                hudHintTicks = 200
            }
            while (keyOpen.consumeClick()) {
                client.setScreen(MusicScreen())
            }
            if (hudHintTicks > 0) hudHintTicks--
        })

        HudElementRegistry.attachElementBefore(VanillaHudElements.CHAT, hudId,
            net.fabricmc.fabric.api.client.rendering.v1.hud.HudElement { graphics, _ ->
                if (!hudVisible) return@HudElement
                val track = MusicController.currentTrack() ?: return@HudElement
                if (!MusicPlayer.isPlaying && !MusicPlayer.isPaused && hudHintTicks <= 0) {
                    return@HudElement
                }
                val client = Minecraft.getInstance()
                val text = buildString {
                    append(if (MusicPlayer.isPlaying) "▶ " else "⏸ ")
                    append(track.fileName.toString())
                }
                val mode = "[${MusicController.mode.displayName}]"
                val x = 6
                val y = client.window.guiScaledHeight - 40
                graphics.text(client.font, text, x, y, 0xFFFFFFFF.toInt(), true)
                graphics.text(client.font, mode, x, y + 11, 0xFFAAAAAA.toInt(), true)
            })

        log("onInitializeClient DONE")
        Runtime.getRuntime().addShutdownHook(Thread { MusicController.shutdown() })
    }

    private fun register(id: String, keyCode: Int): KeyMapping {
        val binding = KeyMapping(
            "key.makasounder.$id",
            InputConstants.Type.KEYSYM,
            keyCode,
            CATEGORY
        )
        return KeyMappingHelper.registerKeyMapping(binding)
    }
}
