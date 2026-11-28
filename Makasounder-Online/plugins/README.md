# MAKASOUNDER 插件开发说明

## 安全警告

插件是第三方 **DLL**，加载后与主程序运行在同一进程、拥有**相同权限**：

- 可读写任意文件、访问网络
- 可修改界面、拦截输入
- 可执行任意代码

**只加载你信任来源的插件。** 程序在打开插件管理时会弹出安全提示。

## 目录

把插件 DLL 放在主程序旁边的 `plugins\` 目录：

```
MAKASOUNDER-OL.exe
plugins\
    my_plugin.dll
```

## 最小示例

```cpp
#include "plugin_api.h"

static const MkHostApi* g_host = nullptr;
static HWND g_btn = nullptr;

static void OnClick(void* user) {
    (void)user;
    g_host->SetStatusText(L"插件按钮被点击");
    g_host->Next();
}

extern "C" __declspec(dllexport) int __stdcall MkPluginInit(
    const MkHostApi* host, MkPluginInfo* info) {
    g_host = host;
    info->name = L"示例插件";
    info->version = L"1.0";
    info->author = L"你的名字";
    info->description = L"演示插件";
    g_btn = host->PlayPause ? nullptr : nullptr;
    return 0;
}

extern "C" __declspec(dllexport) void __stdcall MkPluginShutdown() {
    g_host = nullptr;
}
```

## 编译

用 Dev-C++ 的 MinGW（32 位）编译：

```bat
g++ -shared -std=c++17 -DUNICODE -D_UNICODE -I"..\src" my_plugin.cpp -o my_plugin.dll -static-libgcc -static-libstdc++
```

## 宿主 API

| 函数 | 说明 |
|---|---|
| `PlayPause()` | 播放/暂停 |
| `Next()` / `Prev()` | 下一首/上一首（严格按列表顺序） |
| `Seek(double)` | 跳转到秒 |
| `GetPosition()` / `GetDuration()` | 当前位置/总时长 |
| `IsPlaying()` | 是否正在播放 |
| `GetPlaylistCount()` | 列表内歌曲数 |
| `GetTrackTitle(i)` / `GetTrackArtist(i)` | 第 i 首的标题/艺术家 |
| `GetCurrentIndex()` | 当前播放索引 |
| `PlayIndex(i)` | 播放第 i 首 |
| `SetStatusText(text)` | 在状态栏显示文字 |
| `GetMainWindow()` | 主窗口句柄，可自行创建子控件 |
| `AddButton(text, cb, user)` | 在主窗口创建按钮 |
| `RegisterOverlay(hwnd)` | 注册自定义绘制窗口 |

## 自定义界面

插件可以通过 `GetMainWindow()` 拿到主窗口 HWND，然后用标准 Win32 API 创建任何控件、
绘制任何内容，或者创建自己的顶层窗口。主程序不会干预插件创建的窗口。
