# MAKASOUNDER FabricOL（Minecraft 模组版）

把 MAKASOUNDER 的音乐播放搬进 Minecraft。既能播本地音乐，也能连 MAKASOUNDER 社区服务器搜歌。

> 同系列还有 **离线版 MAKASOUNDER** 和 **在线版 MAKASOUNDER-OL**（Windows 桌面播放器）。完整说明见[仓库根目录 README](https://github.com/Mzstongzhu/makasounder)。

## 直接下载

- [**makasounder-mc-1.0.0.jar**](https://github.com/Mzstongzhu/makasounder/releases/download/1.0.0.1/makasounder-mc-1.0.0.jar)

## 版本要求

| 项目 | 版本 |
| --- | --- |
| Minecraft | **26.1.2** |
| Fabric Loader | **0.20.1** |
| Fabric API | **0.155.3+26.1.2** |
| Fabric Language Kotlin | **1.14.2+kotlin.2.4.21**（或更高） |
| Java | 21+ |

纯客户端模组，**不需要**装在服务器上。

## 安装

1. 装好 Fabric Loader 0.20.1、Fabric API、Fabric Language Kotlin。
2. 把 `makasounder-mc-1.0.0.jar` 放进 `.minecraft\mods\`。
3. 启动游戏。

## 目录与配置

首次启动会在游戏目录自动创建：

```
.minecraft/
└── mods/
    └── mksdr/
        ├── localmusic/        ← 把音乐放这里（支持子目录）
        ├── remotemusic.ini    ← 服务器配置
        └── cache/             ← 在线音乐缓存
```

`remotemusic.ini`：

```ini
server = http://127.0.0.1:8080
username =
password =
```

- `server`：服务器地址，对应 MAKASOUNDER 社区服务器
- `username` / `password`：公开服务器可留空；私有服务器需要填写

> ⚠️ 注意：密码以**明文**保存在 ini 里，只在个人电脑上使用，别把这个文件分享出去。

## 按键

| 按键 | 作用 |
| --- | --- |
| `M` | 播放 / 暂停 |
| `N` | 下一首 |
| `B` | 上一首 |
| `R` | 切换播放模式 |
| `J` | 打开音乐界面 |

按键可在「选项 → 控制 → 按键绑定」的 **MAKASOUNDER 音乐** 分类里修改。

## 播放模式

- **顺序播放**：播完自动下一首，末尾回到开头
- **单曲循环**：重复当前曲目
- **随机播放**：完全随机，避免连续重复
- **伪随机**：iPod 风格，优先播放最近没听过的

## 音乐界面

按 `J` 打开：

- 顶部搜索框：输入关键词后点「搜索服务器」，直接搜社区服务器曲库
- 列表区：显示本地曲目或服务器搜索结果，单击即可播放
- 底部按钮：本地/服务器切换、播放暂停、上一首、下一首、播放模式
- 左下角红字：播放失败时会显示具体原因

屏幕左下角还有 HUD，显示当前曲目和播放模式。

## 支持的格式

本地：`mp3` `flac` `wav` `ogg` `m4a` `aac` `opus` `wma`

> 实际解码能力取决于解码器。**MP3 走内置的 JLayer，最稳定**；FLAC / OGG 等依赖 JVM 的 Java Sound 支持，可能无法播放，遇到问题请优先用 MP3。

## 工作原理

Minecraft 自带的 OpenAL 只能播放资源包里的 ogg，无法直接播放磁盘上的 mp3。所以模组用了另一套方案：

1. **MP3 解码**：内置 [JLayer](http://www.javazoom.net/javalayer/javalayer.html)（打包在 jar 内，不依赖其他模组）逐帧解码。
2. **音频输出**：通过 Java Sound 的 `SourceDataLine` 独立输出。
3. **音量**：独立于游戏音量条，**游戏静音也照样能听**。
4. **在线音乐**：下载到 `cache/` 后按普通本地文件播放。

## 构建

需要 **JDK 25**（Loom 构建工具要求，游戏运行仍是 Java 21+）和 **Gradle 9.8+**。

```bat
gradle build
```

生成 `build\libs\makasounder-mc-1.0.0.jar`。

> 26.1 起 Minecraft 不再混淆，Fabric 也弃用了 Yarn 映射，所以工程里**没有 mappings 配置**，直接用官方类名。依赖写法用 `implementation` 而不是 `modImplementation`。

工程结构：

```text
Makasounder-FabricOL-26.1.2/
├─ src/main/kotlin/com/makasounder/mcmusic/
│  ├─ MakaSounderClient.kt      入口：按键、HUD、生命周期
│  ├─ MusicController.kt        播放列表与播放模式
│  ├─ MusicPlayer.kt            JLayer 解码 + Java Sound 输出
│  ├─ MusicRemote.kt            社区服务器客户端
│  ├─ MusicScreen.kt            游戏内音乐界面
│  └─ MksPaths.kt               目录与配置解析
├─ src/main/resources/          fabric.mod.json、图标、语言文件
├─ dist/                        可直接安装的 jar
├─ build.gradle.kts
├─ settings.gradle.kts
└─ gradle.properties
```

## 已知限制

- 仅支持 Minecraft **26.1.2 + Fabric 0.20.1**。
- 本地解码以 MP3 为主；FLAC / OGG 等依赖 JVM 的 Java Sound 支持，可能无法播放。
- 模组版**没有**悬浮窗、歌词制作器、文件关联、列表排序、插件系统、在线歌词版本与点赞。
- 音乐通过 Java Sound 独立输出，**不跟随游戏音量条**。
- 暂不支持拖动进度条跳转（解码流无法精确定位）。
- 在线播放需要服务器，服务器需为 HTTP（模组客户端与桌面版一致，暂不支持 HTTPS）。
- 播放失败时会停下并在界面显示原因，不会自动跳过——方便你查看是哪首歌、什么问题。

## 免责声明

使用前请阅读 [**DISCLAIMER.md**](../DISCLAIMER.md)。要点：

- 本模组按**现状（AS IS）**提供，不附带担保，使用风险自负。
- 模组**不含任何音乐内容**，仅是一个播放器；你播放的内容其版权与授权**由你自行负责**。
- 本模组为**非官方**作品，与 Mojang Studios、Microsoft、FabricMC **无任何关联**，未获其背书。
- 在线功能只是**通用通信能力**：连哪台服务器、上面有什么内容，与作者无关。

## 许可证

应用本体无需商用许可，二开全程遵循 WTFPL v2，宽松许可，允许任意用途。

Copyright © 2026 MakaZS-TonZhoo

This work is free. You can redistribute it and/or modify it under the terms of the Do What The Fuck You Want To Public License, Version 2, as published by Sam Hocevar. See the [LICENSE](https://github.com/Mzstongzhu/makasounder/blob/main/LICENSE) file for more details.

### JLayer（LGPL-2.1）

模组内置 [JLayer](http://www.javazoom.net/javalayer/javalayer.html) **1.0.1** 用于 MP3 解码，版权归 JavaZOOM 所有，遵循 **LGPL-2.1**。

我们如何遵守 LGPL：

| 义务 | 我们的做法 |
| --- | --- |
| 声明 + 附许可证文本 | 本 README + `licenses/LGPL-2.1.txt` + [LGPL-NOTICE.md](../LGPL-NOTICE.md) |
| 允许替换库版本 | JLayer 以**独立未修改 jar** 打包在 `META-INF/jars/`，可自行替换后重打包 |
| 提供源码获取途径 | Maven Central `javazoom:jlayer:1.0.1` 及官方发布页 |
| 不阻碍替换 | 无加密、无混淆、无完整性校验锁定 |

**替换方法**：

```bat
mkdir work && cd work
jar xf ..\makasounder-mc-1.0.0.jar
copy /Y path\to\your\jlayer.jar META-INF\jars\jlayer-1.0.1.jar
jar cf ..\makasounder-mc-1.0.0-custom.jar *
```

或改 `build.gradle.kts` 里的 `include(implementation("javazoom:jlayer:..."))` 后重新 `gradle build`。

由于是**独立 jar 动态调用**（非静态链接），本模组代码**不需要**改为 LGPL，可继续使用 WTFPL v2。

完整说明见 [LGPL-NOTICE.md](../LGPL-NOTICE.md)；原始 jar 与许可证文本见仓库 [`third-party/jlayer/`](../third-party/jlayer/)。
