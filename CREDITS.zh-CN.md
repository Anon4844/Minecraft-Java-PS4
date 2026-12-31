# 致谢

感谢以下各项目的作者。

“用途”一栏说明其成果是如何被使用的：

- **内置**：包含在 PKG 中。
- **改编**：在我们的代码中沿用或修改。
- **工具**：用于编译或测试，不分发。
- **参考**：研究过或作为灵感来源，未沿用代码。
- **在线服务**：仅在玩家要求时访问。
- **下载**：由主机在使用时获取，本项目不分发。

“未发布许可证”表示我们在 2026 年 12 月 24 日未在该项目仓库中找到许可证文件。“未核实”表示我们无法进行核查。关于 Linux 模组所需库的条目，以及新增的模组和整合包，于 2026 年 12 月 31 日添加并核查。

所分发组件的许可证全文见 [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt)。

## Java

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [OpenJDK 和 HotSpot](https://openjdk.org/) | Oracle 和 OpenJDK 贡献者 | 仅 GPL-2.0，部分内容带 Classpath 例外 | 内置、改编 | 虚拟机和原生库 |
| [OpenJDK 的 BSD 移植版](https://github.com/battleblow)（jdk8u、jdk17u、jdk21u、jdk25u） | battleblow 和 BSD 移植版贡献者 | GPL-2.0，部分内容带 Classpath 例外 | 内置、改编 | 我们 PS4 适配的基础 |
| [Eclipse Temurin](https://adoptium.net/) 8、17、21、25 | Eclipse Adoptium | GPL-2.0 带 Classpath 例外 | 内置、工具 | Java 类、`zipfs.jar`、`nashorn.jar`、编译 |
| [JamVM](https://github.com/jserv/jamvm) | Robert Lougher | GPL-2.0 或更高版本 | 改编 | 最初的引擎，以及编译时的备用引擎 |
| [jamvm-ps4](https://github.com/sleirsgoevy/jamvm-ps4) | sleirsgoevy | 未发布许可证 | 参考 | 此前 JamVM 在 PS4 上的移植 |

## 安装包中包含的库

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 | Mbed TLS 贡献者 | Apache-2.0 或 GPL-2.0 或更高版本（按 GPL 采用） | 内置 | HTTPS 和哈希校验 |
| [TweetNaCl](https://tweetnacl.cr.yp.to/) | Daniel J. Bernstein 及合著者 | 公有领域 | 内置 | 更新签名 |
| [libwebp](https://github.com/webmproject/libwebp) | Google | BSD-3-Clause | 内置 | 启动器图片 |
| [stb](https://github.com/nothings/stb) | Sean Barrett 及贡献者 | 公有领域或 MIT | 内置 | 图片和 LWJGL 的函数 |
| [zlib](https://zlib.net/)（OpenJDK 中的副本） | Jean-loup Gailly、Mark Adler | zlib | 内置 | 解压缩 |
| fdlibm（OpenJDK 中的副本） | Sun Microsystems | Sun 的自由许可证 | 内置 | 数学运算 |
| 椭圆曲线 `sunec`（OpenJDK 8 中的副本，源自 NSS） | Sun、Mozilla 及贡献者 | LGPL-2.1 或更高版本 | 内置 | Java 8 侧的 HTTPS |
| [dyncall](https://dyncall.org/)（LWJGL 中的副本） | Daniel Adler、Tassilo Philipp | ISC | 内置 | LWJGL 3 的原生调用 |
| [musl](https://musl.libc.org/)（经由 OpenOrbis） | Rich Felker 及贡献者 | MIT | 内置 | C 库 |
| [libc++ 和 libc++abi](https://libcxx.llvm.org/)（经由 OpenOrbis） | LLVM 项目 | Apache-2.0 带 LLVM 例外 | 内置 | C++ 库 |
| [Mozilla 根证书](https://wiki.mozilla.org/CA) | Mozilla | MPL-2.0 | 内置 | HTTPS 验证 |

## Linux 模组所需的库

部分为 Linux 制作的模组需要这些库。`atelier-ps4.pkg` 中已包含它们。`atelier-ps4-leger.pkg` 仅在模组需要时从本仓库的“Releases”下载。文件未经修改。

| 项目 | 作者 | 许可证 | 使用方式 | 作用 |
|---|---|---|---|---|
| [libstdc++ 和 libgcc](https://gcc.gnu.org/)（GCC） | Free Software Foundation 及 GCC 贡献者 | GPL-3.0 附 GCC Runtime Library Exception | 内置 | C++ 和 GCC 运行库 |
| [Eclipse Temurin](https://adoptium.net/) 17、21、25：`libawt`、`libawt_headless`、`libfontmanager`、`libfreetype`、`libinstrument`、`libjli` | Eclipse Adoptium 及 OpenJDK 贡献者 | GPL-2.0 附 Classpath 例外 | 内置 | 部分模组的文字绘制和 Java agent |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz)（在 `libfontmanager` 中） | HarfBuzz 作者 | “Old MIT” | 内置 | 文字排版 |
| [FreeType](https://freetype.org/)（`libfreetype`） | David Turner、Robert Wilhelm、Werner Lemberg 及贡献者 | FreeType 许可证或 GPL-2.0 | 内置 | 字体渲染 |

## 测试变体使用的工具（发布的安装包中没有）

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [wolfSSL](https://github.com/wolfSSL/wolfssl) | wolfSSL Inc. | GPL-3.0 或更高版本 | 测试 | HTTPS 和加密 |
| [wolfSSH](https://github.com/wolfSSL/wolfssh) | wolfSSL Inc. | GPL-3.0 或更高版本 | 测试 | 开发用 SSH 访问 |

## 游戏、LWJGL 和图形

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [LWJGL 2](https://github.com/LWJGL/lwjgl) | LWJGL 项目 | BSD-3-Clause | 内置、改编 | `lwjgl-ps4.jar`：2.9.4 加上我们的 PS4 类 |
| [LWJGL 3](https://github.com/LWJGL/lwjgl3) | LWJGL 项目 | BSD-3-Clause | 内置、改编 | 原生绑定和修正过的 3.2.2 jar |
| [Mesa](https://www.mesa3d.org/) | Mesa 项目 | 主要为 MIT | 内置 | radeonsi OpenGL 驱动；其寄存器定义也用作参考 |
| [mesa-ps4](https://github.com/orbis-ports/mesa-ps4) | orbis-ports 及贡献者 | 主要为 MIT（Mesa） | 内置 | Mesa 的 PS4 移植 |
| [mesa-orbis](https://github.com/CyreneLauncher/mesa-orbis) | CyreneLauncher | 主要为 MIT（Mesa） | 内置 | 构建时使用的移植版副本 |
| [orbis-compat](https://github.com/orbis-ports/orbis-compat) | Mikołaj Mikołajczyk | MIT，一个头文件为 BSD-3-Clause | 内置 | Mesa 的系统兼容层 |
| [orbis-porting-kit](https://github.com/orbis-ports/orbis-porting-kit) | Mikołaj Mikołajczyk | MIT，一个链接脚本为 GPL-3.0 | 工具 | Mesa 的编译配置 |
| [AMD 的 GPU 文档](https://gpuopen.com/) | AMD | 未核实 | 参考 | 芯片（GCN）的寄存器和指令 |

## 字体

| 字体 | 作者 | 许可证 | 用途 |
|---|---|---|---|
| [Source Sans Pro](https://github.com/adobe-fonts/source-sans) Semibold | Adobe（Paul D. Hunt） | SIL OFL 1.1 | 内置（启动器文字） |
| [Noto Sans Arabic 和 Noto Sans CJK](https://github.com/notofonts) | Google 和 Adobe | SIL OFL 1.1 | 内置（启动器的阿拉伯文、中文、日文和韩文） |
| [DejaVu Sans Mono](https://dejavu-fonts.github.io/) | DejaVu 团队，基于 Bitstream Vera | Bitstream Vera 和 DejaVu 许可证 | 内置（开发界面） |
| [DejaVu Sans](https://dejavu-fonts.github.io/) | DejaVu 团队，基于 Bitstream Vera | Bitstream Vera 和 DejaVu 许可证 | 内置（部分模组的文字绘制） |

## PS4：工具与自制软件

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis | GPL-3.0 | 内置（空模块 `libc.prx` 和 `libSceFios2.prx`）、工具 | SDK 和链接 |
| [right.sprx](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/src/modules/right) | IDC，收录于 OpenOrbis | GPL-3.0（OpenOrbis 仓库） | 内置 | 应用信息画面 |
| [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg)（`PkgTool`，经由 OpenOrbis） | maxton | LGPL-3.0 | 工具 | 制作 PKG |
| [GoldHEN](https://github.com/GoldHEN/GoldHEN) | SiSTRo | 未发布许可证 | 主机上必需 | 自制软件和 PKG 安装 |
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) | GoldHEN | MIT | 参考 | 研究插件 |
| [GoldHEN Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) | GoldHEN | GPL-3.0 | 参考 | 研究插件 |
| [henloader_lp](https://github.com/GoldHEN/henloader_lp) | Andy Nguyen、Gezine、15432 | MIT | 参考 | 研究 |
| [ps4debug](https://github.com/GoldHEN/ps4debug) | GoldHEN | 未发布许可证 | 参考 | 研究 |
| [VCFG](https://github.com/Melnikoff07/vcfg) | Melnikoff07 及贡献者 | MIT | 改编（原理） | 为 GnmScale 管理插件文件，参见其启动器 |
| GnmScale | 其开发者（姓名未确认） | 未核实 | 未包含 | 独立插件，由用户自行安装 |
| [PS4 Developer wiki](https://www.psdevwiki.com/ps4/) | wiki 贡献者 | 未核实 | 参考 | 硬件和系统文档 |

## 模拟器与编译工具

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | shadPS4 团队 | GPL-2.0 | 工具、参考 | 测试，以及 GPU 和视频方面的参考 |
| [LLVM, Clang, LLD](https://llvm.org/) | LLVM 项目 | Apache-2.0 带 LLVM 例外 | 工具 | 编译和汇编着色器 |
| [Meson](https://mesonbuild.com/) 和 [Ninja](https://ninja-build.org/) | 各自的贡献者 | Apache-2.0 | 工具 | 构建 Mesa |
| [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) | ZXing-C++ 贡献者 | Apache-2.0 | 工具 | 测试时读取二维码 |
| [OpenSSL](https://www.openssl.org/) 1.0 | OpenSSL 项目 | OpenSSL 和 SSLeay 许可证 | 工具 | `PkgTool` 所需 |

## 启动器、模组和服务

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) | Prism Launcher 贡献者 | GPL-3.0 | 参考 | 实例格式 |
| [Prism 元数据](https://meta.prismlauncher.org/) | Prism Launcher | 未发布许可证 | 下载 | 版本和加载器目录 |
| [HMCL](https://github.com/HMCL-dev/HMCL) | HMCL-dev | GPL-3.0 | 参考 | 研究另一款启动器 |
| [Modrinth](https://modrinth.com/) 及其 [API](https://docs.modrinth.com/api/) | Modrinth | 依各模组和组件而定 | 下载 | 搜索和安装模组与整合包 |
| [CurseForge](https://www.curseforge.com/) | Overwolf | 专有服务 | 参考 | 仅作灵感来源，不支持 |
| [Forge](https://github.com/MinecraftForge/MinecraftForge) | Minecraft Forge 团队 | LGPL-2.1 | 下载 | 模组加载器 |
| [NeoForge](https://github.com/neoforged/NeoForge) | NeoForged | LGPL-2.1 | 下载 | 模组加载器 |
| [Fabric](https://github.com/FabricMC/fabric-loader) | FabricMC | Apache-2.0 | 下载 | 模组加载器 |
| [Quilt](https://github.com/QuiltMC/quilt-loader) | QuiltMC | Apache-2.0 | 下载 | 模组加载器 |
| [Legacy Fabric](https://legacyfabric.net/) | Legacy Fabric 团队 | 依仓库而定 | 下载 | 1.14 之前版本的 Fabric |
| [Controlify](https://github.com/isXander/Controlify) | isXander | LGPL-3.0 | 参考 | 手柄方面的思路 |
| [mclo.gs](https://mclo.gs/) | Aternos | MIT（服务代码） | 在线服务 | 应玩家要求分享崩溃报告 |
| [ForgeWrapper](https://github.com/ZekerZhayard/ForgeWrapper) | ZekerZhayard | MIT | 下载 | 启动较新版本的 Forge |
| [SpongePowered Mixin](https://github.com/SpongePowered/Mixin) | SpongePowered | MIT | 工具 | 编译我们的 Fabric 精简优化 |

## 其他 PS4 版 Minecraft Java 启动器

另有三个团队把 Minecraft Java 移植到了 PS4。我们没有包含他们的任何文件，也没有沿用他们启动器的任何代码；他们的工作给了我们一些思路。在此向他们致谢。

| 项目 | 作者 | 许可证 | 用途 | 作用 |
|---|---|---|---|---|
| [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher) | Wondermine（CyreneLauncher） | 未发布许可证 | 参考 | PS4 上的新版 Java 和 Mesa；思路：在文本框上弹出键盘、断点续传下载、分享日志 |
| [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) | joaopradott-spec | 未发布许可证 | 参考 | TLauncher 在 PS4 上的移植；思路：在文本框上弹出键盘 |
| Roberix Launcher | Minu Studios | 源代码未公开 | 参考 | 基于 CyreneLauncher 的 PS4 启动器，仅作研究 |

## 测试中使用的模组

这些模组均未包含在内。

| 模组 | 作者 | 许可证 | 作用 |
|---|---|---|---|
| [Entity Culling](https://github.com/tr7zw/EntityCulling) | tr7zw | tr7zw Protective License | 性能测量 |
| [FoamFix](https://github.com/asiekierka/FoamFix) | asie（asiekierka） | 未发布许可证 | 性能测量 |
| [Just Enough Items](https://github.com/mezz/JustEnoughItems) | mezz | MIT | 模组测试 |
| [Biomes O' Plenty](https://github.com/Glitchfiend/BiomesOPlenty) | Glitchfiend（Adubbz、Amnet、Cheeserolls、Forstride、ted80） | CC BY-NC-ND 4.0 | 模组测试 |
| [Distant Horizons](https://gitlab.com/distant-horizons-team/distant-horizons) | jeseibel 及贡献者 | LGPL-3.0 | 测试模组的 Linux 库 |
| [Axiom](https://modrinth.com/mod/axiom) | Moulberry | 保留所有权利 | 测试模组的 Linux 库 |
| [Flashback](https://github.com/Moulberry/Flashback) | Moulberry | 保留所有权利 | 测试模组的 Linux 库 |
| [Physics Mod](https://modrinth.com/mod/physicsmod) | haubna | 保留所有权利 | 测试模组的 Linux 库和整合包 |
| [Caxton](https://gitlab.com/Kyarei/caxton) | flirora | MIT | 测试模组的 Linux 库 |

## 在主机上玩过的整合包

这些整合包均未包含在内。所列许可证为 Modrinth 上整合包标注的许可证；每个模组保留各自的许可证。

| 整合包 | 作者 | 许可证 | 作用 |
|---|---|---|---|
| [Fabulously Optimized](https://modrinth.com/modpack/fabulously-optimized) | Fabulously Optimized 团队（robotkoer 及贡献者） | BSD-3-Clause | 兼容性测试 |
| [Remarkably Optimized](https://modrinth.com/modpack/remarkably) | ThatDeeJay | MIT | 兼容性测试 |
| [THE DWELLERS](https://modrinth.com/modpack/dwellers-modpack) | Sfenel | CC BY-NC 4.0 | 兼容性测试 |
| [Vanilla Perfected](https://modrinth.com/modpack/vanilla-perfected) | demonjoeTV | MIT | 兼容性测试 |
| [Distant Horizons & Iris Shaders](https://modrinth.com/modpack/distant-horizons-iris-shaders) | Piotr_Barcz, SquireDot | 保留所有权利 | 兼容性测试 |

## 测试玩家

这些项目均未包含在内。

| 项目 | 作者 | 许可证 | 作用 |
|---|---|---|---|
| [Baritone](https://github.com/cabaletta/baritone) | cabaletta、leijurv 及贡献者 | LGPL-3.0 | 长时间测试中的自动移动 |
| [JARVIS-VLA](https://huggingface.co/CraftJarvis/JarvisVLA-Qwen2-VL-7B) | Muyao Li、Zihao Wang、Kaichen He、Xiaojian Ma、Yitao Liang（CraftJarvis） | MIT | 会玩 Minecraft 的模型，用于测试 |
| [Lumine 2](https://huggingface.co/LumineResearch/Lumine2) | Lumine Research | Apache-2.0 | 会玩 Minecraft 的模型，用于测试 |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | ggml-org | MIT | 在 PC 上运行这些模型 |
| [MCP (Mod Coder Pack)](https://github.com/ModCoderPack/MCPMappingsArchive) | Searge 和 MCP 团队 | 项目自有条款 | 编译 Baritone 所需的代码名称 |

## 为 PS4 GPU 研究过的项目

未沿用其中任何代码。

| 项目 | 作者 | 许可证 |
|---|---|---|
| [GPCS4](https://github.com/Inori/GPCS4) | Inori | GPL-3.0 |
| [ps4_gl_test](https://github.com/flatz/ps4_gl_test) | flatz | 未发布许可证 |
| [freegnm](https://github.com/lateleite/freegnm) | lateleite | MIT |
| [opengnm-stack](https://github.com/PS4-OpenGNM/opengnm-stack) | PS4-OpenGNM | MIT |
| [liborbis](https://github.com/orbisdev/liborbis) | orbisdev | 未发布许可证 |
| [SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) | OpenOrbis | SDL 声明（`COPYING.txt`） |
| [RetroArch](https://github.com/libretro/RetroArch) | libretro | GPL-3.0 |
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante | GPL-3.0 和 LGPL-3.0 |
| [Sodium](https://github.com/CaffeineMC/sodium) | CaffeineMC（jellysquid3） | Polyform Shield 1.0.0 |

## 界面设计参考

以下项目和文档启发了启动器的界面呈现。我们没有沿用它们的任何图片或资源。

| 参考 | 作者 |
|---|---|
| [Playnite](https://playnite.link/) | Josef Nemec（MIT 许可证） |
| [ES-DE](https://es-de.org/) | ES-DE 团队 |
| [Modrinth App](https://modrinth.com/app) | Modrinth |
| [Prism Launcher](https://prismlauncher.org/) | Prism Launcher 贡献者 |
| [Minecraft 官方启动器](https://www.minecraft.net/) | Mojang |
| [SKLauncher](https://skmedix.pl/) | skmedix |
| [TLauncher](https://tlauncher.org/) | TLauncher |
| [GDLauncher](https://github.com/gorilla-devs/GDLauncher) | gorilla-devs |
| [Xbox 无障碍指南](https://learn.microsoft.com/en-us/gaming/accessibility/) | Microsoft |
| [WCAG，文字对比度](https://www.w3.org/TR/WCAG21/) | W3C |

## Minecraft 和 PlayStation

| 权利人 | 归其所有的内容 | 在本项目中 |
|---|---|---|
| Mojang 和 Microsoft | Minecraft、其文件和商标 | 未包含。由主机从 Mojang 服务器下载。 |
| Sony | PlayStation、PS4、DualShock 和系统软件 | 提及这些商标仅用于指称主机 |

本项目与上述任何权利人和作者均无关联。
