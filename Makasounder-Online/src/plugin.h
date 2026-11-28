#pragma once

#include <string>
#include <vector>

#include <windows.h>

namespace mk {

class App;

struct LoadedPlugin {
    std::wstring path;
    std::wstring name;
    std::wstring version;
    std::wstring author;
    std::wstring description;
    HMODULE module = nullptr;
    void* shutdown = nullptr;
    bool enabled = true;
};

class PluginManager {
public:
    void SetApp(App* app) { app_ = app; }
    void InitHost(HWND mainWnd);

    // 扫描插件目录，返回发现的文件路径
    std::vector<std::wstring> Scan(const std::wstring& dir);
    std::wstring PluginDir() const;

    bool Load(const std::wstring& path, std::wstring& error);
    void UnloadAll();


    const std::vector<LoadedPlugin>& Plugins() const { return plugins_; }

private:
    App* app_ = nullptr;
    HWND mainWnd_ = nullptr;
    std::vector<LoadedPlugin> plugins_;
    std::vector<HWND> pluginButtons_;
    std::vector<HWND> pluginMenus_;
};



// 全局宿主 API（插件回调入口）
extern "C" void MkHost_PlayPause();
extern "C" void MkHost_Next();
extern "C" void MkHost_Prev();
extern "C" void MkHost_Seek(double seconds);
extern "C" double MkHost_GetPosition();
extern "C" double MkHost_GetDuration();
extern "C" int MkHost_IsPlaying();
extern "C" int MkHost_GetPlaylistCount();
extern "C" const wchar_t* MkHost_GetTrackTitle(int index);
extern "C" const wchar_t* MkHost_GetTrackArtist(int index);
extern "C" int MkHost_GetCurrentIndex();
extern "C" int MkHost_PlayIndex(int index);
extern "C" int MkHost_AddAndPlay(const wchar_t* path, const wchar_t* displayTitle);
extern "C" int MkHost_GetPluginButtonCount();
extern "C" HWND MkHost_GetPluginButton(int index);
extern "C" void MkHost_SetStatusText(const wchar_t* text);
extern "C" HWND MkHost_GetMainWindow();
extern "C" HWND MkHost_GetHostWindow();
extern "C" HWND MkHost_AddButton(const wchar_t* text, void (*onClick)(void*), void* user);
extern "C" HWND MkHost_AddMenuItem(const wchar_t* text, void (*onClick)(void*), void* user);
extern "C" HWND MkHost_GetPlaylistView();
extern "C" int MkHost_RegisterOverlay(HWND overlay);

}  // namespace mk
