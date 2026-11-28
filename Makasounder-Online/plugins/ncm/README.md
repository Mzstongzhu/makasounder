# NCM 播放插件

把网易云音乐 `.ncm` 文件去壳还原成普通 MP3/FLAC 并加入播放列表。

## 原理

NCM 只是「标准音频 + 元数据外壳」。本插件把它解密还原成普通音频文件，
再通过宿主 API 的 `AddAndPlay` 交给主程序，**主程序不需要任何改动**。

## 安装

把 `ncm_plugin.dll` 放到主程序旁边的 `plugins\` 目录：

```
MAKASOUNDER-OL.exe
plugins\
    ncm_plugin.dll
```

重启程序 → 菜单「工具 → 插件管理」→ 侧栏会出现 **「打开 NCM」** 按钮。

## 使用

点击「打开 NCM」→ 选择 `.ncm` 文件 → 自动解密并立即播放。

解密文件保存在 `%TEMP%\MAKASOUNDER\ncm-plugin\`，关闭插件时自动清理。

## 支持格式

- 外壳版本：NCM v1（标准网易云客户端下载）
- 解密后格式：MP3 / FLAC / OGG / M4A（按魔数自动识别）

## 重新编译

```bat
g++ -shared -std=c++17 -DUNICODE -D_UNICODE -O2 ^
    -I"..\..\src" ncm_plugin.cpp ncm_plugin.def ^
    -o ncm_plugin.dll -static-libgcc -static-libstdc++ -lcomdlg32
```

## 说明

- 插件只做格式转换，不联网、不上传任何内容
- 解密出的音频是 DRM 移除后的标准文件，请自行确保使用合法
- 插件与主程序同进程运行，拥有完整权限，请只信任来源明确的 DLL
