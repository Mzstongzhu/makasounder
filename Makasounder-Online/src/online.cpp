#include "online.h"

#include "common.h"
#include "json.h"

#include <wininet.h>

#include <sstream>

namespace mk {

namespace {

std::wstring EscapeJson(const std::wstring& text) {
    std::wstring out;
    for (wchar_t c : text) {
        if (c == L'"') out += L"\\\"";
        else if (c == L'\\') out += L"\\\\";
        else if (c == L'\n') out += L"\\n";
        else if (c == L'\r') out += L"\\r";
        else if (c == L'\t') out += L"\\t";
        else out.push_back(c);
    }
    return out;
}

}  // namespace

OnlineService::OnlineService() {
    std::wstring cache = JoinPath(GetAppDataDir(), L"cache");
    CreateDirectoryW(cache.c_str(), nullptr);
}

void OnlineService::SetServer(const std::wstring& baseUrl) {
    server_ = baseUrl;
    token_.clear();
    username_.clear();
    http_.SetServer(baseUrl);
}

void OnlineService::SetToken(const std::wstring& token) {
    token_ = token;
    http_.SetToken(token);
}

void OnlineService::ClearToken() {
    token_.clear();
    username_.clear();
    http_.SetToken(L"");
}

std::wstring OnlineService::CacheDir() const {
    return JoinPath(GetAppDataDir(), L"cache");
}

bool OnlineService::TestConnection(std::wstring& error) {
    HttpResponse response = http_.Get(L"/api/ping");
    if (!response.ok) {
        error = response.error.empty() ? L"无法连接到服务器" : response.error;
        return false;
    }
    return true;
}

bool OnlineService::Login(const std::wstring& username, const std::wstring& password,
                          std::wstring& error) {
    std::wstringstream body;
    body << L"{\"username\":\"" << username << L"\",\"password\":\"" << password << L"\"}";
    HttpResponse response = http_.Post(L"/api/login", WideToUtf8(body.str()));
    if (!response.ok) {
        error = response.error.empty() ? L"登录失败" : response.error;
        if (!response.text.empty()) {
            JsonValue json = JsonParser::Parse(WideToUtf8(response.text));
            std::wstring msg = json.String("error");
            if (!msg.empty()) error = msg;
        }
        return false;
    }
    JsonValue json = JsonParser::Parse(WideToUtf8(response.text));
    token_ = json.String("token");
    username_ = json.String("username");
    if (token_.empty()) {
        error = L"服务器未返回 token";
        return false;
    }
    http_.SetToken(token_);
    return true;
}

bool OnlineService::Register(const std::wstring& username, const std::wstring& password,
                             std::wstring& error) {
    std::wstringstream body;
    body << L"{\"username\":\"" << username << L"\",\"password\":\"" << password << L"\"}";
    HttpResponse response = http_.Post(L"/api/register", WideToUtf8(body.str()));
    if (!response.ok) {
        error = response.error.empty() ? L"注册失败" : response.error;
        if (!response.text.empty()) {
            JsonValue json = JsonParser::Parse(WideToUtf8(response.text));
            std::wstring msg = json.String("error");
            if (!msg.empty()) error = msg;
        }
        return false;
    }
    return Login(username, password, error);
}

std::vector<OnlineTrack> OnlineService::Search(const std::wstring& query,
                                               std::wstring& error) {
    std::vector<OnlineTrack> results;
    if (query.empty()) return results;
    std::wstring path = L"/api/search?q=" + UrlEncode(query);
    HttpResponse response = http_.Get(path);
    if (!response.ok) {
        error = response.error.empty() ? L"搜索失败" : response.error;
        return results;
    }
    JsonValue json = JsonParser::Parse(WideToUtf8(response.text));
    if (!json.IsArray()) return results;
    for (const auto& item : json.arrayValue) {
        OnlineTrack track;
        track.id = item.String("id");
        track.title = item.String("title");
        track.artist = item.String("artist");
        track.album = item.String("album");
        track.duration = item.String("duration");
        track.downloadUrl = item.String("download");
        track.streamUrl = item.String("stream");
        track.ext = item.String("ext");
        track.hasLyrics = item.Number("lyrics", 0) != 0;
        track.hasArtwork = item.Number("artwork", 0) != 0;
        if (track.id.empty()) continue;
        results.push_back(std::move(track));
    }
    return results;
}

bool OnlineService::DownloadTrack(const OnlineTrack& track, std::wstring& savePath,
                                  std::wstring& error, bool reuseCache) {
    if (track.downloadUrl.empty()) {
        error = L"该曲目没有可下载的地址";
        return false;
    }
    std::wstring filename = track.title.empty() ? track.id : track.title;
    for (wchar_t& c : filename) {
        if (c == L'\\' || c == L'/' || c == L':' || c == L'*' || c == L'?' || c == L'"' ||
            c == L'<' || c == L'>' || c == L'|')
            c = L'_';
    }
    if (filename.size() > 80) filename = filename.substr(0, 80);
    std::wstring ext = track.ext.empty() ? L".mp3" : ToLower(track.ext);
    if (ext.empty() || ext[0] != L'.') ext = L"." + ext;
    savePath = JoinPath(CacheDir(), filename + L"_" + track.id + ext);
    // 播放时必须每次重新下载到独立文件，避免复用同一缓存导致切歌后仍在放旧歌。
    // 只有显式“下载并加入列表”才复用缓存。
    if (reuseCache && FileExists(savePath)) return true;
    if (!reuseCache) {
        wchar_t stamp[64];
        _snwprintf(stamp, 64, L"_p%lu_%lu", GetCurrentProcessId(), GetTickCount());
        stamp[63] = 0;
        savePath = JoinPath(CacheDir(), filename + L"_" + track.id + stamp + ext);
    }
    std::wstring url = track.downloadUrl;
    if (url.compare(0, 7, L"http://") != 0 && url.compare(0, 8, L"https://") != 0) {
        url = server_ + url;
    }
    // 直接 URL 下载走 WinINet，避免 HttpClient 再拆一次域名
    wchar_t tempDir[MAX_PATH] = {};
    if (GetTempPathW(MAX_PATH, tempDir) == 0) {
        error = L"无法获取临时目录";
        return false;
    }
    wchar_t tempName[64];
    _snwprintf(tempName, 64, L"mks_dl_%lu_%lu.tmp", GetCurrentProcessId(), GetTickCount());
    tempName[63] = 0;
    std::wstring tempFile = JoinPath(tempDir, tempName);
    HINTERNET net = InternetOpenW(L"MAKASOUNDER-OL/1.0", INTERNET_OPEN_TYPE_PRECONFIG,
                                  nullptr, nullptr, 0);
    if (!net) {
        error = L"无法初始化网络";
        return false;
    }
    HINTERNET req = InternetOpenUrlW(
        net, url.c_str(),
        token_.empty() ? nullptr : (L"Authorization: Bearer " + token_).c_str(), 0,
        INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0);
    if (!req) {
        InternetCloseHandle(net);
        error = L"无法打开下载地址";
        return false;
    }
    HANDLE file = CreateFileW(tempFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        InternetCloseHandle(req);
        InternetCloseHandle(net);
        error = L"无法写入缓存";
        return false;
    }
    std::vector<uint8_t> buffer(64 * 1024);
    DWORD read = 0;
    bool ok = true;
    for (;;) {
        if (!InternetReadFile(req, buffer.data(), static_cast<DWORD>(buffer.size()), &read)) {
            ok = false;
            break;
        }
        if (read == 0) break;
        DWORD written = 0;
        if (!WriteFile(file, buffer.data(), read, &written, nullptr) || written != read) {
            ok = false;
            break;
        }
    }
    CloseHandle(file);
    InternetCloseHandle(req);
    InternetCloseHandle(net);
    if (!ok || !MoveFileExW(tempFile.c_str(), savePath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tempFile.c_str());
        error = L"下载失败";
        savePath.clear();
        return false;
    }
    return true;
}

std::wstring OnlineService::DownloadLyrics(const OnlineTrack& track, std::wstring& error) {
    if (!track.hasLyrics) return {};
    std::wstring path = L"/api/lyrics/" + track.id;
    HttpResponse response = http_.Get(path);
    if (!response.ok) {
        error = response.error;
        return {};
    }
    return response.text;
}

std::wstring OnlineService::DownloadArtwork(const OnlineTrack& track, std::wstring& error) {
    if (!track.hasArtwork) return {};
    std::wstring path = L"/api/artwork/" + track.id;
    std::wstring filename = track.id + L".jpg";
    std::wstring savePath = JoinPath(CacheDir(), filename);
    if (FileExists(savePath)) return savePath;
    HttpResponse response = http_.Download(path, savePath);
    if (!response.ok) {
        error = response.error;
        DeleteFileW(savePath.c_str());
        return {};
    }
    return savePath;
}

std::vector<OnlineTrack> OnlineService::Library(std::wstring& error) {
    std::vector<OnlineTrack> results;
    HttpResponse response = http_.Get(L"/api/search?q=");
    if (!response.ok) {
        error = response.error.empty() ? L"无法获取曲库" : response.error;
        return results;
    }
    JsonValue json = JsonParser::Parse(WideToUtf8(response.text));
    if (!json.IsArray()) return results;
    for (const auto& item : json.arrayValue) {
        OnlineTrack track;
        track.id = item.String("id");
        track.title = item.String("title");
        track.artist = item.String("artist");
        track.album = item.String("album");
        track.duration = item.String("duration");
        track.downloadUrl = item.String("download");
        track.streamUrl = item.String("stream");
        track.ext = item.String("ext");
        track.hasLyrics = item.Number("lyrics", 0) != 0;
        track.hasArtwork = item.Number("artwork", 0) != 0;
        if (track.id.empty()) continue;
        results.push_back(std::move(track));
    }
    return results;
}

std::optional<OnlineTrack> OnlineService::LibraryPage(int page, int pageSize, std::wstring& error) {
    (void)page; (void)pageSize; (void)error;
    return std::nullopt;
}

std::vector<LyricVersion> OnlineService::LyricVersions(const std::wstring& trackId,
                                                       std::wstring& error) {
    std::vector<LyricVersion> out;
    HttpResponse r = http_.Get(L"/api/lyrics/" + trackId + L"/versions");
    if (!r.ok) {
        error = r.error;
        return out;
    }
    JsonValue j = JsonParser::Parse(WideToUtf8(r.text));
    if (!j.IsArray()) return out;
    for (const auto& item : j.arrayValue) {
        LyricVersion v;
        v.id = item.String("id");
        v.track = item.String("track");
        v.author = item.String("author");
        v.likes = static_cast<int>(item.Number("likes", 0));
        v.created = static_cast<long long>(item.Number("created", 0));
        out.push_back(v);
    }
    return out;
}

std::wstring OnlineService::LyricContent(const std::wstring& trackId,
                                         const std::wstring& versionId, std::wstring& error) {
    std::wstring path = versionId.empty() ? L"/api/lyrics/" + trackId
                                          : L"/api/lyrics/" + trackId + L"/v/" + versionId;
    HttpResponse r = http_.Get(path);
    if (!r.ok) {
        error = r.error;
        return L"";
    }
    return r.text;
}

bool OnlineService::UploadLyrics(const std::wstring& trackId, const std::wstring& content,
                                 std::wstring& error) {
    std::wstringstream body;
    body << L"{\"track\":\"" << trackId << L"\",\"content\":\""
         << EscapeJson(content) << L"\"}";
    HttpResponse r = http_.Post(L"/api/lyrics/upload", WideToUtf8(body.str()));
    if (!r.ok) {
        error = r.error;
        return false;
    }
    return true;
}

int OnlineService::LikeLyrics(const std::wstring& trackId, const std::wstring& versionId,
                              std::wstring& error) {
    std::wstringstream body;
    body << L"{\"track\":\"" << trackId << L"\",\"version\":\"" << versionId << L"\"}";
    HttpResponse r = http_.Post(L"/api/lyrics/like", WideToUtf8(body.str()));
    if (!r.ok) {
        error = r.error;
        return -1;
    }
    JsonValue j = JsonParser::Parse(WideToUtf8(r.text));
    return static_cast<int>(j.Number("likes", 0));
}
bool OnlineService::UploadTrack(const std::wstring& localPath, std::wstring& error) {
    std::vector<uint8_t> bytes;
    if (!ReadWholeFile(localPath, bytes, 512u * 1024u * 1024u)) {
        error = L"无法读取文件";
        return false;
    }
    // 服务器接收 multipart 太复杂，改用简单协议：POST /api/upload，body 为文件内容，头里带文件名
    std::wstring name = FileNameOf(localPath);
    HttpResponse response = http_.UploadFile(L"/api/upload", name, bytes);
    if (!response.ok) {
        error = response.error.empty() ? L"上传失败" : response.error;
        return false;
    }
    return true;
}

}  // namespace mk
