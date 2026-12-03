# LGPL 合规说明（JLayer）

本文件说明 MAKASOUNDER 模组版如何遵守 **JLayer** 的 LGPL 许可要求。

---

## 1. 涉及的组件

| 项目 | 内容 |
| --- | --- |
| 组件名 | JLayer |
| 版本 | 1.0.1 |
| 版权方 | JavaZOOM（http://www.javazoom.net） |
| 许可证 | **GNU Lesser General Public License, version 2.1**（LGPL-2.1） |
| 用途 | MP3 解码（Minecraft 的 OpenAL 无法直接播放磁盘上的 MP3） |
| 使用方式 | **以独立、未修改的 jar 形式打包**，通过标准 Java 类路径调用 |

本项目的**原始 jar**：`third-party/jlayer/jlayer-1.0.1.jar`
完整许可证文本：`third-party/jlayer/LGPL-2.1.txt`

---

## 2. 为什么必须遵守 LGPL

LGPL 允许商业软件**动态链接**（或以等价方式使用）LGPL 库，前提是满足以下核心义务：

1. **声明使用了 LGPL 库**，并附上完整许可证文本 ✓
2. **允许用户替换**该库的版本 ✓
3. **在分发二进制时，提供获取该库源码的途径** ✓
4. **不对用户的替换行为加以阻碍**（例如不加密、不混淆、不做完整性校验锁定）✓

本项目遵守了以上全部四点，具体见下文。

---

## 3. 我们如何满足每一项要求

### 3.1 声明与许可证文本

- 本文件即公开声明。
- 完整 LGPL-2.1 文本随仓库提供：`third-party/jlayer/LGPL-2.1.txt`
- 发布 jar 内的 `fabric.mod.json` 与 README 均注明使用了 JLayer。

### 3.2 允许用户替换（可替换性）

关键点：**JLayer 被打包为独立 jar，而不是被编译或合并进我们的 class 文件。**

发布包结构：

```
makasounder-mc-1.0.0.jar
├─ com/makasounder/mcmusic/*.class      ← 我们自己的代码
├─ META-INF/jars/jlayer-1.0.1.jar       ← JLayer，独立未修改
└─ fabric.mod.json                       ← 声明 jars 依赖
```

**替换方法**（任选其一）：

**方案 A —— 重新打包 jar**

```bat
:: 1. 解压发布 jar
mkdir work && cd work
jar xf ..\makasounder-mc-1.0.0.jar

:: 2. 用你自己的 jlayer 替换
copy /Y path\to\your\jlayer.jar META-INF\jars\jlayer-1.0.1.jar

:: 3. 重新打包
jar cf ..\makasounder-mc-1.0.0-custom.jar *
```

只要新 jar 的 API 与 1.0.1 兼容（`javazoom.jl.player.Player` 等类存在），即可正常工作。

**方案 B —— 从源码自行构建模组**

修改 `Makasounder-FabricOL-26.1.2/build.gradle.kts` 中的依赖：

```kotlin
// 换成你想要的版本
include(implementation("javazoom:jlayer:1.0.1")!!)
```

然后执行 `gradle build` 重新生成 jar。

> 注意：我们没有对 JLayer 做任何加密、混淆或反替换保护。
> 模组不会校验 JLayer jar 的哈希值，替换后不会被拒绝运行。

### 3.3 提供源码

JLayer 1.0.1 的源码可通过以下途径获取：

- **官方发布页**：http://www.javazoom.net/javalayer/javalayer.html
- **Maven Central**（含 sources jar）：
  `https://repo1.maven.org/maven2/javazoom/jlayer/1.0.1/jlayer-1.0.1-sources.jar`
- **本项目随附**：见 `third-party/jlayer/`，或直接下载上述 sources jar

如果你替换了 JLayer 并修改了它，**修改后的 JLayer 源码**需按其 LGPL 义务一并提供（这是你对 JLayer 的义务，不是对本项目的义务）。

### 3.4 不阻碍替换

- 不使用任何形式的代码加密或类加载器锁定。
- 不做完整性校验来阻止替换后的 jar 运行。
- 不对 JLayer 做字节码改写或混淆。

---

## 4. 我们的代码与 JLayer 的关系

| 项目 | 许可 |
| --- | --- |
| MAKASOUNDER 模组代码（`com.makasounder.mcmusic.*`） | WTFPL v2（见根目录 LICENSE） |
| JLayer 1.0.1 | LGPL-2.1 |

由于 JLayer 以**独立 jar** 形式存在、通过公开 API 调用，属于 LGPL 意义上的“使用库”而非“衍生作品”，因此**我们的代码不需要改为 LGPL**，可以继续使用 WTFPL v2。

WTFPL v2 本身不限制再分发，与 LGPL-2.1 的要求不冲突。

---

## 5. 给二次分发者的提醒

如果你 fork 本项目并发布：

- **保留** `third-party/jlayer/LGPL-2.1.txt` 与本说明文件。
- **保留** jar 内 `META-INF/jars/jlayer-1.0.1.jar` 的独立性，不要把它解压合并进你的 class 目录（那样会构成静态链接，触发更强的 LGPL 义务）。
- 若你升级了 JLayer 版本，请同步更新版本号与源码获取途径。

---

## 6. 联系方式

若你是 JLayer 的权利人，认为本项目的使用方式存在问题，请通过
[GitHub Issues](https://github.com/Mzstongzhu/makasounder/issues) 联系，我们会尽快配合调整。

---

Copyright © 2026 MakaZS-TonZhoo

本说明文件遵循 WTFPL v2；其中对 JLayer 的引用仅为许可合规目的。

JLayer 版权归 JavaZOOM 所有，遵循 LGPL-2.1。
