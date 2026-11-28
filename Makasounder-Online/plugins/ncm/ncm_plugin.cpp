// MAKASOUNDER NCM 插件
// 作用：把网易云 .ncm 文件去壳还原成普通 MP3/FLAC，并加入播放列表播放。
//
// 原理：NCM 只是"标准音频 + 元数据壳"，插件解密后写成普通文件，
// 再通过宿主 API 的 AddAndPlay 交给主程序按普通本地文件播放。
// 主程序无需改动任何播放逻辑。

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <commdlg.h>

#include "plugin_api.h"

namespace {

constexpr uint8_t kMagic[8] = {0x43, 0x54, 0x45, 0x4E, 0x46, 0x44, 0x41, 0x4D};
constexpr uint8_t kCoreKey[17] = {0x68, 0x7A, 0x48, 0x52, 0x41, 0x6D, 0x73, 0x6F,
                                  0x35, 0x6B, 0x49, 0x6E, 0x62, 0x61, 0x78, 0x57, 0x00};

const MkHostApi* g_host = nullptr;
HWND g_button = nullptr;
std::wstring g_lastOutput;

// ---------- 工具 ----------
std::wstring JoinPath(const std::wstring& a, const std::wstring& b) {
    if (!a.empty() && a.back() == L'\\') return a + b;
    return a + L"\\" + b;
}

std::wstring TempDir() {
    wchar_t buf[MAX_PATH] = {};
    GetTempPathW(MAX_PATH, buf);
    std::wstring dir = JoinPath(buf, L"MAKASOUNDER\\ncm-plugin");
    std::wstring base = JoinPath(buf, L"MAKASOUNDER");
    CreateDirectoryW(base.c_str(), nullptr);
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}

std::wstring ExeDir() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p = buf;
    size_t slash = p.find_last_of(L'\\');
    return slash == std::wstring::npos ? p : p.substr(0, slash);
}

bool ReadAll(const std::wstring& path, std::vector<uint8_t>& out) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(f, &size) || size.QuadPart <= 0 || size.QuadPart > (512LL << 20)) {
        CloseHandle(f);
        return false;
    }
    out.resize(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    bool ok = ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &read, nullptr) &&
              read == out.size();
    CloseHandle(f);
    return ok;
}

uint32_t LE32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

// ---------- RC4 密钥流 ----------
void BuildBox(const uint8_t* key, size_t len, uint8_t* box) {
    for (int i = 0; i < 256; ++i) box[i] = static_cast<uint8_t>(i);
    uint8_t last = 0;
    for (int i = 0; i < 256; ++i) {
        uint8_t swap = box[i];
        uint8_t off = static_cast<uint8_t>(swap + last + key[i % len]);
        box[i] = box[off];
        box[off] = swap;
        last = off;
    }
}

inline uint8_t Stream(uint8_t* box, uint8_t& k1, uint8_t& k2) {
    k1 = static_cast<uint8_t>(k1 + 1);
    k2 = static_cast<uint8_t>(box[k1] + k2);
    uint8_t swap = box[k1];
    box[k1] = box[k2];
    box[k2] = swap;
    return box[static_cast<uint8_t>(box[k1] + box[k2])];
}

// ---------- 去壳 ----------
// 直接在原始字节里搜索密钥标识串（存的是异或 0x64 后的形式），
// 不依赖头部长度字段，可绕开各种结构变体。
size_t FindKeyMarker(const std::vector<uint8_t>& data) {
    const char* marker = "neteasecloudmusic";
    const size_t len = 17;
    uint8_t scrambled[17];
    for (size_t i = 0; i < len; ++i) {
        scrambled[i] = static_cast<uint8_t>(marker[i]) ^ 0x64;
    }
    if (data.size() < len) return std::wstring::npos;
    for (size_t i = 0; i + len <= data.size(); ++i) {
        if (memcmp(data.data() + i, scrambled, len) == 0) return i;
    }
    return std::wstring::npos;
}

bool Decrypt(const std::wstring& ncmPath, std::wstring& outPath, std::wstring& error,
             std::wstring& title) {
    std::vector<uint8_t> data;
    if (!ReadAll(ncmPath, data)) {
        error = L"无法读取文件";
        return false;
    }
    if (data.size() < 32 || memcmp(data.data(), kMagic, 8) != 0) {
        error = L"不是有效的 NCM 文件";
        return false;
    }

    // 硬解：定位密钥标识串，后面跟的就是 32 字节音频密钥
    size_t markerPos = FindKeyMarker(data);
    if (markerPos == std::wstring::npos) {
        error = L"未找到 NCM 密钥标识";
        return false;
    }
    size_t rawKeyStart = markerPos + 17;
    if (rawKeyStart + 16 > data.size()) {
        error = L"NCM 密钥长度不足";
        return false;
    }
    std::vector<uint8_t> rawKey(data.begin() + static_cast<long>(rawKeyStart),
                                data.begin() + static_cast<long>(rawKeyStart) + 32);
    // 密钥在文件里是异或 0x64 存储的，必须先还原
    for (auto& b : rawKey) b ^= 0x64;

    // 密钥区之后是：元数据长度 + 元数据 + crc + gap + 封面长度 + 封面 + 音频
    size_t pos = rawKeyStart + 32;
    if (pos + 4 > data.size()) {
        error = L"NCM 结构损坏";
        return false;
    }
    uint32_t metaLen = LE32(data.data() + pos);
    pos += 4;
    if (pos + metaLen > data.size()) {
        // 长度字段异常时直接跳过元数据段，从封面长度处继续
        metaLen = 0;
        pos = rawKeyStart + 32 + 4;
    }
    pos += metaLen + 4 + 5;  // 元数据 + crc + gap

    size_t audioStart = std::wstring::npos;
    if (pos + 4 <= data.size()) {
        uint32_t coverLen = LE32(data.data() + pos);
        size_t candidate = pos + 4 + coverLen;
        if (candidate < data.size()) {
            audioStart = candidate;
        }
    }
    // 保底：扫描已知音频魔数，定位真正的音频起点
    if (audioStart == std::wstring::npos) {
        static const char* kAudioMagics[] = {"ID3", "fLaC", "OggS", "RIFF"};
        for (size_t i = pos; i + 4 < data.size(); ++i) {
            bool hit = false;
            for (const char* mg : kAudioMagics) {
                if (memcmp(data.data() + i, mg, 4) == 0) {
                    hit = true;
                    break;
                }
            }
            if (!hit && memcmp(data.data() + i + 4, "ftyp", 4) == 0) hit = true;
            if (hit) {
                audioStart = i;
                break;
            }
        }
    }
    if (audioStart == std::wstring::npos || audioStart >= data.size()) {
        error = L"NCM 未找到音频数据";
        return false;
    }
    pos = audioStart;

    uint8_t box[256];
    BuildBox(rawKey.data(), rawKey.size(), box);
    uint8_t k1 = 0, k2 = 0;
    std::vector<uint8_t> audio;
    audio.reserve(data.size() - pos);
    for (size_t i = pos; i < data.size(); ++i) {
        audio.push_back(data[i] ^ Stream(box, k1, k2));
    }

    // 按魔数判断真实格式
    std::wstring ext = L".mp3";
    if (audio.size() > 4 && memcmp(audio.data(), "fLaC", 4) == 0) ext = L".flac";
    else if (audio.size() > 4 && memcmp(audio.data(), "OggS", 4) == 0) ext = L".ogg";
    else if (audio.size() > 12 && memcmp(audio.data() + 4, "ftyp", 4) == 0) ext = L".m4a";

    // 用源文件名做输出名
    std::wstring stem = ncmPath.substr(ncmPath.find_last_of(L"\\/") + 1);
    size_t dot = stem.find_last_of(L'.');
    if (dot != std::wstring::npos) stem = stem.substr(0, dot);
    // 去掉文件名中 Windows 不允许的字符（不能动目录部分的盘符冒号）
    for (wchar_t& c : stem) {
        if (c == L':' || c == L'*' || c == L'?' || c == L'"' || c == L'<' || c == L'>' ||
            c == L'|') {
            c = L'_';
        }
    }
    if (stem.empty()) stem = L"track";
    title = stem;
    outPath = JoinPath(TempDir(), stem + ext);

    HANDLE f = CreateFileW(outPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        error = L"无法写入临时文件";
        return false;
    }
    DWORD written = 0;
    bool ok = WriteFile(f, audio.data(), static_cast<DWORD>(audio.size()), &written, nullptr) &&
              written == audio.size();
    CloseHandle(f);
    if (!ok) {
        DeleteFileW(outPath.c_str());
        error = L"写入失败";
        return false;
    }
    return true;
}

// ---------- 界面 ----------
void ShowError(const std::wstring& text) {
    if (g_host) g_host->SetStatusText(text.c_str());
}

void ConvertSelected(const wchar_t* filePath) {
    if (!filePath || !*filePath) return;
    std::wstring out, error, title;
    if (!Decrypt(filePath, out, error, title)) {
        ShowError(L"[NCM] " + error);
        return;
    }
    g_lastOutput = out;
    ShowError(L"[NCM] 已解密：" + title);
    if (g_host && g_host->AddAndPlay) {
        g_host->AddAndPlay(out.c_str(), title.c_str());
    }
}

void OnPluginButton(void* user) {
    (void)user;
    wchar_t file[MAX_PATH] = {};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_host ? g_host->GetMainWindow() : nullptr;
    ofn.lpstrFilter = L"网易云音乐 (*.ncm)\0*.ncm\0所有文件\0*.*\0\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) ConvertSelected(file);
}

}  // namespace

extern "C" __declspec(dllexport) int __stdcall MkPluginInit(const MkHostApi* host,
                                                            MkPluginInfo* info) {
    g_host = host;
    info->name = L"NCM 播放支持";
    info->version = L"1.0";
    info->author = L"MAKASOUNDER";
    info->description = L"自动解密网易云 .ncm 文件并加入播放列表";
    g_button = host->AddButton(L"打开 NCM", OnPluginButton, nullptr);
    return 0;
}

extern "C" __declspec(dllexport) void __stdcall MkPluginShutdown() {
    if (!g_lastOutput.empty()) {
        DeleteFileW(g_lastOutput.c_str());
        g_lastOutput.clear();
    }
    g_host = nullptr;
}
