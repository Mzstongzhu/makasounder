# MAKASOUNDER 在线版

在离线版全部功能之上，增加**服务器曲库、在线搜索、流式播放、下载缓存、上传审核、在线歌词版本与点赞、插件系统**。

同样纯 Win32 原生控件，不联网时等价于离线播放器。

> 同系列还有 **离线版 MAKASOUNDER** 和 **Minecraft 模组版 MAKASOUNDER-FabricOL**。完整说明见[仓库根目录 README](https://github.com/Mzstongzhu/makasounder)。

## 直接下载

- [**MAKASOUNDER-OL.exe**](https://github.com/Mzstongzhu/makasounder/releases/download/1.0.0.1/MAKASOUNDER-OL.exe)：单文件，可连接自部署或官方社区服务器。

本项目还自带一套纯 Python 的社区服务器（`server/`），Windows / Linux 都能直接跑。

## 界面布局

在线版重写了主界面：**左侧导航栏 + 右侧内容区**。

| 位置 | 内容 |
| --- | --- |
| 左侧栏（上） | 主页 / 曲库 / 搜索 / 上传 |
| 左侧栏（中） | 添加音乐 / 添加文件夹 / 清空 |
| 左侧栏（下） | 设置 |
| 左侧栏（插件区） | 插件加载后自动出现在「清空」下方 |
| 右侧工具栏 | 悬浮窗、播放模式、排序模式 |
| 右侧内容 | 正在播放面板、播放列表 / 曲库、歌词区 |

## 功能

### 与离线版共有的

- 播放 MP3 / WAV / WMA；播放失败时自动走 **BASS → MCI → 清理 ID3 标签的临时副本 → DirectShow** 回退链。可选 BASS 后端扩展 FLAC / AAC / OPUS / APE 等格式。
- 专门处理“封面/标签损坏导致 MCI 或 DirectShow 打不开 MP3”的情况：自动生成只含音频帧的临时副本，切歌或退出时删除。
- 标准 Win32 主窗口、内嵌封面读取与缓存、歌词回退链。
- **四种播放模式**（下拉框切换）：顺序播放、单曲循环、随机播放、伪随机（iPod 风格）。
- **三种列表排序**（下拉框切换）：自定义顺序、字典序、随机顺序。
- 桌面悬浮窗（贴边缩成圆形封面球，悬停展开、移开缩回）。
- MP3 文件关联、原生设置对话框、原生歌词制作器。
- 支持 Windows 标准媒体键；多实例启动。

> 手动点“上一首 / 下一首”永远按当前列表顺序走，不受播放模式影响。

### 在线版独有的

- **曲库页**：直接浏览服务器整个曲库，按标题排序，每页 100 首，支持上一页 / 下一页。双击任意一首即从该首开始播放。
- **在线搜索**（`Ctrl+F`）：搜索、流式播放、下载并加入播放列表。
- **上传音乐**（`Ctrl+U`）：选音频文件提交审核，服主批准后才进曲库。
- **服务器设置**：地址、用户名、密码，支持测试连接 / 登录 / 注册 / 退出登录。
- **在线歌词版本与点赞**：自动显示点赞最多的歌词，赞数相同取上传时间最早的；可切换版本、点赞、上传新版本。
- **插件系统**：第三方 DLL 放进 `plugins\`，可生成侧边栏按钮、控制播放、读取列表、自建界面。

## 快捷键

| 快捷键 | 作用 |
| --- | --- |
| `Space` | 播放 / 暂停 |
| `Ctrl+O` | 添加文件 |
| `Ctrl+Left` / `Ctrl+Right` | 上一首 / 下一首 |
| `Ctrl+Up` / `Ctrl+Down` | 音量 |
| `Ctrl+F` | 在线搜索 |
| `Ctrl+U` | 上传音乐 |
| 媒体键 | 播放/暂停、上一首、下一首、停止 |

## 构建

使用 Dev-C++ 自带的 MinGW（GCC 9.2.0，位于 `C:\Program Files (x86)\Dev-Cpp\MinGW32\bin`），C++17，Unicode，静态链接 libgcc / libstdc++。

### 方法一：批处理（推荐）

```bat
build.bat
```

生成 `build\MAKASOUNDER-OL.exe`。

### 方法二：Dev-C++ 工程

打开 `MAKASOUNDER-OL.dev`，编译。

工程里已经配好 C++17、Unicode、静态链接 libgcc / libstdc++，链接 `comctl32`、`gdiplus`、`shlwapi`、`winmm`、`ole32`、`shell32`、`comdlg32`，另加 `ws2_32`（网络）与 `wininet`（流式下载）。

资源文件 `MAKASOUNDER.rc` 除共有对话框外，还含服务器设置、在线搜索、上传音乐、歌词版本、歌词上传对话框。

## 使用

### 基本操作

与离线版一致：添加音乐 / 文件夹、拖入文件、双击播放、回车播放选中项、Delete 删除、工具栏切换播放模式与排序、悬浮窗、设置。

### 配置服务器

菜单「工具 → 服务器设置...」：

1. 填服务器地址，例如 `http://192.168.1.100:8080`（客户端目前只支持 HTTP）。
2. 点「测试连接」，显示连接成功就是网络通了。
3. 公开服务器可以直接搜索和播放；私有服务器填用户名、密码，然后「登录」或「注册」。
4. 想换账号就点「退出登录」。
5. 点「确定」后，地址、用户名、登录 token 会写入 `%APPDATA%\MAKASOUNDER\settings.ini`，下次启动自动连接。

### 曲库

点侧边栏「曲库」，会加载服务器整个曲库，按标题排序，每页 100 首。双击任意一首即从该首开始播放，之后切歌按列表顺序走。

### 在线搜索

菜单「工具 → 在线搜索歌曲...」（`Ctrl+F`）：

1. 输入关键词，点「搜索」或回车。
2. 选中结果点「流式播放」：直接开播，先听为快。
3. 选中结果点「下载并加入列表」：下载完追加到播放列表。

### 上传音乐

菜单「工具 → 上传音乐...」（`Ctrl+U`）：

1. 点「浏览」选一个音频文件。
2. 点「提交审核」。
3. 状态栏会显示提交结果。提交后不是立刻进曲库，要服主审核。

### 歌词版本与点赞

播放一首在线歌曲时，会自动拉取这首歌**点赞最多**的歌词；赞数相同就用**上传时间最早**的那份。

- 点「歌词版本」：看到这首歌的所有歌词版本，列表显示 `👍 赞数 · 作者 · 上传时间`。
  - 选中某个版本点「使用此版本」即可切换。
  - 点「点赞」给自己认可的版本投一票，点第二次取消。
- 点「上传歌词」：编辑框里预填当前歌词，改完点「上传」，其他人就能看到并点赞。

### 插件

菜单「工具 → 插件管理...」：

1. 把插件 DLL 放进 exe 同目录的 `plugins\`。
2. 打开插件管理，程序会列出发现的插件并加载。
3. 插件创建的按钮会排在侧边栏（在「清空」下方）。

插件能做什么：播放控制、播放列表读取、状态栏文字、拿主窗口句柄自建任意界面、注册自绘层。

⚠️ **安全提示**：插件与主程序同进程、同权限，能读写文件、访问网络、执行任意代码。只加载你能确认来源的 DLL。程序在加载前会弹出明确警告，默认按钮是“否”。

插件开发说明见 [`plugins/README.md`](plugins/README.md)，含 ABI 头文件、最小示例和编译命令。

随项目提供一个 NCM 插件源码（`plugins/ncm/`），把网易云 `.ncm` 文件去壳还原成普通 MP3/FLAC 后交给播放器。

### 离线使用

在线版本身也是完整的离线播放器：不配置服务器时，本地功能照常可用；只是搜不了在线曲库，也传不了歌。

## 命令行

```text
MAKASOUNDER-OL.exe "C:\Music\song.mp3"
MAKASOUNDER-OL.exe --float "C:\Music\song.mp3"
MAKASOUNDER-OL.exe --float
```

参数含义与离线版一致。

## 服务端

> ### ⚠️ 重要：服务端只是 DEMO，拿回去一定要大改
>
> 随附的 Python 服务端**仅用于演示接口与流程**，为了便于阅读刻意省略了所有安全工程细节。
>
> **原版不安全，请勿直接用于公网。**
>
> | 问题 | DEMO 现状 | 生产必须 |
> | --- | --- | --- |
> | 密码存储 | 无盐 SHA-256，彩虹表秒破 | bcrypt / argon2 带盐慢哈希 |
> | 登录 token | 用户名+时间戳的 MD5，可预测、不过期 | 安全随机 + 过期 + 刷新 |
> | 传输 | 明文 HTTP | 强制 HTTPS |
> | 防爆破 | 无 | 登录限流、失败锁定 |
> | 上传校验 | 只查登录状态 | 校验类型 / 大小 / 魔数 |
> | 并发 | 单线程 HTTPServer | 多线程 / 反向代理 |
>
> **最小上线清单**：上 HTTPS → 换 bcrypt → 加限流 → 校验上传 → 改多线程 → 做备份。
>
> 官方服务器（music.makazs.xyz）的架构与加密方式与本 DEMO **不同**，不能直接套用。
> 详见 [`server/README.md`](server/README.md) 顶部警告，以及源码 `server.py` 文件头注释。

服务端在 `server/`，纯 Python 标准库实现，Windows 和 Linux 都能直接跑：

```bash
# Windows
python server.py --port 8080 --music ./music

# Linux
python3 server.py --port 8080 --music ./music
```

把音频丢进 `music/` 目录就能被搜索；同名 `.lrc` 会被当作歌词返回，内嵌 `APIC` 封面可被下载。支持 `--private` 私有模式（需登录），默认公开模式。上传的文件先进 `uploads/` 等审核，批准后才进曲库。歌词版本存在 `lyrics/` 下。

完整部署说明、参数、API 和 systemd / Windows 后台运行方式见 [`server/README.md`](server/README.md)。

## 目录

```text
Makasounder-Online/
├─ src/                      C++ 源码（含 http_client / json / online / plugin）
├─ assets/                   图标、占位封面
├─ server/                   社区服务器（Python，Windows/Linux）
│  ├─ server.py
│  └─ README.md
├─ plugins/                  插件 ABI 与示例（含 NCM 插件源码）
│  ├─ README.md
│  └─ ncm/
├─ build/                    构建输出
├─ MAKASOUNDER.rc            资源
├─ app.manifest
├─ build.bat                 MinGW 构建脚本
├─ MAKASOUNDER-OL.dev        Dev-C++ 工程
└─ README.md
```

## 配置文件

`%APPDATA%\MAKASOUNDER\settings.ini`（UTF-8）：

- 音量
- 主窗口位置 / 大小
- 悬浮窗位置、是否小窗、贴边开关
- 双击 MP3 的偏好
- 上次打开目录
- 播放模式、排序模式
- 服务器地址、用户名、登录 token

下载缓存：`%APPDATA%\MAKASOUNDER\cache\`，文件名形如 `歌曲名_曲目ID.mp3`。

「下载并加入列表」会复用缓存；直接播放在线曲目时每次重新拉取，避免听到旧文件。

## 已知限制

- 客户端只支持 Windows（Win32 原生控件）；服务器支持 Windows / Linux / macOS。
- 客户端目前只支持 HTTP，不支持 HTTPS；公网部署建议放反向代理后面。
- 公开模式下任何能访问服务器的人都能搜索和下载，按需用 `--private`。
- 上传音乐要服主审核，不是提交完立刻上架。
- 服务器设置里没有“公开模式开关”；公开还是私有，由服务器启动参数决定。
- 服务端密码以无盐 SHA-256 保存、token 仅存内存（重启服务器后要重新登录），只适合小规模 / 自用部署。
- 登录 token 会保存在本机 `settings.ini` 里，注意本机账户安全。
- 插件为 32 位 DLL（与主程序位数一致），且无沙箱隔离。
- 歌词版本排序规则固定为“赞多优先，同赞取最早”，暂不支持按时间倒序。
- 无 BASS 时，FLAC / AAC / OPUS / APE 等格式可能只有标签和封面，不能播放；请放入 32 位 BASS 官方 DLL 和对应插件。
- MCI 在部分 Windows 版本上音量命令无效，音量以系统混音器为准。
- 临时无标签副本放在 `%TEMP%\MAKASOUNDER`，切歌或退出时删除。
- 不支持托盘图标、封面联网获取。

## 免责声明

使用前请阅读 [**DISCLAIMER.md**](../DISCLAIMER.md)。要点：

- 本软件按**现状（AS IS）**提供，不附带担保，使用风险自负。
- 软件**不含任何音乐内容**，仅是一个播放器；你播放的内容其版权与授权**由你自行负责**。
- 在线功能只是**通用通信能力**：连哪台服务器、上面有什么内容，与作者无关。
- 上传者是上传行为的**唯一责任主体**；服务器运营者须自建审核与投诉机制。
- **服务端 DEMO 存在已知安全缺陷**，因直接部署导致的安全事件作者不承担责任。
- 若你是权利人认为某服务器侵权，请**直接联系该服务器运营者**。

## 许可证

应用本体无需商用许可，二开全程遵循 WTFPL v2，宽松许可，允许任意用途。

Copyright © 2026 MakaZS-TonZhoo

This work is free. You can redistribute it and/or modify it under the terms of the Do What The Fuck You Want To Public License, Version 2, as published by Sam Hocevar. See the [LICENSE](https://github.com/Mzstongzhu/makasounder/blob/main/LICENSE) file for more details.

应用内音频解析播放使用 BASS 库（可选，不分发），该音频库版权归 Un4seen Developments Ltd. 所有，免费使用完全免费；商用时按照版权方要求，需向 [un4seen](https://www.un4seen.com/) 购买许可证。
