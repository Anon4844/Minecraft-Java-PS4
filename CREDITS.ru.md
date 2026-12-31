# Благодарности

Спасибо авторам перечисленных ниже проектов.

Столбец «Использование» показывает, как пригодилась их работа:

- **Встроено**: входит в PKG.
- **Адаптировано**: взято или изменено в нашем коде.
- **Инструмент**: использовалось для сборки или проверок, не распространяется.
- **Справочник**: изучено или послужило источником идей, код не заимствовался.
- **Онлайн-сервис**: обращение только по просьбе игрока.
- **Скачивается**: консоль получает это во время работы, этим проектом не распространяется.

«Лицензия не опубликована» означает, что 24 декабря 2026 года мы не нашли файла лицензии в репозитории проекта. «Не проверена» означает, что мы не смогли это проверить. Строки о библиотеках для модов Linux, а также новые моды и модпаки добавлены и проверены 31 декабря 2026 года.

Тексты лицензий распространяемых компонентов находятся в [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Java

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [OpenJDK и HotSpot](https://openjdk.org/) | Oracle и участники OpenJDK | только GPL-2.0, с исключением Classpath для некоторых частей | Встроено, адаптировано | Виртуальная машина и нативные библиотеки |
| [Порт OpenJDK для BSD](https://github.com/battleblow) (jdk8u, jdk17u, jdk21u, jdk25u) | battleblow и участники порта для BSD | GPL-2.0, с исключением Classpath для некоторых частей | Встроено, адаптировано | Основа нашей адаптации для PS4 |
| [Eclipse Temurin](https://adoptium.net/) 8, 17, 21, 25 | Eclipse Adoptium | GPL-2.0 с исключением Classpath | Встроено, инструмент | Классы Java, `zipfs.jar`, `nashorn.jar`, компиляция |
| [JamVM](https://github.com/jserv/jamvm) | Robert Lougher | GPL-2.0 или более поздняя | Адаптировано | Первый движок и запасной движок при сборке |
| [jamvm-ps4](https://github.com/sleirsgoevy/jamvm-ps4) | sleirsgoevy | лицензия не опубликована | Справочник | Более ранний порт JamVM на PS4 |

## Библиотеки, включённые в пакет

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 | Участники Mbed TLS | Apache-2.0 или GPL-2.0 или более поздняя (взята под GPL) | Встроено | HTTPS и хеш-суммы |
| [TweetNaCl](https://tweetnacl.cr.yp.to/) | Daniel J. Bernstein и соавторы | Общественное достояние | Встроено | Подпись обновлений |
| [libwebp](https://github.com/webmproject/libwebp) | Google | BSD-3-Clause | Встроено | Изображения лаунчера |
| [stb](https://github.com/nothings/stb) | Sean Barrett и участники | Общественное достояние или MIT | Встроено | Изображения и функции LWJGL |
| [zlib](https://zlib.net/) (копия из OpenJDK) | Jean-loup Gailly, Mark Adler | zlib | Встроено | Распаковка |
| fdlibm (копия из OpenJDK) | Sun Microsystems | Свободная лицензия Sun | Встроено | Математические вычисления |
| Эллиптические кривые `sunec` (копия из OpenJDK 8, происходит из NSS) | Sun, Mozilla и участники | LGPL-2.1 или более поздняя | Встроено | HTTPS на стороне Java 8 |
| [dyncall](https://dyncall.org/) (копия из LWJGL) | Daniel Adler, Tassilo Philipp | ISC | Встроено | Нативные вызовы LWJGL 3 |
| [musl](https://musl.libc.org/) (через OpenOrbis) | Rich Felker и участники | MIT | Встроено | Библиотека C |
| [libc++ и libc++abi](https://libcxx.llvm.org/) (через OpenOrbis) | Проект LLVM | Apache-2.0 с исключением LLVM | Встроено | Библиотека C++ |
| [Корневые сертификаты Mozilla](https://wiki.mozilla.org/CA) | Mozilla | MPL-2.0 | Встроено | Проверка HTTPS |

## Библиотеки для модов Linux

Некоторым модам, сделанным для Linux, нужны эти библиотеки. Они есть в `atelier-ps4.pkg`. `atelier-ps4-leger.pkg` скачивает их из раздела «Releases» этого репозитория, только когда они нужны моду. Файлы не изменены.

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [libstdc++ и libgcc](https://gcc.gnu.org/) (GCC) | Free Software Foundation и участники GCC | GPL-3.0 с GCC Runtime Library Exception | Встроено | Библиотеки времени выполнения C++ и GCC |
| [Eclipse Temurin](https://adoptium.net/) 17, 21, 25: `libawt`, `libawt_headless`, `libfontmanager`, `libfreetype`, `libinstrument`, `libjli` | Eclipse Adoptium и участники OpenJDK | GPL-2.0 с исключением Classpath | Встроено | Отрисовка текста и агенты Java для некоторых модов |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) (внутри `libfontmanager`) | Авторы HarfBuzz | «Old MIT» | Встроено | Формирование текста |
| [FreeType](https://freetype.org/) (`libfreetype`) | David Turner, Robert Wilhelm, Werner Lemberg и участники | Лицензия FreeType или GPL-2.0 | Встроено | Отрисовка шрифтов |

## Инструменты тестового варианта, отсутствующие в опубликованном пакете

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [wolfSSL](https://github.com/wolfSSL/wolfssl) | wolfSSL Inc. | GPL-3.0 или более поздняя | Проверки | HTTPS и шифрование |
| [wolfSSH](https://github.com/wolfSSL/wolfssh) | wolfSSL Inc. | GPL-3.0 или более поздняя | Проверки | SSH-доступ для разработки |

## Игра, LWJGL и графика

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [LWJGL 2](https://github.com/LWJGL/lwjgl) | Проект LWJGL | BSD-3-Clause | Встроено, адаптировано | `lwjgl-ps4.jar`: 2.9.4 с нашими классами для PS4 |
| [LWJGL 3](https://github.com/LWJGL/lwjgl3) | Проект LWJGL | BSD-3-Clause | Встроено, адаптировано | Нативные привязки и исправленные jar 3.2.2 |
| [Mesa](https://www.mesa3d.org/) | Проект Mesa | в основном MIT | Встроено | Драйвер OpenGL radeonsi; его регистры служат также справочником |
| [mesa-ps4](https://github.com/orbis-ports/mesa-ps4) | orbis-ports и участники | в основном MIT (Mesa) | Встроено | Порт Mesa на PS4 |
| [mesa-orbis](https://github.com/CyreneLauncher/mesa-orbis) | CyreneLauncher | в основном MIT (Mesa) | Встроено | Копия порта, используемая для сборки |
| [orbis-compat](https://github.com/orbis-ports/orbis-compat) | Mikołaj Mikołajczyk | MIT, один заголовочный файл BSD-3-Clause | Встроено | Системная совместимость для Mesa |
| [orbis-porting-kit](https://github.com/orbis-ports/orbis-porting-kit) | Mikołaj Mikołajczyk | MIT, один скрипт компоновки GPL-3.0 | Инструмент | Конфигурация сборки Mesa |
| [Документация AMD по GPU](https://gpuopen.com/) | AMD | не проверена | Справочник | Регистры и инструкции чипа (GCN) |

## Шрифты

| Шрифт | Автор | Лицензия | Использование |
|---|---|---|---|
| [Source Sans Pro](https://github.com/adobe-fonts/source-sans) Semibold | Adobe (Paul D. Hunt) | SIL OFL 1.1 | Встроен (текст лаунчера) |
| [Noto Sans Arabic и Noto Sans CJK](https://github.com/notofonts) | Google и Adobe | SIL OFL 1.1 | Встроены (арабский, китайский, японский и корейский тексты лаунчера) |
| [DejaVu Sans Mono](https://dejavu-fonts.github.io/) | Команда DejaVu, на основе Bitstream Vera | Лицензия Bitstream Vera и DejaVu | Встроен (экран разработки) |
| [DejaVu Sans](https://dejavu-fonts.github.io/) | Команда DejaVu, на основе Bitstream Vera | Лицензия Bitstream Vera и DejaVu | Встроен (отрисовка текста некоторых модов) |

## PS4: инструменты и homebrew

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis | GPL-3.0 | Встроено (пустые модули `libc.prx` и `libSceFios2.prx`), инструмент | SDK и компоновка |
| [right.sprx](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/src/modules/right) | IDC, в составе OpenOrbis | GPL-3.0 (репозиторий OpenOrbis) | Встроено | Экран информации о приложении |
| [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg) (`PkgTool`, через OpenOrbis) | maxton | LGPL-3.0 | Инструмент | Создание PKG |
| [GoldHEN](https://github.com/GoldHEN/GoldHEN) | SiSTRo | лицензия не опубликована | Требуется на консоли | Homebrew и установка PKG |
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) | GoldHEN | MIT | Справочник | Изучение плагинов |
| [GoldHEN Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) | GoldHEN | GPL-3.0 | Справочник | Изучение плагинов |
| [henloader_lp](https://github.com/GoldHEN/henloader_lp) | Andy Nguyen, Gezine, 15432 | MIT | Справочник | Изучение |
| [ps4debug](https://github.com/GoldHEN/ps4debug) | GoldHEN | лицензия не опубликована | Справочник | Изучение |
| [VCFG](https://github.com/Melnikoff07/vcfg) | Melnikoff07 и участники | MIT | Адаптировано (принцип) | Управление файлом плагинов для GnmScale, увиденное в его лаунчере |
| GnmScale | его разработчик (имя не подтверждено) | не проверена | Не включён | Независимый плагин, устанавливается пользователем |
| [PS4 Developer wiki](https://www.psdevwiki.com/ps4/) | Участники вики | не проверена | Справочник | Документация по оборудованию и системе |

## Эмулятор и инструменты сборки

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | Команда shadPS4 | GPL-2.0 | Инструмент, справочник | Проверки и справочник по GPU и видео |
| [LLVM, Clang, LLD](https://llvm.org/) | Проект LLVM | Apache-2.0 с исключением LLVM | Инструмент | Компиляция и ассемблирование шейдеров |
| [Meson](https://mesonbuild.com/) и [Ninja](https://ninja-build.org/) | Их участники | Apache-2.0 | Инструмент | Сборка Mesa |
| [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) | Участники ZXing-C++ | Apache-2.0 | Инструмент | Считывание QR-кодов при проверках |
| [OpenSSL](https://www.openssl.org/) 1.0 | Проект OpenSSL | Лицензия OpenSSL и SSLeay | Инструмент | Требуется для `PkgTool` |

## Лаунчер, моды и сервисы

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) | Участники Prism Launcher | GPL-3.0 | Справочник | Формат сборок |
| [Метаданные Prism](https://meta.prismlauncher.org/) | Prism Launcher | лицензия не опубликована | Скачивается | Каталог версий и загрузчиков |
| [HMCL](https://github.com/HMCL-dev/HMCL) | HMCL-dev | GPL-3.0 | Справочник | Изучение другого лаунчера |
| [Modrinth](https://modrinth.com/) и его [API](https://docs.modrinth.com/api/) | Modrinth | Зависит от каждого мода и компонента | Скачивается | Поиск и установка модов и модпаков |
| [CurseForge](https://www.curseforge.com/) | Overwolf | Проприетарный сервис | Справочник | Только источник идей, не поддерживается |
| [Forge](https://github.com/MinecraftForge/MinecraftForge) | Команда Minecraft Forge | LGPL-2.1 | Скачивается | Загрузчик модов |
| [NeoForge](https://github.com/neoforged/NeoForge) | NeoForged | LGPL-2.1 | Скачивается | Загрузчик модов |
| [Fabric](https://github.com/FabricMC/fabric-loader) | FabricMC | Apache-2.0 | Скачивается | Загрузчик модов |
| [Quilt](https://github.com/QuiltMC/quilt-loader) | QuiltMC | Apache-2.0 | Скачивается | Загрузчик модов |
| [Legacy Fabric](https://legacyfabric.net/) | Команда Legacy Fabric | Зависит от репозитория | Скачивается | Fabric для версий до 1.14 |
| [Controlify](https://github.com/isXander/Controlify) | isXander | LGPL-3.0 | Справочник | Идеи для геймпада |
| [mclo.gs](https://mclo.gs/) | Aternos | MIT (код сервиса) | Онлайн-сервис | Отправка отчёта о вылете по просьбе игрока |
| [ForgeWrapper](https://github.com/ZekerZhayard/ForgeWrapper) | ZekerZhayard | MIT | Скачивается | Запуск новых версий Forge |
| [SpongePowered Mixin](https://github.com/SpongePowered/Mixin) | SpongePowered | MIT | Инструмент | Компиляция нашего облегчения для Fabric |

## Другие лаунчеры Minecraft Java для PS4

Ещё три команды перенесли Minecraft Java на PS4. Ни один из их файлов не включён, и код их лаунчеров не заимствован; их работа подала нам идеи. Мы их благодарим.

| Проект | Автор | Лицензия | Использование | Роль |
|---|---|---|---|---|
| [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher) | Wondermine (CyreneLauncher) | лицензия не опубликована | Справочник | Новые версии Java и Mesa на PS4; идеи: клавиатура, открывающаяся на текстовых полях, продолжение загрузок, отправка журналов |
| [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) | joaopradott-spec | лицензия не опубликована | Справочник | Порт TLauncher на PS4; идея: клавиатура, открывающаяся на текстовых полях |
| Roberix Launcher | Minu Studios | исходный код не опубликован | Справочник | Лаунчер для PS4 на основе CyreneLauncher, только изучен |

## Моды, использованные при проверках

Ни один из этих модов не включён.

| Мод | Автор | Лицензия | Роль |
|---|---|---|---|
| [Entity Culling](https://github.com/tr7zw/EntityCulling) | tr7zw | tr7zw Protective License | Замеры производительности |
| [FoamFix](https://github.com/asiekierka/FoamFix) | asie (asiekierka) | лицензия не опубликована | Замеры производительности |
| [Just Enough Items](https://github.com/mezz/JustEnoughItems) | mezz | MIT | Проверки модов |
| [Biomes O' Plenty](https://github.com/Glitchfiend/BiomesOPlenty) | Glitchfiend (Adubbz, Amnet, Cheeserolls, Forstride, ted80) | CC BY-NC-ND 4.0 | Проверки модов |
| [Distant Horizons](https://gitlab.com/distant-horizons-team/distant-horizons) | jeseibel и участники | LGPL-3.0 | Проверка библиотек Linux из модов |
| [Axiom](https://modrinth.com/mod/axiom) | Moulberry | Все права защищены | Проверка библиотек Linux из модов |
| [Flashback](https://github.com/Moulberry/Flashback) | Moulberry | Все права защищены | Проверка библиотек Linux из модов |
| [Physics Mod](https://modrinth.com/mod/physicsmod) | haubna | Все права защищены | Проверка библиотек Linux из модов и модпаков |
| [Caxton](https://gitlab.com/Kyarei/caxton) | flirora | MIT | Проверка библиотек Linux из модов |

## Модпаки, в которые играли на консоли

Ни один из этих модпаков не входит в пакет. Указана лицензия, которую Modrinth показывает для модпака; у каждого мода остаётся своя.

| Модпак | Автор | Лицензия | Роль |
|---|---|---|---|
| [Fabulously Optimized](https://modrinth.com/modpack/fabulously-optimized) | Команда Fabulously Optimized (robotkoer и участники) | BSD-3-Clause | Проверки совместимости |
| [Remarkably Optimized](https://modrinth.com/modpack/remarkably) | ThatDeeJay | MIT | Проверки совместимости |
| [THE DWELLERS](https://modrinth.com/modpack/dwellers-modpack) | Sfenel | CC BY-NC 4.0 | Проверки совместимости |
| [Vanilla Perfected](https://modrinth.com/modpack/vanilla-perfected) | demonjoeTV | MIT | Проверки совместимости |
| [Distant Horizons & Iris Shaders](https://modrinth.com/modpack/distant-horizons-iris-shaders) | Piotr_Barcz, SquireDot | Все права защищены | Проверки совместимости |

## Игроки для проверок

Ни один из этих проектов не включён.

| Проект | Автор | Лицензия | Роль |
|---|---|---|---|
| [Baritone](https://github.com/cabaletta/baritone) | cabaletta, leijurv и участники | LGPL-3.0 | Автоматические перемещения во время долгих проверок |
| [JARVIS-VLA](https://huggingface.co/CraftJarvis/JarvisVLA-Qwen2-VL-7B) | Muyao Li, Zihao Wang, Kaichen He, Xiaojian Ma, Yitao Liang (CraftJarvis) | MIT | Модель, играющая в Minecraft, для проверок |
| [Lumine 2](https://huggingface.co/LumineResearch/Lumine2) | Lumine Research | Apache-2.0 | Модель, играющая в Minecraft, для проверок |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | ggml-org | MIT | Запуск этих моделей на ПК |
| [MCP (Mod Coder Pack)](https://github.com/ModCoderPack/MCPMappingsArchive) | Searge и команда MCP | Собственный текст проекта | Имена в коде для сборки Baritone |

## Проекты, изученные ради GPU PS4

Код из них не заимствовался.

| Проект | Автор | Лицензия |
|---|---|---|
| [GPCS4](https://github.com/Inori/GPCS4) | Inori | GPL-3.0 |
| [ps4_gl_test](https://github.com/flatz/ps4_gl_test) | flatz | лицензия не опубликована |
| [freegnm](https://github.com/lateleite/freegnm) | lateleite | MIT |
| [opengnm-stack](https://github.com/PS4-OpenGNM/opengnm-stack) | PS4-OpenGNM | MIT |
| [liborbis](https://github.com/orbisdev/liborbis) | orbisdev | лицензия не опубликована |
| [SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) | OpenOrbis | Уведомление SDL (`COPYING.txt`) |
| [RetroArch](https://github.com/libretro/RetroArch) | libretro | GPL-3.0 |
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante | GPL-3.0 и LGPL-3.0 |
| [Sodium](https://github.com/CaffeineMC/sodium) | CaffeineMC (jellysquid3) | Polyform Shield 1.0.0 |

## Ориентиры для интерфейса

Эти проекты и документы вдохновили оформление лаунчера. Их изображения и ресурсы не заимствованы.

| Ориентир | Автор |
|---|---|
| [Playnite](https://playnite.link/) | Josef Nemec (лицензия MIT) |
| [ES-DE](https://es-de.org/) | Команда ES-DE |
| [Modrinth App](https://modrinth.com/app) | Modrinth |
| [Prism Launcher](https://prismlauncher.org/) | Участники Prism Launcher |
| [Официальный лаунчер Minecraft](https://www.minecraft.net/) | Mojang |
| [SKLauncher](https://skmedix.pl/) | skmedix |
| [TLauncher](https://tlauncher.org/) | TLauncher |
| [GDLauncher](https://github.com/gorilla-devs/GDLauncher) | gorilla-devs |
| [Рекомендации Xbox по доступности](https://learn.microsoft.com/en-us/gaming/accessibility/) | Microsoft |
| [WCAG, контраст текста](https://www.w3.org/TR/WCAG21/) | W3C |

## Minecraft и PlayStation

| Правообладатель | Что ему принадлежит | В этом проекте |
|---|---|---|
| Mojang и Microsoft | Minecraft, его файлы и товарные знаки | Не включены. Консоль скачивает их с серверов Mojang. |
| Sony | PlayStation, PS4, DualShock и системное ПО | Товарные знаки упомянуты для обозначения консоли |

Этот проект не связан ни с одним из упомянутых правообладателей и авторов.
