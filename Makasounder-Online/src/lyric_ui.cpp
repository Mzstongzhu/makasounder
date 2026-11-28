#include "app.h"

#include "common.h"
#include "lyric_version.h"
#include "online.h"
#include "resource.h"

#include <ctime>
#include <cwchar>
#include <string>
#include <vector>

namespace mk {

namespace {

std::vector<LyricVersion> g_versions;
std::wstring g_versionsTrack;
int g_versionsSelected = -1;

std::wstring Num(long long v) {
    wchar_t b[32];
    _snwprintf(b, 32, L"%lld", v);
    b[31] = 0;
    return b;
}

std::wstring TimeText(long long epoch) {
    if (epoch <= 0) return L"";
    time_t t = static_cast<time_t>(epoch);
    struct tm* tmValue = localtime(&t);
    if (!tmValue) return L"";
    wchar_t buffer[64] = {};
    wcsftime(buffer, 64, L"%Y-%m-%d %H:%M", tmValue);
    return buffer;
}

void FillVersionList(HWND list) {
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (const auto& v : g_versions) {
        std::wstring line = L"👍 " + Num(v.likes) + L"  ·  " +
                            (v.author.empty() ? L"匿名" : v.author) + L"  ·  " +
                            TimeText(v.created);
        SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
    }
}

}  // namespace

INT_PTR CALLBACK LyricVersionsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    App* app = reinterpret_cast<App*>(GetWindowLongPtrW(dialog, GWLP_USERDATA));
    switch (message) {
        case WM_INITDIALOG: {
            app = reinterpret_cast<App*>(lParam);
            SetWindowLongPtrW(dialog, GWLP_USERDATA, reinterpret_cast<LPARAM>(app));
            g_versions.clear();
            g_versionsSelected = -1;
            for (const auto& t : app->libraryTracks) {
                if (t.id == app->onlineTrackId) {
                    g_versionsTrack = t.id;
                    break;
                }
            }
            if (g_versionsTrack.empty()) g_versionsTrack = app->onlineTrackId;
            std::wstring error;
            g_versions = app->online.LyricVersions(g_versionsTrack, error);
            FillVersionList(GetDlgItem(dialog, IDC_LV_LIST));
            SetDlgItemTextW(dialog, IDC_LV_STATUS,
                            g_versions.empty() ? L"该歌曲暂无服务器歌词"
                                               : L"按点赞排序，同赞取最早");
            return TRUE;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_LV_LIST && HIWORD(wParam) == LBN_SELCHANGE) {
                g_versionsSelected =
                    static_cast<int>(SendDlgItemMessageW(dialog, IDC_LV_LIST, LB_GETCURSEL, 0, 0));
                return TRUE;
            }
            if (id == IDOK) {
                if (g_versionsSelected >= 0 &&
                    g_versionsSelected < static_cast<int>(g_versions.size())) {
                    auto& v = g_versions[static_cast<size_t>(g_versionsSelected)];
                    std::wstring error;
                    std::wstring content = app->online.LyricContent(v.track, v.id, error);
                    if (!content.empty()) {
                        app->lyrics.LoadTextForOnline(content);
                        app->RefreshLyrics(true);
                        SetDlgItemTextW(dialog, IDC_LV_STATUS, L"已切换到该版本");
                    } else {
                        SetDlgItemTextW(dialog, IDC_LV_STATUS, (L"加载失败：" + error).c_str());
                    }
                }
                return TRUE;
            }
            if (id == IDC_LYRIC_LIKE) {
                int sel = static_cast<int>(
                    SendDlgItemMessageW(dialog, IDC_LV_LIST, LB_GETCURSEL, 0, 0));
                if (sel < 0 || sel >= static_cast<int>(g_versions.size())) return TRUE;
                std::wstring error;
                int likes = app->online.LikeLyrics(g_versions[static_cast<size_t>(sel)].track,
                                                   g_versions[static_cast<size_t>(sel)].id, error);
                if (likes >= 0) {
                    g_versions[static_cast<size_t>(sel)].likes = likes;
                    FillVersionList(GetDlgItem(dialog, IDC_LV_LIST));
                    SendDlgItemMessageW(dialog, IDC_LV_LIST, LB_SETCURSEL, sel, 0);
                    SetDlgItemTextW(dialog, IDC_LV_STATUS, L"已点赞");
                } else {
                    SetDlgItemTextW(dialog, IDC_LV_STATUS, (L"点赞失败：" + error).c_str());
                }
                return TRUE;
            }
            if (id == IDCANCEL) {
                EndDialog(dialog, IDCANCEL);
                return TRUE;
            }
            break;
        }
        default: break;
    }
    return FALSE;
}

INT_PTR CALLBACK LyricUploadDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
    App* app = reinterpret_cast<App*>(GetWindowLongPtrW(dialog, GWLP_USERDATA));
    switch (message) {
        case WM_INITDIALOG: {
            app = reinterpret_cast<App*>(lParam);
            SetWindowLongPtrW(dialog, GWLP_USERDATA, reinterpret_cast<LPARAM>(app));
            std::wstring current = app->lyrics.RawTextForOnline();
            if (!current.empty()) {
                SetDlgItemTextW(dialog, IDC_LU_EDIT, current.c_str());
            }
            SetDlgItemTextW(dialog, IDC_LU_STATUS,
                            app->onlineTrackId.empty() ? L"未选择在线歌曲"
                                                       : L"可编辑后提交，提交后其他人可见");
            return TRUE;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDOK) {
                if (app->onlineTrackId.empty()) {
                    SetDlgItemTextW(dialog, IDC_LU_STATUS, L"请先播放一首在线歌曲");
                    return TRUE;
                }
                int len = GetWindowTextLengthW(GetDlgItem(dialog, IDC_LU_EDIT));
                if (len <= 0) {
                    SetDlgItemTextW(dialog, IDC_LU_STATUS, L"歌词内容为空");
                    return TRUE;
                }
                std::wstring text(static_cast<size_t>(len) + 1, L'\0');
                GetDlgItemTextW(dialog, IDC_LU_EDIT, text.data(), len + 1);
                text.resize(static_cast<size_t>(len));
                std::wstring error;
                if (app->online.UploadLyrics(app->onlineTrackId, text, error)) {
                    SetDlgItemTextW(dialog, IDC_LU_STATUS, L"上传成功，等待其他人点赞");
                } else {
                    SetDlgItemTextW(dialog, IDC_LU_STATUS, (L"上传失败：" + error).c_str());
                }
                return TRUE;
            }
            if (id == IDCANCEL) {
                EndDialog(dialog, IDCANCEL);
                return TRUE;
            }
            break;
        }
        default: break;
    }
    return FALSE;
}

void App::OpenLyricVersions(HWND owner) {
    if (onlineTrackId.empty()) {
        statusText = L"请先播放一首在线歌曲";
        UpdateStatus();
        return;
    }
    DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_LYRIC_VERSIONS), owner,
                    LyricVersionsDialogProc, reinterpret_cast<LPARAM>(this));
}

void App::OpenLyricUpload(HWND owner) {
    DialogBoxParamW(instance, MAKEINTRESOURCEW(IDD_LYRIC_UPLOAD), owner, LyricUploadDialogProc,
                    reinterpret_cast<LPARAM>(this));
}

}  // namespace mk
