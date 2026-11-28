#pragma once

// MAKASOUNDER 插件 ABI
// 插件编译为 32 位 DLL，导出 MkPluginInit / MkPluginShutdown。
// 注意：插件与主程序同进程运行，拥有完整权限。只加载可信来源的 DLL。

#include <windows.h>

#define MK_PLUGIN_API_VERSION 2

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MkHostApi {
    int apiVersion;
    // 播放控制
    void (*PlayPause)();
    void (*Next)();
    void (*Prev)();
    void (*Seek)(double seconds);
    double (*GetPosition)();
    double (*GetDuration)();
    int (*IsPlaying)();
    // 播放列表
    int (*GetPlaylistCount)();
    const wchar_t* (*GetTrackTitle)(int index);
    const wchar_t* (*GetTrackArtist)(int index);
    int (*GetCurrentIndex)();
    int (*PlayIndex)(int index);
    // 把本地文件加入播放列表并立即播放（返回新曲目索引，失败 -1）
    int (*AddAndPlay)(const wchar_t* path, const wchar_t* displayTitle);
    // 状态
    void (*SetStatusText)(const wchar_t* text);
    HWND (*GetMainWindow)();
    HWND (*GetHostWindow)();
    // 界面扩展
    HWND (*AddButton)(const wchar_t* text, void (*onClick)(void* user), void* user);
    HWND (*AddMenuItem)(const wchar_t* text, void (*onClick)(void* user), void* user);
    HWND (*GetPlaylistView)();
    // 自定义绘制（返回 1 表示插件已负责绘制）
    int (*RegisterOverlay)(HWND overlay);
} MkHostApi;

typedef struct MkPluginInfo {
    const wchar_t* name;
    const wchar_t* version;
    const wchar_t* author;
    const wchar_t* description;
} MkPluginInfo;


// 导出函数签名
typedef int(__stdcall* MkPluginInitFn)(const MkHostApi* host, MkPluginInfo* info);
typedef void(__stdcall* MkPluginShutdownFn)(void);

#ifdef __cplusplus
}
#endif
