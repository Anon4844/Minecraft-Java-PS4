# Créditos

Gracias a los autores de los proyectos siguientes.

La columna «Uso» indica cómo ha servido el trabajo:

- **Incluido**: presente en el PKG.
- **Adaptado**: reutilizado o modificado en nuestro código.
- **Herramienta**: usado para compilar o probar, no se distribuye.
- **Referencia**: estudiado o fuente de inspiración, sin reutilizar código.
- **Servicio en línea**: solo se contacta cuando el jugador lo pide.
- **Descargado**: lo obtiene la consola al usarlo; este proyecto no lo distribuye.

«Ninguna licencia publicada» significa que no encontramos ningún archivo de licencia en el repositorio del proyecto el 24 de diciembre de 2026. «No verificada» significa que no pudimos comprobarla. Las filas sobre las bibliotecas para mods de Linux, y los nuevos mods y modpacks, se añadieron y verificaron el 31 de diciembre de 2026.

Los textos de las licencias de los componentes distribuidos están en [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Java

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [OpenJDK y HotSpot](https://openjdk.org/) | Oracle y los colaboradores de OpenJDK | Solo GPL-2.0, con excepción Classpath para algunas partes | Incluido, adaptado | Máquina virtual y bibliotecas nativas |
| [Port BSD de OpenJDK](https://github.com/battleblow) (jdk8u, jdk17u, jdk21u, jdk25u) | battleblow y los colaboradores del port BSD | GPL-2.0, con excepción Classpath para algunas partes | Incluido, adaptado | Base de nuestra adaptación para PS4 |
| [Eclipse Temurin](https://adoptium.net/) 8, 17, 21, 25 | Eclipse Adoptium | GPL-2.0 con excepción Classpath | Incluido, herramienta | Clases Java, `zipfs.jar`, `nashorn.jar`, compilación |
| [JamVM](https://github.com/jserv/jamvm) | Robert Lougher | GPL-2.0 o posterior | Adaptado | Primer motor, y motor de reserva al compilar |
| [jamvm-ps4](https://github.com/sleirsgoevy/jamvm-ps4) | sleirsgoevy | ninguna licencia publicada | Referencia | Port anterior de JamVM a PS4 |

## Bibliotecas incluidas en el paquete

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 | Los colaboradores de Mbed TLS | Apache-2.0 o GPL-2.0 o posterior (usada bajo GPL) | Incluido | HTTPS y huellas |
| [TweetNaCl](https://tweetnacl.cr.yp.to/) | Daniel J. Bernstein y coautores | Dominio público | Incluido | Firma de las actualizaciones |
| [libwebp](https://github.com/webmproject/libwebp) | Google | BSD-3-Clause | Incluido | Imágenes del launcher |
| [stb](https://github.com/nothings/stb) | Sean Barrett y colaboradores | Dominio público o MIT | Incluido | Imágenes y funciones de LWJGL |
| [zlib](https://zlib.net/) (copia de OpenJDK) | Jean-loup Gailly, Mark Adler | zlib | Incluido | Descompresión |
| fdlibm (copia de OpenJDK) | Sun Microsystems | Licencia libre de Sun | Incluido | Cálculos matemáticos |
| Curvas elípticas `sunec` (copia de OpenJDK 8, procedente de NSS) | Sun, Mozilla y colaboradores | LGPL-2.1 o posterior | Incluido | HTTPS en el lado de Java 8 |
| [dyncall](https://dyncall.org/) (copia de LWJGL) | Daniel Adler, Tassilo Philipp | ISC | Incluido | Llamadas nativas de LWJGL 3 |
| [musl](https://musl.libc.org/) (vía OpenOrbis) | Rich Felker y colaboradores | MIT | Incluido | Biblioteca C |
| [libc++ y libc++abi](https://libcxx.llvm.org/) (vía OpenOrbis) | Proyecto LLVM | Apache-2.0 con excepción LLVM | Incluido | Biblioteca C++ |
| [Certificados raíz de Mozilla](https://wiki.mozilla.org/CA) | Mozilla | MPL-2.0 | Incluido | Verificación HTTPS |

## Bibliotecas para los mods de Linux

Algunos mods hechos para Linux necesitan estas bibliotecas. Están en `atelier-ps4.pkg`. `atelier-ps4-leger.pkg` las descarga de las «Releases» de este repositorio, solo cuando un mod las necesita. Los archivos no se modifican.

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [libstdc++ y libgcc](https://gcc.gnu.org/) (GCC) | Free Software Foundation y los colaboradores de GCC | GPL-3.0 con la GCC Runtime Library Exception | Incluido | Bibliotecas de ejecución de C++ y GCC |
| [Eclipse Temurin](https://adoptium.net/) 17, 21, 25: `libawt`, `libawt_headless`, `libfontmanager`, `libfreetype`, `libinstrument`, `libjli` | Eclipse Adoptium y los colaboradores de OpenJDK | GPL-2.0 con excepción Classpath | Incluido | Dibujo de texto y agentes Java para algunos mods |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) (dentro de `libfontmanager`) | Los autores de HarfBuzz | «Old MIT» | Incluido | Composición del texto |
| [FreeType](https://freetype.org/) (`libfreetype`) | David Turner, Robert Wilhelm, Werner Lemberg y colaboradores | Licencia FreeType o GPL-2.0 | Incluido | Renderizado de fuentes |

## Herramientas de la variante de pruebas, ausentes del paquete publicado

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [wolfSSL](https://github.com/wolfSSL/wolfssl) | wolfSSL Inc. | GPL-3.0 o posterior | Pruebas | HTTPS y cifrado |
| [wolfSSH](https://github.com/wolfSSL/wolfssh) | wolfSSL Inc. | GPL-3.0 o posterior | Pruebas | Acceso SSH de desarrollo |

## Juego, LWJGL y gráficos

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [LWJGL 2](https://github.com/LWJGL/lwjgl) | Proyecto LWJGL | BSD-3-Clause | Incluido, adaptado | `lwjgl-ps4.jar`: 2.9.4 con nuestras clases de PS4 |
| [LWJGL 3](https://github.com/LWJGL/lwjgl3) | Proyecto LWJGL | BSD-3-Clause | Incluido, adaptado | Enlaces nativos y jars 3.2.2 corregidos |
| [Mesa](https://www.mesa3d.org/) | Proyecto Mesa | Principalmente MIT | Incluido | Controlador OpenGL radeonsi; sus registros también sirven de referencia |
| [mesa-ps4](https://github.com/orbis-ports/mesa-ps4) | orbis-ports y colaboradores | Principalmente MIT (Mesa) | Incluido | Port de Mesa a PS4 |
| [mesa-orbis](https://github.com/CyreneLauncher/mesa-orbis) | CyreneLauncher | Principalmente MIT (Mesa) | Incluido | Copia del port usada para la construcción |
| [orbis-compat](https://github.com/orbis-ports/orbis-compat) | Mikołaj Mikołajczyk | MIT, una cabecera BSD-3-Clause | Incluido | Compatibilidad del sistema para Mesa |
| [orbis-porting-kit](https://github.com/orbis-ports/orbis-porting-kit) | Mikołaj Mikołajczyk | MIT, un script de enlazado GPL-3.0 | Herramienta | Configuración de compilación de Mesa |
| [Documentación de GPU de AMD](https://gpuopen.com/) | AMD | no verificada | Referencia | Registros e instrucciones del chip (GCN) |

## Fuentes tipográficas

| Fuente | Autor | Licencia | Uso |
|---|---|---|---|
| [Source Sans Pro](https://github.com/adobe-fonts/source-sans) Semibold | Adobe (Paul D. Hunt) | SIL OFL 1.1 | Incluida (texto del launcher) |
| [Noto Sans Arabic y Noto Sans CJK](https://github.com/notofonts) | Google y Adobe | SIL OFL 1.1 | Incluidas (textos árabes, chinos, japoneses y coreanos del launcher) |
| [DejaVu Sans Mono](https://dejavu-fonts.github.io/) | Equipo DejaVu, a partir de Bitstream Vera | Licencia Bitstream Vera y DejaVu | Incluida (pantalla de desarrollo) |
| [DejaVu Sans](https://dejavu-fonts.github.io/) | Equipo DejaVu, a partir de Bitstream Vera | Licencia Bitstream Vera y DejaVu | Incluida (dibujo de texto de algunos mods) |

## PS4: herramientas y homebrew

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis | GPL-3.0 | Incluido (módulos vacíos `libc.prx` y `libSceFios2.prx`), herramienta | SDK y enlazado |
| [right.sprx](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/src/modules/right) | IDC, en OpenOrbis | GPL-3.0 (repositorio OpenOrbis) | Incluido | Pantalla de información de la aplicación |
| [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg) (`PkgTool`, vía OpenOrbis) | maxton | LGPL-3.0 | Herramienta | Creación del PKG |
| [GoldHEN](https://github.com/GoldHEN/GoldHEN) | SiSTRo | ninguna licencia publicada | Necesario en la consola | Homebrew e instalación del PKG |
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) | GoldHEN | MIT | Referencia | Estudio de los plugins |
| [GoldHEN Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) | GoldHEN | GPL-3.0 | Referencia | Estudio de los plugins |
| [henloader_lp](https://github.com/GoldHEN/henloader_lp) | Andy Nguyen, Gezine, 15432 | MIT | Referencia | Estudio |
| [ps4debug](https://github.com/GoldHEN/ps4debug) | GoldHEN | ninguna licencia publicada | Referencia | Estudio |
| [VCFG](https://github.com/Melnikoff07/vcfg) | Melnikoff07 y colaboradores | MIT | Adaptado (principio) | Gestión del archivo de plugins para GnmScale, vista en su launcher |
| GnmScale | su desarrollador (nombre no confirmado) | no verificada | No incluido | Plugin independiente, instalado por el usuario |
| [PS4 Developer wiki](https://www.psdevwiki.com/ps4/) | Los colaboradores del wiki | no verificada | Referencia | Documentación del hardware y del sistema |

## Emulador y herramientas de compilación

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | Equipo shadPS4 | GPL-2.0 | Herramienta, referencia | Pruebas, y referencia sobre la GPU y el vídeo |
| [LLVM, Clang, LLD](https://llvm.org/) | Proyecto LLVM | Apache-2.0 con excepción LLVM | Herramienta | Compilación y ensamblado de los shaders |
| [Meson](https://mesonbuild.com/) y [Ninja](https://ninja-build.org/) | Sus colaboradores | Apache-2.0 | Herramienta | Construcción de Mesa |
| [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) | Colaboradores de ZXing-C++ | Apache-2.0 | Herramienta | Relectura de los códigos QR durante las pruebas |
| [OpenSSL](https://www.openssl.org/) 1.0 | Proyecto OpenSSL | Licencia OpenSSL y SSLeay | Herramienta | Requerido por `PkgTool` |

## Launcher, mods y servicios

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) | Colaboradores de Prism Launcher | GPL-3.0 | Referencia | Formato de las instancias |
| [Metadatos de Prism](https://meta.prismlauncher.org/) | Prism Launcher | ninguna licencia publicada | Descargado | Catálogo de versiones y cargadores |
| [HMCL](https://github.com/HMCL-dev/HMCL) | HMCL-dev | GPL-3.0 | Referencia | Estudio de otro launcher |
| [Modrinth](https://modrinth.com/) y su [API](https://docs.modrinth.com/api/) | Modrinth | Según cada mod y componente | Descargado | Búsqueda e instalación de mods y modpacks |
| [CurseForge](https://www.curseforge.com/) | Overwolf | Servicio propietario | Referencia | Solo inspiración, no compatible |
| [Forge](https://github.com/MinecraftForge/MinecraftForge) | Equipo de Minecraft Forge | LGPL-2.1 | Descargado | Cargador de mods |
| [NeoForge](https://github.com/neoforged/NeoForge) | NeoForged | LGPL-2.1 | Descargado | Cargador de mods |
| [Fabric](https://github.com/FabricMC/fabric-loader) | FabricMC | Apache-2.0 | Descargado | Cargador de mods |
| [Quilt](https://github.com/QuiltMC/quilt-loader) | QuiltMC | Apache-2.0 | Descargado | Cargador de mods |
| [Legacy Fabric](https://legacyfabric.net/) | Equipo de Legacy Fabric | Según el repositorio | Descargado | Fabric para las versiones anteriores a 1.14 |
| [Controlify](https://github.com/isXander/Controlify) | isXander | LGPL-3.0 | Referencia | Ideas para el mando |
| [mclo.gs](https://mclo.gs/) | Aternos | MIT (código del servicio) | Servicio en línea | Compartir un informe de error, a petición del jugador |
| [ForgeWrapper](https://github.com/ZekerZhayard/ForgeWrapper) | ZekerZhayard | MIT | Descargado | Inicio de Forge reciente |
| [SpongePowered Mixin](https://github.com/SpongePowered/Mixin) | SpongePowered | MIT | Herramienta | Compilación de nuestro aligeramiento para Fabric |

## Otros launchers de Minecraft Java para PS4

Otros tres equipos han llevado Minecraft Java a la PS4. No se incluye ninguno de sus archivos ni se reutiliza código de sus launchers; su trabajo nos dio ideas. Les damos las gracias.

| Proyecto | Autor | Licencia | Uso | Función |
|---|---|---|---|---|
| [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher) | Wondermine (CyreneLauncher) | ninguna licencia publicada | Referencia | Java reciente y Mesa en PS4; ideas: teclado abierto en los campos de texto, reanudación de descargas, envío de registros |
| [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) | joaopradott-spec | ninguna licencia publicada | Referencia | Port de TLauncher a PS4; idea: teclado abierto en los campos de texto |
| Roberix Launcher | Minu Studios | código fuente no publicado | Referencia | Launcher para PS4 basado en CyreneLauncher, solo estudiado |

## Mods usados en las pruebas

Ninguno de estos mods está incluido.

| Mod | Autor | Licencia | Función |
|---|---|---|---|
| [Entity Culling](https://github.com/tr7zw/EntityCulling) | tr7zw | tr7zw Protective License | Mediciones de rendimiento |
| [FoamFix](https://github.com/asiekierka/FoamFix) | asie (asiekierka) | ninguna licencia publicada | Mediciones de rendimiento |
| [Just Enough Items](https://github.com/mezz/JustEnoughItems) | mezz | MIT | Pruebas de mods |
| [Biomes O' Plenty](https://github.com/Glitchfiend/BiomesOPlenty) | Glitchfiend (Adubbz, Amnet, Cheeserolls, Forstride, ted80) | CC BY-NC-ND 4.0 | Pruebas de mods |
| [Distant Horizons](https://gitlab.com/distant-horizons-team/distant-horizons) | jeseibel y colaboradores | LGPL-3.0 | Pruebas de las bibliotecas de Linux de los mods |
| [Axiom](https://modrinth.com/mod/axiom) | Moulberry | Todos los derechos reservados | Pruebas de las bibliotecas de Linux de los mods |
| [Flashback](https://github.com/Moulberry/Flashback) | Moulberry | Todos los derechos reservados | Pruebas de las bibliotecas de Linux de los mods |
| [Physics Mod](https://modrinth.com/mod/physicsmod) | haubna | Todos los derechos reservados | Pruebas de las bibliotecas de Linux de los mods y de modpacks |
| [Caxton](https://gitlab.com/Kyarei/caxton) | flirora | MIT | Pruebas de las bibliotecas de Linux de los mods |

## Modpacks jugados en consola

Ninguno de estos modpacks está incluido. La licencia es la que Modrinth muestra para el paquete; cada mod conserva la suya.

| Modpack | Autor | Licencia | Función |
|---|---|---|---|
| [Fabulously Optimized](https://modrinth.com/modpack/fabulously-optimized) | El equipo de Fabulously Optimized (robotkoer y colaboradores) | BSD-3-Clause | Pruebas de compatibilidad |
| [Remarkably Optimized](https://modrinth.com/modpack/remarkably) | ThatDeeJay | MIT | Pruebas de compatibilidad |
| [THE DWELLERS](https://modrinth.com/modpack/dwellers-modpack) | Sfenel | CC BY-NC 4.0 | Pruebas de compatibilidad |
| [Vanilla Perfected](https://modrinth.com/modpack/vanilla-perfected) | demonjoeTV | MIT | Pruebas de compatibilidad |
| [Distant Horizons & Iris Shaders](https://modrinth.com/modpack/distant-horizons-iris-shaders) | Piotr_Barcz, SquireDot | Todos los derechos reservados | Pruebas de compatibilidad |

## Jugadores de prueba

Ninguno de estos proyectos está incluido.

| Proyecto | Autor | Licencia | Función |
|---|---|---|---|
| [Baritone](https://github.com/cabaletta/baritone) | cabaletta, leijurv y colaboradores | LGPL-3.0 | Desplazamientos automáticos durante las pruebas largas |
| [JARVIS-VLA](https://huggingface.co/CraftJarvis/JarvisVLA-Qwen2-VL-7B) | Muyao Li, Zihao Wang, Kaichen He, Xiaojian Ma, Yitao Liang (CraftJarvis) | MIT | Modelo que juega a Minecraft, para las pruebas |
| [Lumine 2](https://huggingface.co/LumineResearch/Lumine2) | Lumine Research | Apache-2.0 | Modelo que juega a Minecraft, para las pruebas |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | ggml-org | MIT | Ejecución de estos modelos en PC |
| [MCP (Mod Coder Pack)](https://github.com/ModCoderPack/MCPMappingsArchive) | Searge y el equipo MCP | Texto propio del proyecto | Nombres del código para compilar Baritone |

## Proyectos estudiados para la GPU de la PS4

No se ha reutilizado nada de su código.

| Proyecto | Autor | Licencia |
|---|---|---|
| [GPCS4](https://github.com/Inori/GPCS4) | Inori | GPL-3.0 |
| [ps4_gl_test](https://github.com/flatz/ps4_gl_test) | flatz | ninguna licencia publicada |
| [freegnm](https://github.com/lateleite/freegnm) | lateleite | MIT |
| [opengnm-stack](https://github.com/PS4-OpenGNM/opengnm-stack) | PS4-OpenGNM | MIT |
| [liborbis](https://github.com/orbisdev/liborbis) | orbisdev | ninguna licencia publicada |
| [SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) | OpenOrbis | Aviso de SDL (`COPYING.txt`) |
| [RetroArch](https://github.com/libretro/RetroArch) | libretro | GPL-3.0 |
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante | GPL-3.0 y LGPL-3.0 |
| [Sodium](https://github.com/CaffeineMC/sodium) | CaffeineMC (jellysquid3) | Polyform Shield 1.0.0 |

## Referencias para la interfaz

Estos proyectos y documentos inspiraron la presentación del launcher. No se reutiliza ninguna de sus imágenes ni de sus recursos.

| Referencia | Autor |
|---|---|
| [Playnite](https://playnite.link/) | Josef Nemec (licencia MIT) |
| [ES-DE](https://es-de.org/) | Equipo ES-DE |
| [Modrinth App](https://modrinth.com/app) | Modrinth |
| [Prism Launcher](https://prismlauncher.org/) | Colaboradores de Prism Launcher |
| [Launcher oficial de Minecraft](https://www.minecraft.net/) | Mojang |
| [SKLauncher](https://skmedix.pl/) | skmedix |
| [TLauncher](https://tlauncher.org/) | TLauncher |
| [GDLauncher](https://github.com/gorilla-devs/GDLauncher) | gorilla-devs |
| [Directrices de accesibilidad de Xbox](https://learn.microsoft.com/en-us/gaming/accessibility/) | Microsoft |
| [WCAG, contraste del texto](https://www.w3.org/TR/WCAG21/) | W3C |

## Minecraft y PlayStation

| Titular | Qué le pertenece | En este proyecto |
|---|---|---|
| Mojang y Microsoft | Minecraft, sus archivos y sus marcas | No incluido. La consola lo descarga de los servidores de Mojang. |
| Sony | PlayStation, PS4, DualShock y el software de sistema | Marcas citadas para designar la consola |

Este proyecto no está afiliado a ninguno de los titulares y autores citados.
