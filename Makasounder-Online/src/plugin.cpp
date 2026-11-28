#include "plugin.h"

#include "app.h"
#include "common.h"
#include "plugin_api.h"

#include <commctrl.h>
#include <vector>
#include <cstdio>

#include <algorithm>
#include <vector>
#include <cstdio>
#include <string>

namespace mk {

static App* g_app = nullptr;
static HWND g_mainWnd = nullptr;
static HWND g_hostWnd = nullptr;
static std::wstring g_titleBuffer;
static std::wstring g_artistBuffer;
static MkHostApi g_hostApi{};


static std::wstring PluginDirImpl() {
    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir = exePath;
    size_t slash = dir.find_last_of(L'\\');
    if (slash != std::wstring::npos) dir.resize(slash);
    return JoinPath(dir, L"plugins");
}

void PluginManager::InitHost(HWND mainWnd) {
    mainWnd_ = mainWnd;
    g_mainWnd = mainWnd;
    g_app = app_;
    g_hostApi.apiVersion = MK_PLUGIN_API_VERSION;
    g_hostApi.PlayPause = MkHost_PlayPause;
    g_hostApi.Next = MkHost_Next;
    g_hostApi.Prev = MkHost_Prev;
    g_hostApi.Seek = MkHost_Seek;
    g_hostApi.GetPosition = MkHost_GetPosition;
    g_hostApi.GetDuration = MkHost_GetDuration;
    g_hostApi.IsPlaying = MkHost_IsPlaying;
    g_hostApi.GetPlaylistCount = MkHost_GetPlaylistCount;
    g_hostApi.GetTrackTitle = MkHost_GetTrackTitle;
    g_hostApi.GetTrackArtist = MkHost_GetTrackArtist;
    g_hostApi.GetCurrentIndex = MkHost_GetCurrentIndex;
    g_hostApi.PlayIndex = MkHost_PlayIndex;
    g_hostApi.AddAndPlay = MkHost_AddAndPlay;
    g_hostApi.SetStatusText = MkHost_SetStatusText;
    g_hostApi.GetMainWindow = MkHost_GetMainWindow;
    g_hostApi.GetHostWindow = MkHost_GetHostWindow;
    g_hostApi.AddButton = MkHost_AddButton;
    g_hostApi.AddMenuItem = MkHost_AddMenuItem;
    g_hostApi.GetPlaylistView = MkHost_GetPlaylistView;
    g_hostApi.RegisterOverlay = MkHost_RegisterOverlay;
}

std::wstring PluginManager::PluginDir() const {
    std::wstring dir = PluginDirImpl();
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

std::vector<std::wstring> PluginManager::Scan(const std::wstring& dir) {
    std::vector<std::wstring> found;
    WIN32_FIND_DATAW data{};
    HANDLE h = FindFirstFileW(JoinPath(dir, L"*.dll").c_str(), &data);
    if (h == INVALID_HANDLE_VALUE) return found;
    do {
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        found.push_back(JoinPath(dir, data.cFileName));
    } while (FindNextFileW(h, &data));
    FindClose(h);
    std::sort(found.begin(), found.end());
    return found;
}

static void MkDebugLog(const wchar_t* msg) {
    wchar_t tmp[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, tmp);
    std::wstring file = std::wstring(tmp) + L"mks_plugin.log";
    HANDLE h = CreateFileW(file.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    std::string utf8;
    if (msg) {
        int len = WideCharToMultiByte(CP_UTF8, 0, msg, -1, nullptr, 0, nullptr, nullptr);
        if (len > 1) {
            utf8.resize(static_cast<size_t>(len - 1));
            WideCharToMultiByte(CP_UTF8, 0, msg, -1, &utf8[0], len, nullptr, nullptr);
        }
    }
    utf8 += "\r\n";
    DWORD written = 0;
    WriteFile(h, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
    CloseHandle(h);
}

bool PluginManager::Load(const std::wstring& path, std::wstring& error) {
    MkDebugLog((L"Load: " + path).c_str());
    HMODULE module = LoadLibraryW(path.c_str());
    if (!module) {
        MkDebugLog(L"  LoadLibrary failed");
        error = L"无法加载 DLL（可能缺少依赖或位数不符）";
        return false;
    }
    auto init = reinterpret_cast<MkPluginInitFn>(GetProcAddress(module, "MkPluginInit"));
    auto shutdown =
        reinterpret_cast<MkPluginShutdownFn>(GetProcAddress(module, "MkPluginShutdown"));
    if (!init) {
        FreeLibrary(module);
        error = L"不是有效的 MAKASOUNDER 插件（缺少 MkPluginInit）";
        return false;
    }
    MkPluginInfo info{};
    info.name = L"未命名插件";
    info.version = L"1.0";
    info.author = L"未知";
    info.description = L"";
    MkDebugLog(L"  calling MkPluginInit");
    int initResult = init(&g_hostApi, &info);
    MkDebugLog(initResult == 0 ? L"  init OK" : L"  init failed");
    if (initResult != 0) {
        FreeLibrary(module);
        error = L"插件初始化失败";
        return false;
    }

    LoadedPlugin plugin;
    plugin.path = path;
    plugin.name = info.name ? info.name : L"未命名插件";
    plugin.version = info.version ? info.version : L"";
    plugin.author = info.author ? info.author : L"";
    plugin.description = info.description ? info.description : L"";
    plugin.module = module;
    plugin.shutdown = reinterpret_cast<void*>(shutdown);
    plugins_.push_back(plugin);
    return true;
}

void PluginManager::UnloadAll() {
    for (auto& plugin : plugins_) {
        if (plugin.shutdown) {
            reinterpret_cast<MkPluginShutdownFn>(plugin.shutdown)();
        }
        if (plugin.module) FreeLibrary(plugin.module);
    }
    plugins_.clear();
}

}  // namespace mk

extern "C" void MkHost_PlayPause() {
    if (mk::g_app) mk::g_app->TogglePlayback();
}
extern "C" void MkHost_Next() {
    if (mk::g_app) mk::g_app->PlayNext(true);
}
extern "C" void MkHost_Prev() {
    if (mk::g_app) mk::g_app->PlayPrev();
}
extern "C" void MkHost_Seek(double seconds) {
    if (mk::g_app) mk::g_app->SeekTo(seconds);
}
extern "C" double MkHost_GetPosition() {
    return mk::g_app ? mk::g_app->position : 0.0;
}
extern "C" double MkHost_GetDuration() {
    return mk::g_app ? mk::g_app->duration : 0.0;
}
extern "C" int MkHost_IsPlaying() {
    return (mk::g_app && mk::g_app->audio.IsPlaying()) ? 1 : 0;
}
extern "C" int MkHost_GetPlaylistCount() {
    return mk::g_app ? static_cast<int>(mk::g_app->playlist.size()) : 0;
}
extern "C" const wchar_t* MkHost_GetTrackTitle(int index) {
    if (!mk::g_app || index < 0 || index >= static_cast<int>(mk::g_app->playlist.size()))
        return L"";
    mk::g_titleBuffer = mk::g_app->playlist[static_cast<size_t>(index)].info.title;
    return mk::g_titleBuffer.c_str();
}
extern "C" const wchar_t* MkHost_GetTrackArtist(int index) {
    if (!mk::g_app || index < 0 || index >= static_cast<int>(mk::g_app->playlist.size()))
        return L"";
    mk::g_artistBuffer = mk::g_app->playlist[static_cast<size_t>(index)].info.artist;
    return mk::g_artistBuffer.c_str();
}
extern "C" int MkHost_GetCurrentIndex() {
    return mk::g_app ? mk::g_app->currentIndex : -1;
}
extern "C" int MkHost_PlayIndex(int index) {
    if (!mk::g_app) return 0;
    mk::g_app->PlayIndex(index, true);
    return 1;
}
extern "C" int MkHost_AddAndPlay(const wchar_t* path, const wchar_t* displayTitle) {
    if (!mk::g_app || !path) return -1;
    mk::Track track2;
    track2.path = path;
    if (displayTitle && *displayTitle) track2.info.title = displayTitle;
    mk::g_app->playlist.push_back(track2);
    int idx = static_cast<int>(mk::g_app->playlist.size()) - 1;
    mk::g_app->RefreshPlaylist();
    mk::g_app->PlayIndex(idx, true);
    return idx;
}

extern "C" void MkHost_SetStatusText(const wchar_t* text) {
    if (!mk::g_app || !text) return;
    mk::g_app->statusText = text;
    mk::g_app->UpdateStatus();
}
extern "C" HWND MkHost_GetMainWindow() { return mk::g_mainWnd; }
extern "C" HWND MkHost_GetHostWindow() { return mk::g_hostWnd; }
struct PluginButtonInfo {
    void (*onClick)(void*);
    void* user;
};

static std::vector<PluginButtonInfo*> g_buttonInfos;
static std::vector<HWND> g_pluginButtons;

LRESULT CALLBACK PluginButtonProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam,
                                  UINT_PTR idSubclass, DWORD_PTR refData) {
    (void)idSubclass;
    if (msg == WM_LBUTTONUP) {
        auto* info = reinterpret_cast<PluginButtonInfo*>(refData);
        if (info && info->onClick) info->onClick(info->user);
        return 0;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

int PluginButtonCount() { return static_cast<int>(g_pluginButtons.size()); }

HWND PluginButtonAt(int index) {
    if (index < 0 || index >= static_cast<int>(g_pluginButtons.size())) return nullptr;
    return g_pluginButtons[static_cast<size_t>(index)];
}

extern "C" HWND MkHost_AddButton(const wchar_t* text, void (*onClick)(void*), void* user) {
    if (!mk::g_mainWnd || !text) return nullptr;
    HWND button = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0,
                                  168, 34, mk::g_mainWnd, nullptr, nullptr, nullptr);
    if (!button) return nullptr;
    auto* info = new PluginButtonInfo{onClick, user};
    g_buttonInfos.push_back(info);
    g_pluginButtons.push_back(button);
    SetWindowSubclass(button, PluginButtonProc, 1, reinterpret_cast<DWORD_PTR>(info));
    return button;
}

extern "C" int MkHost_GetPluginButtonCount() { return PluginButtonCount(); }

extern "C" HWND MkHost_GetPluginButton(int index) { return PluginButtonAt(index); }
extern "C" HWND MkHost_AddMenuItem(const wchar_t* text, void (*onClick)(void*), void* user) {
    (void)text;
    (void)onClick;
    (void)user;
    return nullptr;
}
extern "C" HWND MkHost_GetPlaylistView() {
    return nullptr;
}
extern "C" int MkHost_RegisterOverlay(HWND overlay) {
    if (!overlay) return 0;
    mk::g_hostWnd = overlay;
    return 1;
}

