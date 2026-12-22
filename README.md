# MAKASOUNDER

> **冷知识**：你可以直接访问 [GitHub 仓库](https://github.com/Mzstongzhu/makasounder) 看代码、提 Issue，或者单纯点个 Star 让作者高兴一下。

> [*官方网站*](https://sounder.makazs.xyz/)：盘点那些**最不稳定也最没用的官网**

>官服关掉了 我的cloudflare workers会消失

> 我的软件只为了最佳的播放体验而生 如果你觉得本软件对你而言太拉了 不妨试试加点社区插件 或者二开个新版本 干脆一点你直接去用VLC ~~（不是哪有把用户往外赶的开发者啊）~~ 关于许可证问题 页面底部会强调 不如现在就让我们进入正题吧

> 本软件采用WTFPL v2开源 不代表依赖同样采用此协议 在使用本软件win版源码二开过程中要遵守Un4seen自己的许可和商业授权规定 在使用Minecraft模组源码进行二开时要遵守JLayer的LGPL-2.1相关要求 就算去其他仓库（[makasounder-mobile](https://github.com/mzstongzhu/makasounder-mobile/)）也要遵守依赖的相关协议 就算源码仍然是WTFPL这样的特宽松协议

>本软件服务器版不能直接使用 非常不安全 另外本软件支持搭建服务器不代表软件开发者也就是我和各位二开成员接受DMCA等版权侵权责任，服务器提供者或在公共场合使用任意端播放的用户仍然需要添加、使用或上传自己获得公共播放授权的音乐

**软件由AI辅助开发 虽然AI率比较高但不是完全使用AI 测试、构建、上传Git等仍然由人类开发者完成**~~这么一说好像我没干啥啊~~

参与开发的AI（均为官方满血版，其中DeepSeek类模型来自DeepSeek Harness，Hunyuan类模型来自Workbuddy）：

DeepSeek v4.1 Flash 1017参与了大部分的代码编写工作

DeepSeek v4.1 Pro参与了逻辑验证及BUG修补

Hunyuan AI Flash参与了Minecraft模组编写及本README文件思路



你说的对，但是 MAKASOUNDER 是一个纯 Win32 的轻量音乐播放器，面向 Windows 7 / 10 / 11（32 位优先）。没有 Electron，没有 WebView，没有持续自绘刷新；主界面、播放列表、歌词、设置和歌词制作器全部使用系统原生控件。

现在项目包含**三个**版本，可以直接点击下载，或者点此下载其源码 [ZIP 包](https://github.com/Mzstongzhu/makasounder/archive/refs/tags/1.0.0.1.zip) 或 [tar 包](https://github.com/Mzstongzhu/makasounder/archive/refs/tags/1.0.0.1.tar.gz)：
- [**MAKASOUNDER（离线版）**](https://github.com/Mzstongzhu/makasounder/releases/download/1.0.0.1/MAKASOUNDER.exe)：纯本地播放器，不联网、不上传任何数据。
- [**MAKASOUNDER-OL（在线版）**](https://github.com/Mzstongzhu/makasounder/releases/download/1.0.0.1/MAKASOUNDER-OL.exe)：在离线版全部功能之上，增加服务器曲库、在线搜索、流式播放、下载缓存、上传审核、在线歌词版本与点赞、插件系统。
- [**MAKASOUNDER-FabricOL（模组版）**](https://github.com/Mzstongzhu/makasounder/releases/download/1.0.0.1/makasounder-mc-1.0.0.jar)：Minecraft **26.1.2 + Fabric 0.20.1** 的客户端模组，把同一套音乐播放搬进游戏。

三个版本可以同时保留、分别使用，互不影响。

## 三个版本怎么选

| 功能 | 离线版 | 在线版 | 模组版 |
| --- | --- | --- | --- |
| 本地播放 | ✅ | ✅ | ✅ |
| 悬浮窗 / 歌词制作器 / 文件关联 | ✅ | ✅ | — |
| 播放模式（顺序 / 单曲 / 随机 / 伪随机） | ✅ | ✅ | ✅ |
| 列表排序（自定义 / 字典序 / 随机） | ✅ | ✅ | — |
| 在线搜索 / 流式播放 / 下载 | — | ✅ | ✅ |
| 上传音乐并提交审核 | — | ✅ | — |
| 在线歌词版本 / 点赞 | — | ✅ | — |
| 插件（DLL） | — | ✅ | — |
| 运行环境 | Win32 | Win32 | Minecraft + Fabric |
| 需要服务器 | 否 | 可选 | 可选 |
| 网络访问 | 无 | 仅访问你配置的服务器 | 仅访问你配置的服务器 |

只需要本地播放，用离线版；有自己的曲库服务器、想和朋友共享曲库，或者想往曲库里传歌，用在线版；想在游戏里听歌，用模组版。

## 功能

### 三个版本都有

- 播放 MP3 / WAV / WMA；播放失败时自动走 **BASS → MCI → 清理 ID3 标签的临时副本 → DirectShow** 回退链。可选 BASS 后端扩展 FLAC / AAC / OPUS / APE 等格式。
- 专门处理“封面/标签损坏导致 MCI 或 DirectShow 打不开 MP3”的情况：自动生成只含音频帧的临时副本，切歌或退出时删除。
- 启动时自动递归扫描音频目录并导入播放列表；新文件超过 200 首会先询问是否继续。
- 标准 Win32 主窗口：工具栏、播放列表（虚拟列表）、歌词框、进度条、音量、状态栏。
- 内嵌封面读取与缓存：ID3v2 `APIC`、FLAC / Ogg Vorbis `PICTURE`、MP4 `covr`，无封面时使用内置占位图。
- 歌词回退链：内嵌同步歌词（SYLT 或带时间戳的 USLT）→ 同名 `.lrc` → 标题标签对应的 `.lrc` → 内嵌纯文本。
- **四种播放模式**（下拉选择器切换）：顺序播放、单曲循环、随机播放、伪随机（iPod 风格智能洗牌，避开最近播放过的歌）。
- 支持 Windows 标准媒体键：笔记本 Fn 播放/暂停、上一首、下一首、停止；程序窗口在前台时生效。
- 多实例启动，不强制单实例。

### 离线版 / 在线版都有

- 桌面悬浮窗：置顶、无标题栏、简单原生按钮；拖到屏幕边缘松手后通过约 240ms 缓动动画缩成圆形封面球。鼠标移上去自动展开，移开自动缩回；拖动球离开边缘才会保持展开。动画只在状态切换时运行，不常驻刷新。
- MP3 文件关联（只修改 `HKCU`），支持双击打开主界面或 `--float` 直达悬浮窗。
- 原生设置对话框：贴边缩略开关、双击 MP3 的行为、注册 / 移除关联。
- 原生“歌词制作器”：第一遍边听边逐行输入歌词（回车添加），第二遍回到开头逐行打轴（F8 或回车），支持拖动顶部进度条、删除、撤销、双击试听、导入和保存 LRC。
- **列表排序**（下拉选择器切换）：自定义顺序、字典序、随机顺序。

> 手动点“上一首 / 下一首”永远按当前列表顺序走，不受播放模式影响，方便按你排好的顺序收听。

### 在线版额外有的

- **侧边栏导航式布局**：左侧是「主页 / 曲库 / 搜索 / 上传」以及「添加音乐 / 添加文件夹 / 清空 / 设置」，右侧是播放区、播放列表和歌词区。
- **曲库页**：直接浏览服务器整个曲库，每页 100 首，支持上一页 / 下一页，双击即可在线播放。
- **「工具 → 在线搜索歌曲...」**（`Ctrl+F`）：搜索、流式播放、下载并加入播放列表。
  - 「搜索」：按关键词搜。
  - 「流式播放」：选中结果直接开播，先听为快。
  - 「下载并加入列表」：下载完直接追加到播放列表。
- **「工具 → 上传音乐...」**（`Ctrl+U`）：选一个音频文件，提交审核。不是传完就进曲库，要服主审核。
- **「工具 → 服务器设置...」**：配置服务器地址、用户名、密码；支持测试连接、登录、注册、退出登录。
  - 公开服务器不用登录也能搜、能播。
  - 私有服务器就老老实实登录或注册。
- **在线歌词版本**：一首歌可以有多份歌词，自动显示**点赞最多**的那一份；点赞数相同则用**上传时间最早**的。
  - 「歌词版本」按钮：查看全部版本（含作者、赞数、上传时间），可切换到任意版本，也可点赞。
  - 「上传歌词」按钮：基于当前歌词编辑后提交，其他用户可见并可点赞。
- **插件系统**：把第三方 DLL 放进 exe 同目录的 `plugins\`，就可在侧边栏生成按钮、控制播放、读取播放列表、自建界面。
  - 菜单「工具 → 插件管理...」触发加载，加载后插件按钮排在侧边栏。
  - ⚠️ 插件是第三方 DLL，**与主程序同权限**，能读写文件、联网、执行任意代码。只加载你信任来源的插件，程序加载前会明确提示。
  - 插件开发说明见 `plugins/README.md`，含 ABI 头文件与最小示例。
- 下载缓存位于 `%APPDATA%\MAKASOUNDER\cache\`，文件名形如 `歌曲名_曲目ID.mp3`。「下载并加入列表」会复用缓存；直接播放时每次重新拉取，避免听到旧文件。

### 模组版额外说明

- 运行环境：**Minecraft 26.1.2 + Fabric Loader 0.20.1 + Fabric API 0.155.3**
- 前置：Fabric Language Kotlin（1.14.2 及以上）
- 纯客户端模组，无需装在服务器上。

## 快捷键

离线版 / 在线版：

| 快捷键 | 作用 |
| --- | --- |
| `Space` | 播放 / 暂停 |
| `Ctrl+O` | 添加文件 |
| `Ctrl+Left` / `Ctrl+Right` | 上一首 / 下一首 |
| `Ctrl+Up` / `Ctrl+Down` | 音量 |
| 媒体键 | 播放/暂停、上一首、下一首、停止 |

在线版额外：

| 快捷键 | 作用 |
| --- | --- |
| `Ctrl+F` | 在线搜索 |
| `Ctrl+U` | 上传音乐 |

模组版：

| 按键 | 作用 |
| --- | --- |
| `M` | 播放 / 暂停 |
| `N` | 下一首 |
| `B` | 上一首 |
| `R` | 切换播放模式 |
| `J` | 打开音乐界面 |

按键可在「选项 → 控制 → 按键绑定」的 **MAKASOUNDER 音乐** 分类里改。

## 为什么没有用 TagLib / 没有绑定 BASS 开发库

原始方案里的 BASS + TagLib 要额外 SDK、库文件和 32 位编译配置，往 Dev-C++ 的 MinGW 里一塞就一堆事。所以这里做了两个兼容处理：

1. **元数据**：内置轻量解析器，直接读 ID3v2.3/2.4（含 APIC / USLT / SYLT / ID3v1）、FLAC、Ogg Vorbis、Opus、MP4/M4A、WAV、APEv2。没有 TagLib 静态库，也没有额外 DLL。
2. **音频**：优先动态加载 exe 同目录的 `bass.dll`；有 BASS 就自动启用，并尝试加载 `bass*.dll` 插件。没有 BASS 就回退到 Windows 自带 MCI，再失败就试去掉 ID3 标签的临时副本，最后 DirectShow。普通 MP3 和大多数带封面/特殊标签的 MP3 开箱即用；想要更多格式，把 BASS 官方 DLL 丢进程序目录即可，不用重新编译。

所以：不发售、不分发 BASS DLL；用 BASS 就自己遵守 un4seen 的授权条款。

模组版是另一套思路：Minecraft 自带的 OpenAL 只能播资源包里的 ogg，播不了磁盘上的 mp3。所以模组内置了 JLayer 做 MP3 解码，再通过 Java Sound 独立输出，**不受游戏音量影响，游戏静音也照样能听**。

## 构建

### 离线版 / 在线版

使用 Dev-C++ 自带的 MinGW（GCC 9.2.0，位于 `C:\Program Files (x86)\Dev-Cpp\MinGW32\bin`），C++17，Unicode，静态链接 libgcc / libstdc++。

方法一：批处理（推荐）

```bat
cd Makasounder-Offline
build.bat
```

生成 `build\MAKASOUNDER.exe`。

```bat
cd Makasounder-Online
build.bat
```

生成 `build\MAKASOUNDER-OL.exe`。

Dev-C++ 装在别处就改 `build.bat` 里的 `MINGW` 变量。脚本会自动用 8.3 短路径，免得 `C:\Program Files` 里的空格把 `windres` 预处理搞崩。

方法二：Dev-C++ 工程

- 离线版：打开 `MAKASOUNDER.dev`，编译。
- 在线版：打开 `MAKASOUNDER-OL.dev`，编译。

工程里已经配好 C++17、Unicode、静态链接 libgcc / libstdc++，链接 `comctl32`、`gdiplus`、`shlwapi`、`winmm`、`ole32`、`shell32`、`comdlg32` 等系统库；在线版另加 `ws2_32`、`wininet`。

### 模组版

需要 **JDK 25**（Loom 构建工具要求）和 **Gradle 9.8+**。

```bat
cd Makasounder-FabricOL-26.1.2
gradle build
```

生成 `build\libs\makasounder-mc-1.0.0.jar`，放进 `.minecraft\mods\` 即可。

> 26.1 起 Minecraft 不再混淆，Fabric 也弃用了 Yarn 映射，所以工程里**没有 mappings 配置**，直接用官方类名。

## 使用

### 基本操作

- 点“添加音乐”或“添加文件夹”，也可以把文件 / 文件夹直接拖进主窗口。
- 启动时会自动扫描程序所在目录，把音频加入播放列表。目录太大也可以在“工具 → 扫描软件目录音频”手动重扫。
  - 扫描范围是 exe 所在目录及其子目录，只追加还没在列表里的文件。
  - 一次发现超过 200 首新文件会先弹窗确认；选“否”就这次不导入。
- 双击播放列表里的歌开始播放；回车播放选中项，Delete 删除选中项。
- 用工具栏的**播放模式下拉框**切换顺序 / 单曲 / 随机 / 伪随机。
- 用工具栏的**排序下拉框**切换自定义 / 字典序 / 随机顺序。
- “悬浮窗”按钮：隐藏主界面，显示置顶小窗。
- 设置：“工具 → 设置”。文件关联只写当前用户。

### 悬浮窗

- 拖封面 / 文字区域移动。
- 拖到屏幕边缘松手，约 240ms 缓动收成圆形封面球。
- 鼠标指上去自动展开，移开自动缩回。
- 单击球也会临时展开；鼠标一离开还是缩回，不会赖着不走。
- 拖球移动；把球拖离边缘后，窗口才会作为普通展开窗口保留。
- 右键菜单：返回主界面、展开 / 收起、贴边缩略开关、重置位置、退出。

### 歌词制作器

1. 打开歌曲，菜单“工具 → 歌词制作器”。
2. 第一遍：点“播放”，在右侧输入框里边听边输入歌词，按回车或“添加行”；一行一行加到左侧列表。
3. 第二遍：点“从头开始”，播放回到 0:00，并自动选中第一行还没打轴的歌词。顶部进度条可以直接拖动定位。
4. 听到某一行时按 F8（或点“打轴”/回车），把当前时间写进选中行，然后自动跳到下一行。
5. 双击已打轴的行可以跳转试听；撤销、删除行用来修正。
6. 点“保存 LRC”，歌词写到歌曲同目录的同名 `.lrc`。

## 在线版：服务器、搜索、上传与歌词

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

### 离线使用

在线版本身也是完整的离线播放器：不配置服务器时，本地功能照常可用；只是搜不了在线曲库，也传不了歌。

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
> 详见 `Makasounder-Online/server/README.md` 顶部警告。

服务端在在线版目录的 `server/`，纯 Python 标准库实现，Windows 和 Linux 都能直接跑：

```bash
# Windows
python server.py --port 8080 --music ./music

# Linux
python3 server.py --port 8080 --music ./music
```

把音频丢进 `music/` 目录就能被搜索；同名 `.lrc` 会被当作歌词返回，内嵌 `APIC` 封面可被下载。支持 `--private` 私有模式（需登录），默认公开模式。上传的文件先进 `uploads/` 等审核，批准后才进曲库。歌词版本存在 `lyrics/` 下。

## 模组版：目录与配置

装好后首次启动会在游戏目录自动创建：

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

- `server`：服务器地址
- `username` / `password`：公开服务器可留空

> 注意：密码以明文保存在 ini 里，只在个人电脑上用，别把这个文件分享出去。

## 命令行

```text
MAKASOUNDER.exe "C:\Music\song.mp3"
MAKASOUNDER.exe --float "C:\Music\song.mp3"
MAKASOUNDER.exe --float
```

在线版把 `MAKASOUNDER.exe` 换成 `MAKASOUNDER-OL.exe`，参数一样。

- 普通启动：显示主界面并播放文件。
- `--float`：不创建主界面，直接显示悬浮窗并播放。
- 文件关联注册的默认命令**不带** `--float`；设置里可以选“双击 MP3 时直达悬浮窗”。

## 目录

```text
Makasounder-Offline/          离线版
├─ src/                       C++ 源码
├─ assets/                    图标、占位封面
├─ MAKASOUNDER.rc             资源
├─ app.manifest               Windows 7–11 兼容清单
├─ build.bat                  MinGW 构建脚本
├─ MAKASOUNDER.dev            Dev-C++ 工程
├─ Makefile
└─ README.md

Makasounder-Online/           在线版
├─ src/                       C++ 源码（含 http_client / json / online / plugin）
├─ assets/                    图标、占位封面
├─ server/                    社区服务器（Python，Windows/Linux）
│  ├─ server.py
│  └─ README.md
├─ plugins/                   插件 ABI 与示例说明
├─ MAKASOUNDER.rc             资源（含服务器设置、在线搜索、上传音乐、歌词版本对话框）
├─ app.manifest
├─ build.bat                  MinGW 构建脚本
├─ MAKASOUNDER-OL.dev         Dev-C++ 工程
└─ README.md

Makasounder-FabricOL-26.1.2/  模组版
├─ src/main/kotlin/           Kotlin 源码
├─ src/main/resources/        fabric.mod.json、图标、语言文件
├─ dist/                      可直接安装的 jar
├─ build.gradle.kts
├─ settings.gradle.kts
├─ gradle.properties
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
- （在线版）服务器地址、用户名、登录 token

下载缓存（在线版）：`%APPDATA%\MAKASOUNDER\cache\`

模组版配置：`.minecraft\mods\mksdr\remotemusic.ini`

## 已知限制

- 无 BASS 时，FLAC / AAC / OPUS / APE 等格式可能只有标签和封面，不能播放；请放入 32 位 BASS 官方 DLL（`bass.dll`）和对应插件（如 `bassflac.dll`、`bass_aac.dll`、`bassopus.dll`、`basswma.dll`、`bass_ape.dll`）。
- MCI 在部分 Windows 版本上音量命令无效，音量以系统混音器为准。
- 临时无标签副本放在 `%TEMP%\MAKASOUNDER`，切歌或退出时删除；程序被强制结束的话，残留文件可以直接删，不影响原文件。
- DirectShow 回退依赖系统已安装的解码器；极少数损坏文件仍可能无法播放。
- Windows 10/11 的默认应用保护可能覆盖 `HKCU\Software\Classes\.mp3`；设置后还被别的播放器打开，就去“设置 → 应用 → 默认应用”里手动选 MAKASOUNDER。
- 歌词制作器是“第一遍录词、第二遍打轴”的两遍式轻量版本，没有波形图；已打轴的行可以双击跳转试听。
- 不支持托盘图标、封面联网获取。
- 笔记本 Fn 媒体键通过 Windows 标准媒体键消息处理，程序窗口或制作器在前台时生效；不抢别的播放器全局热键。
- 悬浮球贴边时是“悬停临时展开、移开自动缩回”；想让悬浮窗长期展开，把球拖离屏幕边缘。
- 为了兼容旧机器和高 DPI，程序不声明 DPI 感知，由 Windows 统一缩放；高 DPI 下会有点系统级模糊，但窗口不会被缩小或截断。
- 编译用 C++17（Dev-C++ 9.2.0 对 C++20 支持有限），代码不依赖 C++20 特性。

在线版额外限制：

- 客户端只支持 Windows（Win32 原生控件）；服务器支持 Windows / Linux / macOS。
- 客户端目前只支持 HTTP，不支持 HTTPS；公网部署建议放反向代理后面。
- 公开模式下任何能访问服务器的人都能搜索和下载，按需用 `--private`。
- 上传音乐要服主审核，不是提交完立刻上架。
- 服务器设置里没有“公开模式开关”；公开还是私有，由服务器启动参数决定。
- 服务端密码以无盐 SHA-256 保存、token 仅存内存（重启服务器后要重新登录），只适合小规模 / 自用部署。
- 登录 token 会保存在本机 `settings.ini` 里，注意本机账户安全。
- 插件为 32 位 DLL（与主程序位数一致），且无沙箱隔离。
- 歌词版本排序规则固定为“赞多优先，同赞取最早”，暂不支持按时间倒序。

模组版额外限制：

- 仅支持 Minecraft 26.1.2 + Fabric 0.20.1。
- 本地解码用 JLayer，目前只保证 MP3 稳定；FLAC / OGG 等依赖 JVM 的 Java Sound 支持，可能无法播放。
- 模组版没有悬浮窗、歌词制作器、文件关联、列表排序和插件系统。
- 音乐通过 Java Sound 独立输出，不跟随游戏音量条。
- 暂不支持拖动进度条跳转（解码流无法精确定位）。

## 免责声明

使用本软件前请阅读 [**DISCLAIMER.md**](DISCLAIMER.md)。核心要点：

- 本软件按**现状（AS IS）**提供，不附带任何担保；使用风险自负。
- 本软件**不含任何音乐内容**，仅是一个播放器。你播放的内容，其版权与授权**由你自行负责**。
- 在线功能是**通用通信能力**：连哪台服务器、上面有什么内容，与你无关也与作者无关。
- 上传者是上传行为的**唯一责任主体**；服务器运营者须自行建立审核与投诉机制。
- 插件：作者不审核、不背书第三方插件；插件与主程序同权限，加载风险自负。
- 服务端 DEMO 存在已知安全缺陷，因直接部署导致的安全事件作者不承担责任。
- 若你是权利人认为某服务器侵权，请**直接联系该服务器运营者**。

## 许可证

应用本体无需商用许可，二开全程遵循 WTFPL v2，宽松许可，允许任意用途。

Copyright © 2026 MakaZS-TonZhoo

This work is free. You can redistribute it and/or modify it under the terms of the Do What The Fuck You Want To Public License, Version 2, as published by Sam Hocevar. See the [LICENSE](https://github.com/Mzstongzhu/makasounder/blob/main/LICENSE) file for more details.

### 第三方组件

**BASS 音频库**（可选，不分发）：版权归 Un4seen Developments Ltd. 所有，免费使用完全免费；商用时按照版权方要求，需向 [un4seen](https://www.un4seen.com/) 购买许可证。

**JLayer 1.0.1**（模组版内置）：版权归 JavaZOOM 所有，遵循 **LGPL-2.1**。

> 我们以**独立未修改的 jar** 形式打包 JLayer，未做加密或反替换保护，并提供了替换方法、源码获取途径与完整许可证文本。
> 详见 [**LGPL-NOTICE.md**](LGPL-NOTICE.md) 与 [`third-party/jlayer/`](third-party/jlayer/)。
> 由于是独立 jar 动态调用，本项目的代码**不需要**改为 LGPL，可继续使用 WTFPL v2。

**Minecraft / Fabric**：Minecraft 版权归 Mojang Studios / Microsoft 所有，Fabric 版权归 FabricMC 所有。本模组为**非官方**作品，与二者无任何关联。
