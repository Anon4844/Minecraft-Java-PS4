# Credits

Thanks to the authors of the projects below.

The "Use" column shows how the work was used:

- **Bundled**: present in the PKG.
- **Adapted**: reused or modified in our code.
- **Tool**: used to build or test, not distributed.
- **Reference**: studied or a source of inspiration, no code reused.
- **Online service**: contacted only when the player asks for it.
- **Downloaded**: fetched by the console during use, not distributed by this project.

"No published license" means that we found no license file in the project's repository on 24 December 2026. "Not verified" means that we could not check it. The rows about the libraries for Linux mods, and the new mods and modpacks, were added and checked on 31 December 2026.

The license texts of the distributed components are in [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Java

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [OpenJDK and HotSpot](https://openjdk.org/) | Oracle and the OpenJDK contributors | GPL-2.0 only, with Classpath exception for some parts | Bundled, adapted | Virtual machine and native libraries |
| [OpenJDK BSD port](https://github.com/battleblow) (jdk8u, jdk17u, jdk21u, jdk25u) | battleblow and the BSD port contributors | GPL-2.0, with Classpath exception for some parts | Bundled, adapted | Basis of our PS4 adaptation |
| [Eclipse Temurin](https://adoptium.net/) 8, 17, 21, 25 | Eclipse Adoptium | GPL-2.0 with Classpath exception | Bundled, tool | Java classes, `zipfs.jar`, `nashorn.jar`, compilation |
| [JamVM](https://github.com/jserv/jamvm) | Robert Lougher | GPL-2.0 or later | Adapted | First engine, and fallback engine at build time |
| [jamvm-ps4](https://github.com/sleirsgoevy/jamvm-ps4) | sleirsgoevy | no published license | Reference | Earlier port of JamVM to PS4 |

## Libraries included in the package

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 | The Mbed TLS contributors | Apache-2.0 or GPL-2.0 or later (taken under GPL) | Bundled | HTTPS and hashes |
| [TweetNaCl](https://tweetnacl.cr.yp.to/) | Daniel J. Bernstein and co-authors | Public domain | Bundled | Update signing |
| [libwebp](https://github.com/webmproject/libwebp) | Google | BSD-3-Clause | Bundled | Launcher images |
| [stb](https://github.com/nothings/stb) | Sean Barrett and contributors | Public domain or MIT | Bundled | Images and LWJGL functions |
| [zlib](https://zlib.net/) (OpenJDK's copy) | Jean-loup Gailly, Mark Adler | zlib | Bundled | Decompression |
| fdlibm (OpenJDK's copy) | Sun Microsystems | Sun's free license | Bundled | Math computations |
| `sunec` elliptic curves (OpenJDK 8's copy, derived from NSS) | Sun, Mozilla and contributors | LGPL-2.1 or later | Bundled | HTTPS on the Java 8 side |
| [dyncall](https://dyncall.org/) (LWJGL's copy) | Daniel Adler, Tassilo Philipp | ISC | Bundled | Native calls of LWJGL 3 |
| [musl](https://musl.libc.org/) (via OpenOrbis) | Rich Felker and contributors | MIT | Bundled | C library |
| [libc++ and libc++abi](https://libcxx.llvm.org/) (via OpenOrbis) | LLVM Project | Apache-2.0 with LLVM exception | Bundled | C++ library |
| [Mozilla root certificates](https://wiki.mozilla.org/CA) | Mozilla | MPL-2.0 | Bundled | HTTPS verification |

## Libraries for Linux mods

Some mods made for Linux need these libraries. They are in `atelier-ps4.pkg`. `atelier-ps4-leger.pkg` downloads them from this repository's releases, only when a mod needs them. The files are not modified.

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [libstdc++ and libgcc](https://gcc.gnu.org/) (GCC) | Free Software Foundation and the GCC contributors | GPL-3.0 with GCC Runtime Library Exception | Bundled | C++ and GCC runtime libraries |
| [Eclipse Temurin](https://adoptium.net/) 17, 21, 25: `libawt`, `libawt_headless`, `libfontmanager`, `libfreetype`, `libinstrument`, `libjli` | Eclipse Adoptium and the OpenJDK contributors | GPL-2.0 with Classpath exception | Bundled | Text drawing and Java agents for some mods |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) (inside `libfontmanager`) | The HarfBuzz authors | "Old MIT" | Bundled | Text shaping |
| [FreeType](https://freetype.org/) (`libfreetype`) | David Turner, Robert Wilhelm, Werner Lemberg and contributors | FreeType License or GPL-2.0 | Bundled | Font rendering |

## Tools of the test variant, absent from the published package

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [wolfSSL](https://github.com/wolfSSL/wolfssl) | wolfSSL Inc. | GPL-3.0 or later | Testing | HTTPS and encryption |
| [wolfSSH](https://github.com/wolfSSL/wolfssh) | wolfSSL Inc. | GPL-3.0 or later | Testing | SSH access for development |

## Game, LWJGL and graphics

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [LWJGL 2](https://github.com/LWJGL/lwjgl) | LWJGL Project | BSD-3-Clause | Bundled, adapted | `lwjgl-ps4.jar`: 2.9.4 with our PS4 classes |
| [LWJGL 3](https://github.com/LWJGL/lwjgl3) | LWJGL Project | BSD-3-Clause | Bundled, adapted | Native bindings and patched 3.2.2 jars |
| [Mesa](https://www.mesa3d.org/) | Mesa Project | Mostly MIT | Bundled | radeonsi OpenGL driver; its registers also serve as a reference |
| [mesa-ps4](https://github.com/orbis-ports/mesa-ps4) | orbis-ports and contributors | Mostly MIT (Mesa) | Bundled | Port of Mesa to PS4 |
| [mesa-orbis](https://github.com/CyreneLauncher/mesa-orbis) | CyreneLauncher | Mostly MIT (Mesa) | Bundled | Copy of the port used for building |
| [orbis-compat](https://github.com/orbis-ports/orbis-compat) | Mikołaj Mikołajczyk | MIT, one BSD-3-Clause header | Bundled | System compatibility for Mesa |
| [orbis-porting-kit](https://github.com/orbis-ports/orbis-porting-kit) | Mikołaj Mikołajczyk | MIT, one GPL-3.0 linker script | Tool | Mesa build configuration |
| [AMD GPU documentation](https://gpuopen.com/) | AMD | not verified | Reference | Registers and instructions of the chip (GCN) |

## Fonts

| Font | Author | License | Use |
|---|---|---|---|
| [Source Sans Pro](https://github.com/adobe-fonts/source-sans) Semibold | Adobe (Paul D. Hunt) | SIL OFL 1.1 | Bundled (launcher text) |
| [Noto Sans Arabic and Noto Sans CJK](https://github.com/notofonts) | Google and Adobe | SIL OFL 1.1 | Bundled (Arabic, Chinese, Japanese and Korean text of the launcher) |
| [DejaVu Sans Mono](https://dejavu-fonts.github.io/) | DejaVu team, based on Bitstream Vera | Bitstream Vera and DejaVu license | Bundled (development screen) |
| [DejaVu Sans](https://dejavu-fonts.github.io/) | DejaVu team, based on Bitstream Vera | Bitstream Vera and DejaVu license | Bundled (text drawing for some mods) |

## PS4: tools and homebrew

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis | GPL-3.0 | Bundled (empty modules `libc.prx` and `libSceFios2.prx`), tool | SDK and linking |
| [right.sprx](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/src/modules/right) | IDC, in OpenOrbis | GPL-3.0 (OpenOrbis repository) | Bundled | Application information screen |
| [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg) (`PkgTool`, via OpenOrbis) | maxton | LGPL-3.0 | Tool | PKG creation |
| [GoldHEN](https://github.com/GoldHEN/GoldHEN) | SiSTRo | no published license | Required on the console | Homebrew and PKG installation |
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) | GoldHEN | MIT | Reference | Study of plugins |
| [GoldHEN Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) | GoldHEN | GPL-3.0 | Reference | Study of plugins |
| [henloader_lp](https://github.com/GoldHEN/henloader_lp) | Andy Nguyen, Gezine, 15432 | MIT | Reference | Study |
| [ps4debug](https://github.com/GoldHEN/ps4debug) | GoldHEN | no published license | Reference | Study |
| [VCFG](https://github.com/Melnikoff07/vcfg) | Melnikoff07 and contributors | MIT | Adapted (principle) | Handling of the plugin file for GnmScale, seen in its launcher |
| GnmScale | its developer (name not confirmed) | not verified | Not included | Independent plugin, installed by the user |
| [PS4 Developer wiki](https://www.psdevwiki.com/ps4/) | Wiki contributors | not verified | Reference | Documentation of the hardware and the system |

## Emulator and build tools

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | shadPS4 team | GPL-2.0 | Tool, reference | Testing, and reference on the GPU and video |
| [LLVM, Clang, LLD](https://llvm.org/) | LLVM Project | Apache-2.0 with LLVM exception | Tool | Compilation and shader assembly |
| [Meson](https://mesonbuild.com/) and [Ninja](https://ninja-build.org/) | Their contributors | Apache-2.0 | Tool | Building Mesa |
| [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) | ZXing-C++ contributors | Apache-2.0 | Tool | Reading back QR codes during tests |
| [OpenSSL](https://www.openssl.org/) 1.0 | OpenSSL Project | OpenSSL and SSLeay license | Tool | Required by `PkgTool` |

## Launcher, mods and services

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) | Prism Launcher contributors | GPL-3.0 | Reference | Instance format |
| [Prism metadata](https://meta.prismlauncher.org/) | Prism Launcher | no published license | Downloaded | Catalog of versions and loaders |
| [HMCL](https://github.com/HMCL-dev/HMCL) | HMCL-dev | GPL-3.0 | Reference | Study of another launcher |
| [Modrinth](https://modrinth.com/) and its [API](https://docs.modrinth.com/api/) | Modrinth | Depends on each mod and component | Downloaded | Searching and installing mods and modpacks |
| [CurseForge](https://www.curseforge.com/) | Overwolf | Proprietary service | Reference | Inspiration only, not supported |
| [Forge](https://github.com/MinecraftForge/MinecraftForge) | Minecraft Forge team | LGPL-2.1 | Downloaded | Mod loader |
| [NeoForge](https://github.com/neoforged/NeoForge) | NeoForged | LGPL-2.1 | Downloaded | Mod loader |
| [Fabric](https://github.com/FabricMC/fabric-loader) | FabricMC | Apache-2.0 | Downloaded | Mod loader |
| [Quilt](https://github.com/QuiltMC/quilt-loader) | QuiltMC | Apache-2.0 | Downloaded | Mod loader |
| [Legacy Fabric](https://legacyfabric.net/) | Legacy Fabric team | Depends on the repository | Downloaded | Fabric for versions before 1.14 |
| [Controlify](https://github.com/isXander/Controlify) | isXander | LGPL-3.0 | Reference | Ideas for the controller |
| [mclo.gs](https://mclo.gs/) | Aternos | MIT (service code) | Online service | Sharing a crash report, at the player's request |
| [ForgeWrapper](https://github.com/ZekerZhayard/ForgeWrapper) | ZekerZhayard | MIT | Downloaded | Launching recent Forge |
| [SpongePowered Mixin](https://github.com/SpongePowered/Mixin) | SpongePowered | MIT | Tool | Compiling our Fabric lightening tweaks |

## Other Minecraft Java launchers for PS4

Three other teams have brought Minecraft Java to the PS4. None of their files is included and no code from their launchers is reused; their work gave us ideas. We thank them.

| Project | Author | License | Use | Role |
|---|---|---|---|---|
| [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher) | Wondermine (CyreneLauncher) | no published license | Reference | Recent Java and Mesa on PS4; ideas: keyboard opening on text fields, resuming downloads, sharing logs |
| [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) | joaopradott-spec | no published license | Reference | Port of TLauncher to PS4; idea: keyboard opening on text fields |
| Roberix Launcher | Minu Studios | source code not published | Reference | PS4 launcher based on CyreneLauncher, studied only |

## Mods used for testing

None of these mods is included.

| Mod | Author | License | Role |
|---|---|---|---|
| [Entity Culling](https://github.com/tr7zw/EntityCulling) | tr7zw | tr7zw Protective License | Performance measurements |
| [FoamFix](https://github.com/asiekierka/FoamFix) | asie (asiekierka) | no published license | Performance measurements |
| [Just Enough Items](https://github.com/mezz/JustEnoughItems) | mezz | MIT | Mod testing |
| [Biomes O' Plenty](https://github.com/Glitchfiend/BiomesOPlenty) | Glitchfiend (Adubbz, Amnet, Cheeserolls, Forstride, ted80) | CC BY-NC-ND 4.0 | Mod testing |
| [Distant Horizons](https://gitlab.com/distant-horizons-team/distant-horizons) | jeseibel and contributors | LGPL-3.0 | Testing the Linux libraries of mods |
| [Axiom](https://modrinth.com/mod/axiom) | Moulberry | All rights reserved | Testing the Linux libraries of mods |
| [Flashback](https://github.com/Moulberry/Flashback) | Moulberry | All rights reserved | Testing the Linux libraries of mods |
| [Physics Mod](https://modrinth.com/mod/physicsmod) | haubna | All rights reserved | Testing the Linux libraries of mods and modpacks |
| [Caxton](https://gitlab.com/Kyarei/caxton) | flirora | MIT | Testing the Linux libraries of mods |

## Modpacks played on console

None of these modpacks is included. The license is the one shown on Modrinth for the pack; each mod keeps its own.

| Modpack | Author | License | Role |
|---|---|---|---|
| [Fabulously Optimized](https://modrinth.com/modpack/fabulously-optimized) | The Fabulously Optimized team (robotkoer and contributors) | BSD-3-Clause | Compatibility testing |
| [Remarkably Optimized](https://modrinth.com/modpack/remarkably) | ThatDeeJay | MIT | Compatibility testing |
| [THE DWELLERS](https://modrinth.com/modpack/dwellers-modpack) | Sfenel | CC BY-NC 4.0 | Compatibility testing |
| [Vanilla Perfected](https://modrinth.com/modpack/vanilla-perfected) | demonjoeTV | MIT | Compatibility testing |
| [Distant Horizons & Iris Shaders](https://modrinth.com/modpack/distant-horizons-iris-shaders) | Piotr_Barcz, SquireDot | All rights reserved | Compatibility testing |

## Test players

None of these projects is included.

| Project | Author | License | Role |
|---|---|---|---|
| [Baritone](https://github.com/cabaletta/baritone) | cabaletta, leijurv and contributors | LGPL-3.0 | Automatic movement during long tests |
| [JARVIS-VLA](https://huggingface.co/CraftJarvis/JarvisVLA-Qwen2-VL-7B) | Muyao Li, Zihao Wang, Kaichen He, Xiaojian Ma, Yitao Liang (CraftJarvis) | MIT | Model that plays Minecraft, for testing |
| [Lumine 2](https://huggingface.co/LumineResearch/Lumine2) | Lumine Research | Apache-2.0 | Model that plays Minecraft, for testing |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | ggml-org | MIT | Running these models on PC |
| [MCP (Mod Coder Pack)](https://github.com/ModCoderPack/MCPMappingsArchive) | Searge and the MCP team | The project's own text | Code names for compiling Baritone |

## Projects studied for the PS4 GPU

No code was taken from them.

| Project | Author | License |
|---|---|---|
| [GPCS4](https://github.com/Inori/GPCS4) | Inori | GPL-3.0 |
| [ps4_gl_test](https://github.com/flatz/ps4_gl_test) | flatz | no published license |
| [freegnm](https://github.com/lateleite/freegnm) | lateleite | MIT |
| [opengnm-stack](https://github.com/PS4-OpenGNM/opengnm-stack) | PS4-OpenGNM | MIT |
| [liborbis](https://github.com/orbisdev/liborbis) | orbisdev | no published license |
| [SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) | OpenOrbis | SDL notice (`COPYING.txt`) |
| [RetroArch](https://github.com/libretro/RetroArch) | libretro | GPL-3.0 |
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante | GPL-3.0 and LGPL-3.0 |
| [Sodium](https://github.com/CaffeineMC/sodium) | CaffeineMC (jellysquid3) | Polyform Shield 1.0.0 |

## Interface references

These projects and documents inspired the look of the launcher. None of their images or assets is reused.

| Reference | Author |
|---|---|
| [Playnite](https://playnite.link/) | Josef Nemec (MIT license) |
| [ES-DE](https://es-de.org/) | ES-DE team |
| [Modrinth App](https://modrinth.com/app) | Modrinth |
| [Prism Launcher](https://prismlauncher.org/) | Prism Launcher contributors |
| [Official Minecraft Launcher](https://www.minecraft.net/) | Mojang |
| [SKLauncher](https://skmedix.pl/) | skmedix |
| [TLauncher](https://tlauncher.org/) | TLauncher |
| [GDLauncher](https://github.com/gorilla-devs/GDLauncher) | gorilla-devs |
| [Xbox Accessibility Guidelines](https://learn.microsoft.com/en-us/gaming/accessibility/) | Microsoft |
| [WCAG, text contrast](https://www.w3.org/TR/WCAG21/) | W3C |

## Minecraft and PlayStation

| Rights holder | What belongs to them | In this project |
|---|---|---|
| Mojang and Microsoft | Minecraft, its files and its trademarks | Not included. Downloaded by the console from Mojang's servers. |
| Sony | PlayStation, PS4, DualShock and the system software | Trademarks mentioned to refer to the console |

This project is not affiliated with any of the rights holders and authors named.
