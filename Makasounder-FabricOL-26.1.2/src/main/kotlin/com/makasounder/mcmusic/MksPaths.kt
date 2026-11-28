package com.makasounder.mcmusic

import net.fabricmc.loader.api.FabricLoader
import java.nio.file.Files
import java.nio.file.Path
import kotlin.io.path.*

/**
 * 模组数据目录：<游戏目录>/mods/mksdr
 *
 * 目录结构：
 *   mods/mksdr/localmusic/     本地音乐（自动扫描，支持子目录）
 *   mods/mksdr/remotemusic.ini 服务器配置
 *   mods/mksdr/cache/          在线音乐缓存
 */
object MksPaths {
    private val root: Path = FabricLoader.getInstance().gameDir.resolve("mods").resolve("mksdr")

    val localMusic: Path get() = root.resolve("localmusic")
    val cacheDir: Path get() = root.resolve("cache")
    val remoteIni: Path get() = root.resolve("remotemusic.ini")
    val settingsFile: Path get() = root.resolve("settings.ini")

    /** 确保所有目录存在，首次运行时生成模板 ini */
    fun ensureDirectories() {
        runCatching {
            localMusic.createDirectories()
            cacheDir.createDirectories()
            if (!remoteIni.exists()) {
                remoteIni.writeText(DEFAULT_INI, Charsets.UTF_8)
            }
        }
    }

    private val DEFAULT_INI = """
        # MAKASOUNDER 在线音乐服务器配置
        # 填写后即可在游戏中搜索并播放服务器曲库
        #
        # server   服务器地址，例如 http://127.0.0.1:8080
        # username 用户名（公开服务器可留空）
        # password 密码（公开服务器可留空）

        server =
        username =
        password =
    """.trimIndent() + "\n"

    /** 解析 remotemusic.ini（key=value，忽略 # 注释） */
    fun readRemoteConfig(): RemoteConfig {
        val config = RemoteConfig()
        if (!remoteIni.exists()) return config
        runCatching {
            remoteIni.forEachLine { rawLine ->
                val line = rawLine.trim()
                if (line.isEmpty() || line.startsWith("#") || line.startsWith(";")) return@forEachLine
                val idx = line.indexOf('=')
                if (idx <= 0) return@forEachLine
                val key = line.substring(0, idx).trim().lowercase()
                val value = line.substring(idx + 1).trim()
                when (key) {
                    "server", "url", "host" -> config.server = value
                    "username", "user" -> config.username = value
                    "password", "pass" -> config.password = value
                }
            }
        }
        return config
    }

    /** 扫描本地音乐目录 */
    fun scanLocalMusic(): List<Path> {
        if (!localMusic.exists()) return emptyList()
        val exts = setOf("mp3", "flac", "wav", "ogg", "m4a", "aac", "opus", "wma")
        return runCatching {
            Files.walk(localMusic).use { stream ->
                stream.filter { it.isRegularFile() }
                    .filter { it.extension.lowercase() in exts }
                    .sorted()
                    .toList()
            }
        }.getOrDefault(emptyList())
    }
}

data class RemoteConfig(
    var server: String = "",
    var username: String = "",
    var password: String = "",
) {
    val configured: Boolean get() = server.isNotBlank()
}
