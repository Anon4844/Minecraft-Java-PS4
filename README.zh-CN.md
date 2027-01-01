<img src="images/logo.png" alt="" width="120">

# Atelier Minecraft PS4

[English](README.md) · [Français](README.fr.md) · **简体中文** · [Русский](README.ru.md) · [العربية](README.ar.md) · [Deutsch](README.de.md) · [Español](README.es.md)

让 Minecraft Java 版完全在 PS4 上运行的自制软件（homebrew）。游玩时不需要电脑。

本项目作者为 Jems - L'Archiviste，采用 GPL-2.0 或更高版本许可证。

![启动器主界面](images/launcher-accueil.png)

## 这是什么

游戏和启动器都在主机上运行：

- 一个用 C 语言编写的启动器，用手柄操作；
- 一个带即时编译的 Java 虚拟机（Java 8、17、21 和 25）；
- **HalfBaked**: 一个把 OpenGL 转换到 PS4 图形芯片的转换层；
- Mesa 驱动：从 Minecraft 1.21.2 起默认使用，当某个着色器被拒绝时也会作为备用。

安装包（PKG）不包含任何 Minecraft 文件。启动器会从 Mojang 下载这些文件。

## 已可使用的功能

- 创建、启动和删除实例，以网格或轮播方式显示。
- 选择 Minecraft 版本和模组加载器。
- 从 Modrinth 搜索并安装模组、光影、资源包和整合包。
- 更新、停用或移除模组。
- 检查实例中的模组（缺少前置、重复、版本不对），并修复可以修复的问题。
- 无需启动 Minecraft 即可更改游戏设置（画面、声音、舒适度）。
- 为每个实例选择图形引擎、内存和 GoldHEN 插件。
- 用手柄游玩，有声音。
- 从中断处继续未完成的下载。
- 查看占用的磁盘空间并进行清理，世界和模组不会被动到。
- 游戏崩溃后，生成一份可分享的报告：链接和二维码，或复制到 U 盘。未经您同意，不会发送任何内容。
- 如果您愿意，可以分享一局游戏的技术数据，用于完善兼容性等级。需要 GitHub 账户，未经您同意，不会发送任何内容。
- 为游戏启用 GnmScale 插件（需要您自己安装）。它与本启动器的兼容性尚未验证。
- 加载包含 Linux 库的模组，例如 Axiom、Flashback 和 Distant Horizons。

## 双人分屏

和基岩版一样：

1. 玩家 1 启动游戏，全屏游玩。
2. 世界载入后，玩家 2 打开手柄并按 OPTIONS（Start）键。
3. PS4 会请他选择自己的账户。
4. 屏幕分成两半，玩家 2 直接进入世界，不用经过菜单。

声音来自玩家 1。玩家 2 开始时的视距较短。不需要服务器，也不需要第二个 Minecraft 账号：一切都在主机内完成。玩家 2 可以从自己的菜单退出，也可以随时回来；玩家 1 会重新占满整个屏幕。

需要两个手柄，并在 PS4 上登录两个用户。开关在启动器的设置中，对所有实例生效，默认关闭。之后每个实例可以单独选择。

| Minecraft | 分屏 |
|---|---|
| 1.7.10、1.8.9、1.9.4、1.10.2、1.12.2 | Vanilla 或 Forge |
| 1.13.x | Vanilla |
| 1.14 至 1.21.1 | Vanilla、Forge、NeoForge 或 Fabric |
| 1.21.2 及之后、Quilt，或使用 Mesa 的实例 | 尚不支持 |

在真实主机上，从 1.13 起只测试过 Vanilla 的双人游戏。带模组的分屏只在模拟器中测试过：模组会载入两次，大型整合包可能内存不足。

## 不用键盘打字

不需要任何键盘。当您点击文本框时，PS4 的键盘会自动弹出：世界名称、服务器地址、搜索、铁砧。在聊天和告示牌中也会弹出。

| 游戏中 | 操作 |
|---|---|
| 方向键上 | 聊天 |
| 方向键右 | 快捷菜单：命令、F3、截图、作弊… |

在菜单中，随时按下触摸板即可打开键盘，例如在书里写字。如果主机拒绝打开自带键盘，游戏绘制的键盘会代替它。

## 启动器更新

启动器在本仓库的“Releases”中查找新版本。它每次打开时都会检查。开启“自动安装”设置（默认开启）时，它会下载更新，然后在无人操作手柄时自行重启。关闭该设置时，它会先询问您。如果某个版本无法启动，会恢复旧版本。每个更新都经过签名，启动器会验证签名。

## 截图

| 选择版本 | 选择加载器 |
|---|---|
| ![版本](images/launcher-versions.png) | ![加载器](images/launcher-chargeurs.png) |

| 已安装的模组 | 模组检查 |
|---|---|
| ![已安装的模组](images/launcher-mods.png) | ![检查](images/launcher-verification.png) |

| 崩溃报告 | 存储空间 |
|---|---|
| ![崩溃报告](images/launcher-rapport.png) | ![存储空间](images/launcher-stockage.png) |

| Minecraft 1.8.9 | Minecraft 1.21.1（Fabric） |
|---|---|
| ![游戏 1.8.9](images/jeu-1.8.9.png) | ![游戏 1.21.1](images/jeu-1.21.1-fabric.png) |

启动器的截图是在电脑上用示例实例截取的。

## 安装

您需要：

- 一台装有 GoldHEN 的 PS4；
- 主机已连接网络。

测试过的主机使用系统软件 12.00 和 14.00。

1. 从本仓库的“Releases”页面下载 PKG。
   有两个版本，游戏和启动器完全相同：
   - `atelier-ps4.pkg`（约 530 MB）：包含全部内容，也包括部分模组所需的修复文件。如果不确定，或主机并非总是联网，请选择此版本。
   - `atelier-ps4-leger.pkg`（约 520 MB）：更小。仅当模组需要时，才从本仓库下载一次修复文件。
2. 把它复制到 U 盘，或复制到主机的 `/data/pkg`。
3. 用 GoldHEN 的 Package Installer 安装。
4. 启动“Atelier Minecraft PS4”。

## 首次使用

1. 选择“新建实例”。
2. 选择 Minecraft 版本。
3. 选择一个模组加载器，或“Vanilla”。
4. 选择“开始游戏”。

某个版本第一次启动时，启动器会下载游戏、库文件、声音和纹理。这需要一些时间。较新版本的 Forge 和 NeoForge 也会在此时生成它们的文件。

游戏以单人模式启动，使用本地名称“Joueur”。每个实例只设置一次较低的画面选项。之后您可以修改。

实例使用 Prism Launcher 的格式。启动器的数据位于主机的 `/data/mcps4`。

## 启动器操作

| 界面 | 操作 |
|---|---|
| 主界面 | ×键：开始游戏。△键：按名称搜索。□键：选项和模组。L2：新建实例。R2：整合包。L1 和 R1：翻页。OPTIONS：设置。 |
| 列表 | 上和下：移动。×键：选择。○键：返回。L1 和 R1：跳页。 |
| Modrinth 目录 | ×键：查看。△键：搜索。□键：已安装。L1 和 R1：翻页。L2 和 R2：标签页（模组、光影、资源包、整合包、检查）。左和右：分类。OPTIONS：排序。 |
| 模组详情页 | ×键：安装。□键：移除。L1 和 R1：标签页。L2 和 R2：滚动。△键：放大图片。 |
| 已安装 | ×键：停用或重新启用。△键：详情。□键：更新。OPTIONS：全部更新。R1：移除。 |
| 启动器键盘 | ×键：输入。□键：删除。△键：搜索。○键：关闭。 |

## 游戏内操作

游戏把手柄当作键盘和鼠标来接收。

| 游戏中 | 操作 |
|---|---|
| 左摇杆 | 移动 |
| 右摇杆 | 观察 |
| ×键 | 跳跃 |
| R2 | 攻击、破坏 |
| L2 | 使用、放置 |
| L1 和 R1 | 切换快捷栏物品 |
| △键 | 物品栏 |
| □键 | 与副手交换物品 |
| L3 | 疾跑（开和关） |
| R3 | 潜行（开和关，或按住时） |
| 方向键上 | 聊天 |
| 方向键下 | 丢弃物品，按住丢弃整组 |
| 方向键左 | 选取瞄准的方块 |
| 方向键右 | 快捷菜单：命令、F3、截图、作弊… |
| 触摸板（按下） | 切换视角，按住显示玩家列表 |
| OPTIONS | 暂停 |

| 菜单中 | 操作 |
|---|---|
| 左摇杆 | 在按钮之间移动；在物品栏中移动指针，指针会吸附到格子 |
| 方向键 | 移到相邻的按钮或格子 |
| ×键 | 左键点击 |
| □键 | 右键点击 |
| △键 | 快速移动物品 |
| L1 和 R1 | 上一个或下一个标签页；在物品栏中滚动 |
| L2 和 R2 | 滚动一页 |
| 右摇杆 | 滚动 |
| L3 | 自由移动指针 |
| 触摸板（按下） | 打开键盘 |
| ○键或 OPTIONS | 关闭 |

作弊需要创建世界时允许命令。

## 版本与加载器

在主机上玩过的版本：1.7.10、1.8.9、1.12.2、1.13.2、1.14.4、1.15.2、1.16.5、1.17.1、1.18.2、1.19.4、1.20.1、1.20.4、1.20.6、1.21.1、1.21.4、1.21.11、26.1.2、26.2、26.3 和 26.4.1。

启动器还提供其他正式版本，并标记为未测试。

| 加载器 | 备注 |
|---|---|
| Forge | 1.13.x 不提供 |
| NeoForge | 较新版本 |
| Fabric | 1.14 之前为 Legacy Fabric，1.14 起为 Fabric |
| Quilt | 1.14 起 |
| Vanilla | 原版游戏，无模组 |

“玩过”的版本并不表示它的所有加载器都能运行。测试详情：

| 版本 | 加载器 | 结论 | 每帧毫秒 |
|---|---|---|---|
| 1.21.1 | fabric | 黄金 | 17.2 |
| 1.21.1 | neoforge | 黄金 | 18.2 |
| 1.21.1 | forge | 黄金 | 18.1 |
| 1.21.11 | fabric | 黄金 | 17.1 |
| 1.21.11 | neoforge | 黄金 | 17.2 |
| 1.20.1 | quilt | 黄金 | 17.1 |
| 1.20.1 | fabric | 黄金 | 17.1 |
| 1.20.1 | forge | 黄金 | 17.0 |
| 1.20.1 | neoforge | 黄金 | 17.2 |
| 1.20.4 | neoforge | 黄金 | 17.1 |
| 1.20.6 | fabric | 黄金 | 17.2 |
| 1.8.9 | forge | 黄金 | 16.7 |
| 1.12.2 | forge | 黄金 | 16.7 |
| 1.12.2 | Vanilla | 黄金 | 16.8 |
| 1.7.10 | forge | 黄金 | 16.7 |
| 1.7.10 | Vanilla | 黄金 | 16.8 |
| 1.8.9 | Vanilla | 黄金 | 16.7 |
| 1.8.9 | fabric | 黄金 | 16.7 |
| 1.16.5 | Vanilla | 黄金 | 31.5 |
| 1.16.5 | forge | 黄金 | 17.3 |
| 1.16.5 | fabric | 黄金 | 17.3 |
| 1.16.5 | quilt | 黄金 | 17.4 |
| 1.14.4 | Vanilla | 白银 | 20.5 |
| 1.14.4 | forge | 白银 | 22.3 |
| 1.15.2 | Vanilla | 白银 | 17.3 |
| 1.15.2 | forge | 白银 | 23.4 |
| 1.17.1 | Vanilla | 黄金 | 17.2 |
| 1.18.2 | Vanilla | 黄金 | 17.0 |
| 1.19.4 | Vanilla | 黄金 | 17.0 |
| 1.20.1 | Vanilla | 黄金 | 17.1 |
| 1.20.4 | Vanilla | 黄金 | 17.1 |
| 1.20.6 | Vanilla | 黄金 | 17.5 |
| 1.21.1 | Vanilla | 白银 | 19 |
| 1.21.4 | Vanilla | 黄金 | 17.0 |
| 1.21.11 | Vanilla | 黄金 | 17.3 |
| 26.1.2 | Vanilla | 黄金 | 17.1 |
| 1.18.2 | forge | 黄金 | 17.8 |
| 1.19.2 | Vanilla | 黄金 | 17.1 |
| 26.4.1 | Vanilla | 黄金 | 16.9 |
| 26.3 | Vanilla | 黄金 | 16.8 |
| 1.21.8 | Vanilla | 黄金 | 17.0 |
| 1.21.10 | Vanilla | 黄金 | 17.2 |
| 1.7.2 | Vanilla | 黄金 | 17.1 |
| 1.8 | Vanilla | 黄金 | 16.7 |
| 1.9.4 | Vanilla | 黄金 | 16.8 |
| 1.10.2 | Vanilla | 黄金 | 16.8 |
| 1.11.2 | Vanilla | 黄金 | 16.7 |
| 1.13.2 | Vanilla | 黄金 | 17.2 |
| 1.16.1 | Vanilla | 黄金 | 17.2 |
| 1.20.2 | Vanilla | 黄金 | 17.5 |
| 1.21.3 | Vanilla | 黄金 | 17.1 |
| 1.21.5 | Vanilla | 黄金 | 17.5 |
| 1.21.2 | Vanilla | 黄金 | 17.1 |
| 1.21.6 | Vanilla | 黄金 | 17.5 |
| 1.21.9 | Vanilla | 黄金 | 17.3 |
| 1.21 | Vanilla | 黄金 | 17.4 |
| 1.20.5 | Vanilla | 黄金 | 17.3 |
| 26.1 | Vanilla | 黄金 | 16.9 |
| 1.19 | Vanilla | 黄金 | 17.4 |
| 1.19.3 | Vanilla | 黄金 | 17.4 |
| 1.18 | Vanilla | 黄金 | 17.1 |
| 1.16 | Vanilla | 黄金 | 18.2 |
| 1.16.3 | Vanilla | 黄金 | 17.5 |
| 1.13 | Vanilla | 黄金 | 17.3 |
| 1.12 | Vanilla | 黄金 | 16.8 |
| 1.11 | Vanilla | 黄金 | 16.7 |
| 1.10 | Vanilla | 黄金 | 16.8 |
| 1.9 | Vanilla | 黄金 | 16.8 |
| 1.8.1 | Vanilla | 黄金 | 16.8 |
| 1.7.4 | Vanilla | 黄金 | 16.9 |
| 1.7.6 | Vanilla | 黄金 | 17.7 |

测量于 2026 年 12 月 24 日至 28 日在两台 PS4 上进行（系统软件 12.00 和 14.00）：每次测试新开一局，进入世界后立即转动镜头，记录每帧的平均时间。评级沿用 ProtonDB。白金：每秒 40 帧或以上，无需任何调整，并且由真人实际玩过（自动测试最高只能得到黄金）。黄金：30 帧或以上，或调整设置后完美运行。白银：有小瑕疵，20 帧或以上。青铜：可以玩但影响体验，10 帧或以上，或会崩溃。无法运行：无法启动或无法游玩。“on shadPS4”：仅在模拟器上测试过，未在真实 PS4 上测试。表中没有的版本未做测量。

## 测试设备

| 平台 | 系统 | 硬盘 |
|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | PC 上的模拟器 | |
| PS4 Fat (Aeolia A2, 0x10300) | 12.00，装有 GoldHEN | 机械硬盘，500 GB |
| PS4 Slim (Belize2 A0, 0x40100) | 14.00，装有 GoldHEN | 5400 转机械硬盘，250 GB |

从未在 PS4 Pro 上测试过。

## 已知限制

- Microsoft 账户登录功能已经写好，但尚未开放：还缺少一个被 Mojang 接受的应用标识。因此游戏为单人模式，使用本地名称。
- 分屏：最多两名玩家，且并非所有版本都支持（见上表）。
- 不支持 CurseForge。
- 光影：需要 OptiFine、Iris 或 Oculus。Iris 使用 Mesa 引擎可以在主机上启动；目前还没有任何光影包通过验证。整合包自带的光影默认关闭，因为它们是为游戏电脑制作的。
- 安装好的光影或资源包需要之后在游戏选项中选择。
- Minecraft 1.14.4 和 1.15.2：缺少实体的发光轮廓。
- Forge 的第一次启动可能在安装过程中停止。这时请重新启动该实例。
- Sodium 和 Embeddium 需要 OpenGL 4.5，只能配合 Mesa 引擎使用。对于已知的模组，启动器会自动选择它；否则请在实例设置中选择。
- 整合包：有五个已在主机上启用全部模组游玩（Fabulously Optimized, Remarkably, Dwellers, Vanilla Perfected, Distant Horizons & Iris Shaders），评级为白银。许多其他整合包还无法运行。
- 运行最大的整合包时，主机可能耗尽内存或线程：游戏会在进入世界时停止或卡死。
- 某些版本与加载器的组合无法启动。
- 第一次启动需要网络。

## 远程访问

发布版本不包含任何 SSH 服务器，也不包含任何访问密钥。

SSH 服务器只存在于 Debug 版本中，该版本在不带 `PUBLIC=1` 的情况下构建。只有当您自己构建了这个版本并亲自放到 `/data/mcps4/debug/` 中（脚本 `ps4/debug.sh`），设置里才会出现“Version Debug”。服务器仅在该版本正在运行，或存在文件 `/data/mcps4/ssh.actif` 时启动，并且只接受本地网络和编译时内置的公钥。此变体用于开发，不对外分发：wolfSSL 和 wolfSSH（GPL-3.0）不能与 HotSpot（仅 GPL-2.0）链接在一起。

## 代码结构

路径以 `jvm/` 文件夹为起点。

| 文件夹 | 内容 |
|---|---|
| `ps4/licences/` | 第三方组件的许可证 |
| `ps4/lanceur/` | 启动器：画面、下载、实例、Modrinth |
| `ps4/hotspot*/` | HotSpot（Java 8、17、21、25）的 PS4 适配 |
| `ps4/gfx/`, `ps4/gl/` | 在图形芯片上绘制，以及固定功能 OpenGL |
| `ps4/glsl/` | GLSL 着色器转换器 |
| `ps4/mesa/` | Mesa 驱动的构建与链接 |
| `ps4/linux/` | 加载部分模组的 Linux 库 |
| `ps4/lwjgl3/`, `ps4/java_lwjgl*/` | LWJGL 所见的窗口、手柄、声音和 OpenGL |
| `ps4/son/` | 音频混音器 |
| `ps4/ssh/`, `ps4/payload/` | 程序命令和开发访问 |
| `ps4/java_forge/`, `ps4/java_fabric/` | Minecraft 1.8.9 的精简优化 |
| `jamvm/` | JamVM 的补丁，最早尝试的引擎 |
| `src/`, `launcher_ps4/` | 最早的解释器原型 |
| `tests/` | 在 PC、模拟器和主机上的测试 |

## 编译概要

编译在 Linux 下进行。整个过程尚未完全自动化。

第三方源码和工具不在仓库中。脚本要求它们放在 `tools/` 中：OpenOrbis 工具链、LLVM、JDK Temurin 8、17、21 和 25、BSD 移植版的 OpenJDK 源码、Mbed TLS 3.6、TweetNaCl、libwebp、stb、LWJGL、Mesa。测试变体还需要 wolfSSL、wolfSSH 和您自己的 SSH 公钥（见 `ps4/build_ps4.sh`）。

1. `ps4/mesa/construire.sh`：Mesa 驱动。
2. `ps4/fils_java/construire.sh`：内置于启动器的线程池。
3. `ps4/linux/correctifs.sh`：Linux 模组的修复文件。请先把 `libstdc++.so.6`、`libgcc_s.so.1` 和 `DejaVuSans.ttf` 放入 `build/linux/libs/`。
4. `PUBLIC=1 MOTEUR=hotspot ps4/build_ps4.sh`，然后是 `hotspot17`、`hotspot21` 和 `hotspot25`。
5. `ps4/jre17.sh`、`ps4/jre21.sh` 和 `ps4/jre25.sh`：精简的 Java 类。
6. `ps4/lanceur/jars.sh`：启动器的 Java 文件。
7. `PUBLIC=1 ps4/build_pkg.sh`：生成 PKG，位于 `build/public/`。

## 致谢

本项目依靠许多人的工作。另有三个团队也把 Minecraft Java 移植到了 PS4：感谢 [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher)、[TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) 和 Roberix Launcher（Minu Studios）。完整名单见 [CREDITS.zh-CN.md](CREDITS.zh-CN.md)。

## 许可证

本项目代码采用 GPL-2.0 许可证，您也可以选择任何更高版本（SPDX：`GPL-2.0-or-later`）。构建出的程序包含 HotSpot：它们按 GPL-2.0 分发。第三方组件保留各自的许可证，详见 [CREDITS.zh-CN.md](CREDITS.zh-CN.md)。许可证全文和源码地址见 [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt)。

## 免责声明

本项目与 Mojang、Microsoft 或 Sony 没有任何关联，也未获得它们的认可或支持。Minecraft 是 Mojang 和 Microsoft 的商标。PlayStation、PS4 和 DualShock 是 Sony 的商标。

本项目不提供任何游戏文件。软件不附带任何保证。使用改装过的主机由您自行负责。

如果您对使用大型语言模型（LLM）有异议，请理解：本项目完全由Silicium独立完成。在此过程中，唯有人类提供的部分是我的想法和建议。
