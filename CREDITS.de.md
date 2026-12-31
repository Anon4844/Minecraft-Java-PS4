# Mitwirkende

Danke an die Autoren der folgenden Projekte.

Die Spalte „Nutzung“ gibt an, wie die Arbeit genutzt wurde:

- **Enthalten**: im PKG vorhanden.
- **Angepasst**: in unseren Code übernommen oder geändert.
- **Werkzeug**: zum Kompilieren oder Testen genutzt, nicht verteilt.
- **Referenz**: studiert oder als Inspiration genutzt, ohne Code zu übernehmen.
- **Online-Dienst**: wird nur kontaktiert, wenn der Spieler es verlangt.
- **Heruntergeladen**: von der Konsole bei der Nutzung geholt, nicht von diesem Projekt verteilt.

„Keine veröffentlichte Lizenz“ bedeutet, dass wir am 24. Dezember 2026 keine Lizenzdatei im Repository des Projekts gefunden haben. „Nicht geprüft“ bedeutet, dass wir sie nicht kontrollieren konnten. Die Zeilen zu den Bibliotheken für Linux-Mods sowie die neuen Mods und Modpacks wurden am 31. Dezember 2026 ergänzt und geprüft.

Die Lizenztexte der verteilten Komponenten stehen in [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Java

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [OpenJDK und HotSpot](https://openjdk.org/) | Oracle und die OpenJDK-Mitwirkenden | Nur GPL-2.0, mit Classpath-Ausnahme für einige Teile | Enthalten, angepasst | Virtuelle Maschine und native Bibliotheken |
| [BSD-Portierung von OpenJDK](https://github.com/battleblow) (jdk8u, jdk17u, jdk21u, jdk25u) | battleblow und die Mitwirkenden der BSD-Portierung | GPL-2.0, mit Classpath-Ausnahme für einige Teile | Enthalten, angepasst | Grundlage unserer PS4-Anpassung |
| [Eclipse Temurin](https://adoptium.net/) 8, 17, 21, 25 | Eclipse Adoptium | GPL-2.0 mit Classpath-Ausnahme | Enthalten, Werkzeug | Java-Klassen, `zipfs.jar`, `nashorn.jar`, Kompilierung |
| [JamVM](https://github.com/jserv/jamvm) | Robert Lougher | GPL-2.0 oder später | Angepasst | Erste Engine und Ersatz-Engine beim Kompilieren |
| [jamvm-ps4](https://github.com/sleirsgoevy/jamvm-ps4) | sleirsgoevy | keine veröffentlichte Lizenz | Referenz | Frühere Portierung von JamVM auf die PS4 |

## Im Paket enthaltene Bibliotheken

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 | Die Mbed-TLS-Mitwirkenden | Apache-2.0 oder GPL-2.0 oder später (unter GPL übernommen) | Enthalten | HTTPS und Prüfsummen |
| [TweetNaCl](https://tweetnacl.cr.yp.to/) | Daniel J. Bernstein und Mitautoren | Gemeinfrei | Enthalten | Signatur der Updates |
| [libwebp](https://github.com/webmproject/libwebp) | Google | BSD-3-Clause | Enthalten | Bilder des Launchers |
| [stb](https://github.com/nothings/stb) | Sean Barrett und Mitwirkende | Gemeinfrei oder MIT | Enthalten | Bilder und LWJGL-Funktionen |
| [zlib](https://zlib.net/) (Kopie aus OpenJDK) | Jean-loup Gailly, Mark Adler | zlib | Enthalten | Dekomprimierung |
| fdlibm (Kopie aus OpenJDK) | Sun Microsystems | Freie Lizenz von Sun | Enthalten | Mathematische Berechnungen |
| Elliptische Kurven `sunec` (Kopie aus OpenJDK 8, aus NSS stammend) | Sun, Mozilla und Mitwirkende | LGPL-2.1 oder später | Enthalten | HTTPS auf der Java-8-Seite |
| [dyncall](https://dyncall.org/) (Kopie aus LWJGL) | Daniel Adler, Tassilo Philipp | ISC | Enthalten | Native Aufrufe von LWJGL 3 |
| [musl](https://musl.libc.org/) (über OpenOrbis) | Rich Felker und Mitwirkende | MIT | Enthalten | C-Bibliothek |
| [libc++ und libc++abi](https://libcxx.llvm.org/) (über OpenOrbis) | LLVM-Projekt | Apache-2.0 mit LLVM-Ausnahme | Enthalten | C++-Bibliothek |
| [Mozilla-Stammzertifikate](https://wiki.mozilla.org/CA) | Mozilla | MPL-2.0 | Enthalten | HTTPS-Überprüfung |

## Bibliotheken für Linux-Mods

Manche für Linux gemachte Mods brauchen diese Bibliotheken. Sie sind in `atelier-ps4.pkg` enthalten. `atelier-ps4-leger.pkg` lädt sie aus den „Releases“ dieses Repositorys, nur wenn ein Mod sie braucht. Die Dateien sind unverändert.

| Projekt | Autor | Lizenz | Nutzung | Aufgabe |
|---|---|---|---|---|
| [libstdc++ und libgcc](https://gcc.gnu.org/) (GCC) | Free Software Foundation und die Mitwirkenden von GCC | GPL-3.0 mit GCC Runtime Library Exception | Enthalten | Laufzeitbibliotheken von C++ und GCC |
| [Eclipse Temurin](https://adoptium.net/) 17, 21, 25: `libawt`, `libawt_headless`, `libfontmanager`, `libfreetype`, `libinstrument`, `libjli` | Eclipse Adoptium und die Mitwirkenden von OpenJDK | GPL-2.0 mit Classpath-Ausnahme | Enthalten | Textdarstellung und Java-Agenten für manche Mods |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) (in `libfontmanager`) | Die Autoren von HarfBuzz | „Old MIT“ | Enthalten | Textsatz |
| [FreeType](https://freetype.org/) (`libfreetype`) | David Turner, Robert Wilhelm, Werner Lemberg und Mitwirkende | FreeType-Lizenz oder GPL-2.0 | Enthalten | Darstellung von Schriften |

## Werkzeuge der Testvariante, nicht im veröffentlichten Paket

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [wolfSSL](https://github.com/wolfSSL/wolfssl) | wolfSSL Inc. | GPL-3.0 oder später | Tests | HTTPS und Verschlüsselung |
| [wolfSSH](https://github.com/wolfSSL/wolfssh) | wolfSSL Inc. | GPL-3.0 oder später | Tests | SSH-Zugang für die Entwicklung |

## Spiel, LWJGL und Grafik

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [LWJGL 2](https://github.com/LWJGL/lwjgl) | LWJGL-Projekt | BSD-3-Clause | Enthalten, angepasst | `lwjgl-ps4.jar`: 2.9.4 mit unseren PS4-Klassen |
| [LWJGL 3](https://github.com/LWJGL/lwjgl3) | LWJGL-Projekt | BSD-3-Clause | Enthalten, angepasst | Native Bindings und korrigierte 3.2.2-Jars |
| [Mesa](https://www.mesa3d.org/) | Mesa-Projekt | Überwiegend MIT | Enthalten | OpenGL-Treiber radeonsi; seine Register dienen auch als Referenz |
| [mesa-ps4](https://github.com/orbis-ports/mesa-ps4) | orbis-ports und Mitwirkende | Überwiegend MIT (Mesa) | Enthalten | Portierung von Mesa auf die PS4 |
| [mesa-orbis](https://github.com/CyreneLauncher/mesa-orbis) | CyreneLauncher | Überwiegend MIT (Mesa) | Enthalten | Für den Bau genutzte Kopie der Portierung |
| [orbis-compat](https://github.com/orbis-ports/orbis-compat) | Mikołaj Mikołajczyk | MIT, ein Header BSD-3-Clause | Enthalten | Systemkompatibilität für Mesa |
| [orbis-porting-kit](https://github.com/orbis-ports/orbis-porting-kit) | Mikołaj Mikołajczyk | MIT, ein Linker-Skript GPL-3.0 | Werkzeug | Kompilierkonfiguration von Mesa |
| [GPU-Dokumentation von AMD](https://gpuopen.com/) | AMD | nicht geprüft | Referenz | Register und Befehle des Chips (GCN) |

## Schriftarten

| Schriftart | Autor | Lizenz | Nutzung |
|---|---|---|---|
| [Source Sans Pro](https://github.com/adobe-fonts/source-sans) Semibold | Adobe (Paul D. Hunt) | SIL OFL 1.1 | Enthalten (Text des Launchers) |
| [Noto Sans Arabic und Noto Sans CJK](https://github.com/notofonts) | Google und Adobe | SIL OFL 1.1 | Enthalten (arabische, chinesische, japanische und koreanische Texte des Launchers) |
| [DejaVu Sans Mono](https://dejavu-fonts.github.io/) | DejaVu-Team, nach Bitstream Vera | Bitstream-Vera- und DejaVu-Lizenz | Enthalten (Entwicklungsbildschirm) |
| [DejaVu Sans](https://dejavu-fonts.github.io/) | DejaVu-Team, nach Bitstream Vera | Bitstream-Vera- und DejaVu-Lizenz | Enthalten (Textdarstellung mancher Mods) |

## PS4: Werkzeuge und Homebrew

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis | GPL-3.0 | Enthalten (leere Module `libc.prx` und `libSceFios2.prx`), Werkzeug | SDK und Linken |
| [right.sprx](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/src/modules/right) | IDC, in OpenOrbis | GPL-3.0 (OpenOrbis-Repository) | Enthalten | Informationsbildschirm der Anwendung |
| [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg) (`PkgTool`, über OpenOrbis) | maxton | LGPL-3.0 | Werkzeug | Erstellung des PKG |
| [GoldHEN](https://github.com/GoldHEN/GoldHEN) | SiSTRo | keine veröffentlichte Lizenz | Auf der Konsole erforderlich | Homebrew und Installation des PKG |
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) | GoldHEN | MIT | Referenz | Studium der Plugins |
| [GoldHEN Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) | GoldHEN | GPL-3.0 | Referenz | Studium der Plugins |
| [henloader_lp](https://github.com/GoldHEN/henloader_lp) | Andy Nguyen, Gezine, 15432 | MIT | Referenz | Studium |
| [ps4debug](https://github.com/GoldHEN/ps4debug) | GoldHEN | keine veröffentlichte Lizenz | Referenz | Studium |
| [VCFG](https://github.com/Melnikoff07/vcfg) | Melnikoff07 und Mitwirkende | MIT | Angepasst (Prinzip) | Verwaltung der Plugin-Datei für GnmScale, in seinem Launcher gesehen |
| GnmScale | sein Entwickler (Name nicht bestätigt) | nicht geprüft | Nicht enthalten | Unabhängiges Plugin, vom Benutzer installiert |
| [PS4 Developer wiki](https://www.psdevwiki.com/ps4/) | Die Mitwirkenden des Wikis | nicht geprüft | Referenz | Dokumentation der Hardware und des Systems |

## Emulator und Kompilierwerkzeuge

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | shadPS4-Team | GPL-2.0 | Werkzeug, Referenz | Tests und Referenz zu GPU und Video |
| [LLVM, Clang, LLD](https://llvm.org/) | LLVM-Projekt | Apache-2.0 mit LLVM-Ausnahme | Werkzeug | Kompilierung und Assemblieren der Shader |
| [Meson](https://mesonbuild.com/) und [Ninja](https://ninja-build.org/) | Ihre Mitwirkenden | Apache-2.0 | Werkzeug | Bau von Mesa |
| [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) | ZXing-C++-Mitwirkende | Apache-2.0 | Werkzeug | Gegenlesen der QR-Codes während der Tests |
| [OpenSSL](https://www.openssl.org/) 1.0 | OpenSSL-Projekt | OpenSSL- und SSLeay-Lizenz | Werkzeug | Von `PkgTool` benötigt |

## Launcher, Mods und Dienste

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) | Prism-Launcher-Mitwirkende | GPL-3.0 | Referenz | Format der Instanzen |
| [Prism-Metadaten](https://meta.prismlauncher.org/) | Prism Launcher | keine veröffentlichte Lizenz | Heruntergeladen | Katalog der Versionen und Loader |
| [HMCL](https://github.com/HMCL-dev/HMCL) | HMCL-dev | GPL-3.0 | Referenz | Studium eines anderen Launchers |
| [Modrinth](https://modrinth.com/) und seine [API](https://docs.modrinth.com/api/) | Modrinth | Je nach Mod und Komponente | Heruntergeladen | Suche und Installation von Mods und Modpacks |
| [CurseForge](https://www.curseforge.com/) | Overwolf | Proprietärer Dienst | Referenz | Nur Inspiration, nicht unterstützt |
| [Forge](https://github.com/MinecraftForge/MinecraftForge) | Minecraft-Forge-Team | LGPL-2.1 | Heruntergeladen | Mod-Loader |
| [NeoForge](https://github.com/neoforged/NeoForge) | NeoForged | LGPL-2.1 | Heruntergeladen | Mod-Loader |
| [Fabric](https://github.com/FabricMC/fabric-loader) | FabricMC | Apache-2.0 | Heruntergeladen | Mod-Loader |
| [Quilt](https://github.com/QuiltMC/quilt-loader) | QuiltMC | Apache-2.0 | Heruntergeladen | Mod-Loader |
| [Legacy Fabric](https://legacyfabric.net/) | Legacy-Fabric-Team | Je nach Repository | Heruntergeladen | Fabric für Versionen vor 1.14 |
| [Controlify](https://github.com/isXander/Controlify) | isXander | LGPL-3.0 | Referenz | Ideen für den Controller |
| [mclo.gs](https://mclo.gs/) | Aternos | MIT (Code des Dienstes) | Online-Dienst | Teilen eines Absturzberichts auf Wunsch des Spielers |
| [ForgeWrapper](https://github.com/ZekerZhayard/ForgeWrapper) | ZekerZhayard | MIT | Heruntergeladen | Start von neuerem Forge |
| [SpongePowered Mixin](https://github.com/SpongePowered/Mixin) | SpongePowered | MIT | Werkzeug | Kompilieren unserer Fabric-Entlastung |

## Andere Minecraft-Java-Launcher für die PS4

Drei andere Teams haben Minecraft Java auf die PS4 portiert. Keine ihrer Dateien ist enthalten und kein Code ihrer Launcher wird übernommen; ihre Arbeit hat uns Ideen gegeben. Wir danken ihnen.

| Projekt | Autor | Lizenz | Nutzung | Rolle |
|---|---|---|---|---|
| [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher) | Wondermine (CyreneLauncher) | keine veröffentlichte Lizenz | Referenz | Neueres Java und Mesa auf der PS4; Ideen: Tastatur öffnet sich bei Textfeldern, Fortsetzen von Downloads, Teilen der Protokolle |
| [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) | joaopradott-spec | keine veröffentlichte Lizenz | Referenz | Portierung von TLauncher auf die PS4; Idee: Tastatur öffnet sich bei Textfeldern |
| Roberix Launcher | Minu Studios | Quellcode nicht veröffentlicht | Referenz | Auf CyreneLauncher basierender Launcher für die PS4, nur studiert |

## Für die Tests genutzte Mods

Keiner dieser Mods ist enthalten.

| Mod | Autor | Lizenz | Rolle |
|---|---|---|---|
| [Entity Culling](https://github.com/tr7zw/EntityCulling) | tr7zw | tr7zw Protective License | Leistungsmessungen |
| [FoamFix](https://github.com/asiekierka/FoamFix) | asie (asiekierka) | keine veröffentlichte Lizenz | Leistungsmessungen |
| [Just Enough Items](https://github.com/mezz/JustEnoughItems) | mezz | MIT | Mod-Tests |
| [Biomes O' Plenty](https://github.com/Glitchfiend/BiomesOPlenty) | Glitchfiend (Adubbz, Amnet, Cheeserolls, Forstride, ted80) | CC BY-NC-ND 4.0 | Mod-Tests |
| [Distant Horizons](https://gitlab.com/distant-horizons-team/distant-horizons) | jeseibel und Mitwirkende | LGPL-3.0 | Test der Linux-Bibliotheken von Mods |
| [Axiom](https://modrinth.com/mod/axiom) | Moulberry | Alle Rechte vorbehalten | Test der Linux-Bibliotheken von Mods |
| [Flashback](https://github.com/Moulberry/Flashback) | Moulberry | Alle Rechte vorbehalten | Test der Linux-Bibliotheken von Mods |
| [Physics Mod](https://modrinth.com/mod/physicsmod) | haubna | Alle Rechte vorbehalten | Test der Linux-Bibliotheken von Mods und von Modpacks |
| [Caxton](https://gitlab.com/Kyarei/caxton) | flirora | MIT | Test der Linux-Bibliotheken von Mods |

## Auf der Konsole gespielte Modpacks

Keines dieser Modpacks ist enthalten. Angegeben ist die Lizenz, die Modrinth für das Paket nennt; jeder Mod behält seine eigene.

| Modpack | Autor | Lizenz | Aufgabe |
|---|---|---|---|
| [Fabulously Optimized](https://modrinth.com/modpack/fabulously-optimized) | Das Team von Fabulously Optimized (robotkoer und Mitwirkende) | BSD-3-Clause | Kompatibilitätstests |
| [Remarkably Optimized](https://modrinth.com/modpack/remarkably) | ThatDeeJay | MIT | Kompatibilitätstests |
| [THE DWELLERS](https://modrinth.com/modpack/dwellers-modpack) | Sfenel | CC BY-NC 4.0 | Kompatibilitätstests |
| [Vanilla Perfected](https://modrinth.com/modpack/vanilla-perfected) | demonjoeTV | MIT | Kompatibilitätstests |
| [Distant Horizons & Iris Shaders](https://modrinth.com/modpack/distant-horizons-iris-shaders) | Piotr_Barcz, SquireDot | Alle Rechte vorbehalten | Kompatibilitätstests |

## Testspieler

Keines dieser Projekte ist enthalten.

| Projekt | Autor | Lizenz | Rolle |
|---|---|---|---|
| [Baritone](https://github.com/cabaletta/baritone) | cabaletta, leijurv und Mitwirkende | LGPL-3.0 | Automatische Bewegungen während langer Tests |
| [JARVIS-VLA](https://huggingface.co/CraftJarvis/JarvisVLA-Qwen2-VL-7B) | Muyao Li, Zihao Wang, Kaichen He, Xiaojian Ma, Yitao Liang (CraftJarvis) | MIT | Modell, das Minecraft spielt, für die Tests |
| [Lumine 2](https://huggingface.co/LumineResearch/Lumine2) | Lumine Research | Apache-2.0 | Modell, das Minecraft spielt, für die Tests |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | ggml-org | MIT | Ausführen dieser Modelle auf dem PC |
| [MCP (Mod Coder Pack)](https://github.com/ModCoderPack/MCPMappingsArchive) | Searge und das MCP-Team | Eigener Text des Projekts | Namen im Code zum Kompilieren von Baritone |

## Für die GPU der PS4 studierte Projekte

Aus ihnen wurde kein Code übernommen.

| Projekt | Autor | Lizenz |
|---|---|---|
| [GPCS4](https://github.com/Inori/GPCS4) | Inori | GPL-3.0 |
| [ps4_gl_test](https://github.com/flatz/ps4_gl_test) | flatz | keine veröffentlichte Lizenz |
| [freegnm](https://github.com/lateleite/freegnm) | lateleite | MIT |
| [opengnm-stack](https://github.com/PS4-OpenGNM/opengnm-stack) | PS4-OpenGNM | MIT |
| [liborbis](https://github.com/orbisdev/liborbis) | orbisdev | keine veröffentlichte Lizenz |
| [SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) | OpenOrbis | SDL-Hinweis (`COPYING.txt`) |
| [RetroArch](https://github.com/libretro/RetroArch) | libretro | GPL-3.0 |
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante | GPL-3.0 und LGPL-3.0 |
| [Sodium](https://github.com/CaffeineMC/sodium) | CaffeineMC (jellysquid3) | Polyform Shield 1.0.0 |

## Referenzen für die Oberfläche

Diese Projekte und Dokumente haben die Darstellung des Launchers inspiriert. Keines ihrer Bilder und keine ihrer Ressourcen wird übernommen.

| Referenz | Autor |
|---|---|
| [Playnite](https://playnite.link/) | Josef Nemec (MIT-Lizenz) |
| [ES-DE](https://es-de.org/) | ES-DE-Team |
| [Modrinth App](https://modrinth.com/app) | Modrinth |
| [Prism Launcher](https://prismlauncher.org/) | Prism-Launcher-Mitwirkende |
| [Offizieller Minecraft Launcher](https://www.minecraft.net/) | Mojang |
| [SKLauncher](https://skmedix.pl/) | skmedix |
| [TLauncher](https://tlauncher.org/) | TLauncher |
| [GDLauncher](https://github.com/gorilla-devs/GDLauncher) | gorilla-devs |
| [Xbox-Richtlinien zur Barrierefreiheit](https://learn.microsoft.com/en-us/gaming/accessibility/) | Microsoft |
| [WCAG, Textkontrast](https://www.w3.org/TR/WCAG21/) | W3C |

## Minecraft und PlayStation

| Rechteinhaber | Was ihm gehört | In diesem Projekt |
|---|---|---|
| Mojang und Microsoft | Minecraft, seine Dateien und seine Marken | Nicht enthalten. Von der Konsole von den Servern von Mojang heruntergeladen. |
| Sony | PlayStation, PS4, DualShock und die Systemsoftware | Marken, genannt zur Bezeichnung der Konsole |

Dieses Projekt ist mit keinem der genannten Rechteinhaber und Autoren verbunden.
