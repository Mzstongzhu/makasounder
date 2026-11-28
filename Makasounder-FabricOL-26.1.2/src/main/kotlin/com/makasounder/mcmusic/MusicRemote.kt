package com.makasounder.mcmusic

import java.net.URI
import java.net.URLEncoder
import java.net.http.HttpClient
import java.net.http.HttpRequest
import java.net.http.HttpResponse
import java.nio.file.Files
import java.nio.file.Path
import java.time.Duration

/**
 * MAKASOUNDER 社区服务器客户端。
 *
 * 对应服务端接口（与桌面版一致）：
 *   GET  /api/ping
 *   POST /api/login          {username,password} -> {token,username}
 *   GET  /api/search?q=      -> [{id,title,artist,album,duration,download,...}]
 *   GET  /api/download/{id}
 */
object MusicRemote {

    data class Track(
        val id: String,
        val title: String,
        val artist: String,
        val album: String,
        val duration: String,
    )

    private val http: HttpClient = HttpClient.newBuilder()
        .connectTimeout(Duration.ofSeconds(10))
        .followRedirects(HttpClient.Redirect.NORMAL)
        .build()

    var config: RemoteConfig = RemoteConfig()
        private set

    private var token: String? = null
    var loggedInName: String? = null
        private set

    val configured: Boolean get() = config.configured

    /** 从 ini 重新读取配置 */
    fun reloadConfig() {
        config = MksPaths.readRemoteConfig()
        token = null
        loggedInName = null
    }

    private fun base(): String = config.server.trimEnd('/')

    fun ping(): Boolean = runCatching {
        val req = HttpRequest.newBuilder(URI.create("${base()}/api/ping"))
            .timeout(Duration.ofSeconds(8)).GET().build()
        http.send(req, HttpResponse.BodyHandlers.ofString()).statusCode() == 200
    }.getOrDefault(false)

    fun login(): Boolean {
        if (!config.configured) return false
        if (config.username.isBlank()) return true  // 公开服务器无需登录
        return runCatching {
            val body = """{"username":"${config.username}","password":"${config.password}"}"""
            val req = HttpRequest.newBuilder(URI.create("${base()}/api/login"))
                .header("Content-Type", "application/json")
                .timeout(Duration.ofSeconds(10))
                .POST(HttpRequest.BodyPublishers.ofString(body))
                .build()
            val resp = http.send(req, HttpResponse.BodyHandlers.ofString())
            if (resp.statusCode() != 200) return false
            val t = Regex("\"token\"\\s*:\\s*\"([^\"]+)\"").find(resp.body())?.groupValues?.get(1)
            if (t.isNullOrBlank()) return false
            token = t
            loggedInName = config.username
            true
        }.getOrDefault(false)
    }

    fun search(query: String): List<Track> = runCatching {
        val q = URLEncoder.encode(query, Charsets.UTF_8)
        val builder = HttpRequest.newBuilder(URI.create("${base()}/api/search?q=$q"))
            .timeout(Duration.ofSeconds(15)).GET()
        token?.let { builder.header("Authorization", "Bearer $it") }
        val resp = http.send(builder.build(), HttpResponse.BodyHandlers.ofString())
        if (resp.statusCode() != 200) return emptyList()
        parseTracks(resp.body())
    }.getOrDefault(emptyList())

    private fun parseTracks(json: String): List<Track> {
        val tracks = mutableListOf<Track>()
        val objRegex = Regex("\\{[^{}]*\\}")
        for (m in objRegex.findAll(json)) {
            val o = m.value
            fun field(name: String): String =
                Regex("\"$name\"\\s*:\\s*\"([^\"]*)\"").find(o)?.groupValues?.get(1) ?: ""
            val id = field("id")
            if (id.isBlank()) continue
            tracks += Track(
                id = id,
                title = field("title"),
                artist = field("artist"),
                album = field("album"),
                duration = field("duration"),
            )
        }
        return tracks
    }

    /** 下载到缓存并返回本地路径 */
    fun download(track: Track): Path? = runCatching {
        Files.createDirectories(MksPaths.cacheDir)
        val safe = track.title.replace(Regex("[\\\\/:*?\"<>|]"), "_").take(60)
        val target = MksPaths.cacheDir.resolve("${safe}_${track.id}.mp3")
        if (Files.exists(target) && Files.size(target) > 0) return target

        val builder = HttpRequest.newBuilder(URI.create("${base()}/api/download/${track.id}"))
            .timeout(Duration.ofMinutes(5)).GET()
        token?.let { builder.header("Authorization", "Bearer $it") }
        val resp = http.send(builder.build(), HttpResponse.BodyHandlers.ofFile(target))
        if (resp.statusCode() == 200 && Files.exists(target) && Files.size(target) > 0) target
        else {
            runCatching { Files.deleteIfExists(target) }
            null
        }
    }.getOrNull()
}
