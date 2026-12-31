<div dir="rtl">

# الشكر والتقدير

شكرًا لمؤلفي المشاريع المذكورة أدناه.

يبيّن عمود «الاستخدام» كيف أفاد العمل:

- **مُضمَّن**: موجود داخل PKG.
- **مُكيَّف**: أُعيد استخدامه أو عُدِّل في شيفرتنا.
- **أداة**: استُخدم للبناء أو التجربة، ولا يُوزَّع.
- **مرجع**: دُرس أو كان مصدر إلهام، دون أخذ أي شيفرة.
- **خدمة عبر الإنترنت**: لا يُتصل بها إلا عندما يطلب اللاعب ذلك.
- **يُنزَّل**: يحصل عليه الجهاز أثناء الاستخدام، ولا يوزّعه هذا المشروع.

«لا ترخيص منشور» تعني أننا لم نجد ملف ترخيص في مستودع المشروع في 24 ديسمبر 2026. و«لم يُتحقق منه» تعني أننا لم نتمكن من التحقق. أُضيفت الأسطر الخاصة بمكتبات مودات Linux، والمودات وحزم المودات الجديدة، وجرى التحقق منها في 31 ديسمبر 2026.

نصوص تراخيص المكونات الموزَّعة موجودة في [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Java

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [OpenJDK وHotSpot](https://openjdk.org/) | Oracle ومساهمو OpenJDK | GPL-2.0 فقط، مع استثناء Classpath لبعض الأجزاء | مُضمَّن، مُكيَّف | الآلة الافتراضية والمكتبات الأصلية |
| [نقل OpenJDK إلى BSD](https://github.com/battleblow) (jdk8u، jdk17u، jdk21u، jdk25u) | battleblow ومساهمو نقل BSD | GPL-2.0، مع استثناء Classpath لبعض الأجزاء | مُضمَّن، مُكيَّف | أساس تكييفنا لـ PS4 |
| [Eclipse Temurin](https://adoptium.net/) 8، 17، 21، 25 | Eclipse Adoptium | GPL-2.0 مع استثناء Classpath | مُضمَّن، أداة | أصناف Java، و`zipfs.jar`، و`nashorn.jar`، والترجمة |
| [JamVM](https://github.com/jserv/jamvm) | Robert Lougher | GPL-2.0 أو أحدث | مُكيَّف | المحرك الأول، والمحرك الاحتياطي عند البناء |
| [jamvm-ps4](https://github.com/sleirsgoevy/jamvm-ps4) | sleirsgoevy | لا ترخيص منشور | مرجع | نقل سابق لـ JamVM إلى PS4 |

## المكتبات المضمَّنة في الحزمة

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 | مساهمو Mbed TLS | Apache-2.0 أو GPL-2.0 أو أحدث (اعتُمد بموجب GPL) | مُضمَّن | HTTPS والبصمات |
| [TweetNaCl](https://tweetnacl.cr.yp.to/) | Daniel J. Bernstein والمؤلفون المشاركون | ملكية عامة | مُضمَّن | توقيع التحديثات |
| [libwebp](https://github.com/webmproject/libwebp) | Google | BSD-3-Clause | مُضمَّن | صور المشغّل |
| [stb](https://github.com/nothings/stb) | Sean Barrett والمساهمون | ملكية عامة أو MIT | مُضمَّن | صور ودوال LWJGL |
| [zlib](https://zlib.net/) (نسخة OpenJDK) | Jean-loup Gailly، Mark Adler | zlib | مُضمَّن | فك الضغط |
| fdlibm (نسخة OpenJDK) | Sun Microsystems | ترخيص Sun الحر | مُضمَّن | العمليات الرياضية |
| المنحنيات الإهليلجية `sunec` (نسخة OpenJDK 8، مأخوذة من NSS) | Sun وMozilla والمساهمون | LGPL-2.1 أو أحدث | مُضمَّن | HTTPS من جهة Java 8 |
| [dyncall](https://dyncall.org/) (نسخة LWJGL) | Daniel Adler، Tassilo Philipp | ISC | مُضمَّن | الاستدعاءات الأصلية في LWJGL 3 |
| [musl](https://musl.libc.org/) (عبر OpenOrbis) | Rich Felker والمساهمون | MIT | مُضمَّن | مكتبة C |
| [libc++ وlibc++abi](https://libcxx.llvm.org/) (عبر OpenOrbis) | مشروع LLVM | Apache-2.0 مع استثناء LLVM | مُضمَّن | مكتبة C++ |
| [شهادات Mozilla الجذرية](https://wiki.mozilla.org/CA) | Mozilla | MPL-2.0 | مُضمَّن | التحقق من HTTPS |

## مكتبات لمودات Linux

تحتاج بعض المودات المصنوعة لـ Linux إلى هذه المكتبات. وهي موجودة في `atelier-ps4.pkg`. أما `atelier-ps4-leger.pkg` فينزّلها من «Releases» في هذا المستودع، فقط عندما يحتاجها مود. الملفات غير معدَّلة.

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [libstdc++ وlibgcc](https://gcc.gnu.org/) (GCC) | Free Software Foundation ومساهمو GCC | GPL-3.0 مع GCC Runtime Library Exception | مُضمَّن | مكتبات التشغيل لـ C++ وGCC |
| [Eclipse Temurin](https://adoptium.net/) 17 و21 و25: `libawt`، `libawt_headless`، `libfontmanager`، `libfreetype`، `libinstrument`، `libjli` | Eclipse Adoptium ومساهمو OpenJDK | GPL-2.0 مع استثناء Classpath | مُضمَّن | رسم النص ووكلاء Java لبعض المودات |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) (داخل `libfontmanager`) | مؤلفو HarfBuzz | «Old MIT» | مُضمَّن | تشكيل النص |
| [FreeType](https://freetype.org/) (`libfreetype`) | David Turner وRobert Wilhelm وWerner Lemberg والمساهمون | ترخيص FreeType أو GPL-2.0 | مُضمَّن | رسم الخطوط |

## أدوات النوع التجريبي، غير الموجودة في الحزمة المنشورة

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [wolfSSL](https://github.com/wolfSSL/wolfssl) | wolfSSL Inc. | GPL-3.0 أو أحدث | تجارب | HTTPS والتشفير |
| [wolfSSH](https://github.com/wolfSSL/wolfssh) | wolfSSL Inc. | GPL-3.0 أو أحدث | تجارب | وصول SSH للتطوير |

## اللعبة وLWJGL والرسوميات

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [LWJGL 2](https://github.com/LWJGL/lwjgl) | مشروع LWJGL | BSD-3-Clause | مُضمَّن، مُكيَّف | `lwjgl-ps4.jar`: الإصدار 2.9.4 مع أصنافنا الخاصة بـ PS4 |
| [LWJGL 3](https://github.com/LWJGL/lwjgl3) | مشروع LWJGL | BSD-3-Clause | مُضمَّن، مُكيَّف | الارتباطات الأصلية وملفات jar 3.2.2 المصحَّحة |
| [Mesa](https://www.mesa3d.org/) | مشروع Mesa | MIT في معظمه | مُضمَّن | برنامج تشغيل OpenGL المسمى radeonsi؛ وتُستخدم سجلاته أيضًا مرجعًا |
| [mesa-ps4](https://github.com/orbis-ports/mesa-ps4) | orbis-ports والمساهمون | MIT في معظمه (Mesa) | مُضمَّن | نقل Mesa إلى PS4 |
| [mesa-orbis](https://github.com/CyreneLauncher/mesa-orbis) | CyreneLauncher | MIT في معظمه (Mesa) | مُضمَّن | نسخة النقل المستخدمة في البناء |
| [orbis-compat](https://github.com/orbis-ports/orbis-compat) | Mikołaj Mikołajczyk | MIT، وملف ترويسة واحد بترخيص BSD-3-Clause | مُضمَّن | التوافق مع النظام من أجل Mesa |
| [orbis-porting-kit](https://github.com/orbis-ports/orbis-porting-kit) | Mikołaj Mikołajczyk | MIT، ونص برمجي للربط بترخيص GPL-3.0 | أداة | إعداد ترجمة Mesa |
| [توثيق معالج الرسوم من AMD](https://gpuopen.com/) | AMD | لم يُتحقق منه | مرجع | سجلات الشريحة وتعليماتها (GCN) |

## الخطوط

| الخط | المؤلف | الترخيص | الاستخدام |
|---|---|---|---|
| [Source Sans Pro](https://github.com/adobe-fonts/source-sans) Semibold | Adobe (Paul D. Hunt) | SIL OFL 1.1 | مُضمَّن (نص المشغّل) |
| [Noto Sans Arabic وNoto Sans CJK](https://github.com/notofonts) | Google وAdobe | SIL OFL 1.1 | مُضمَّنان (النصوص العربية والصينية واليابانية والكورية في المشغّل) |
| [DejaVu Sans Mono](https://dejavu-fonts.github.io/) | فريق DejaVu، انطلاقًا من Bitstream Vera | ترخيص Bitstream Vera وDejaVu | مُضمَّن (شاشة التطوير) |
| [DejaVu Sans](https://dejavu-fonts.github.io/) | فريق DejaVu، انطلاقًا من Bitstream Vera | ترخيص Bitstream Vera وDejaVu | مُضمَّن (رسم النص في بعض المودات) |

## PS4: الأدوات والبرامج المنزلية

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis | GPL-3.0 | مُضمَّن (الوحدتان الفارغتان `libc.prx` و`libSceFios2.prx`)، أداة | حزمة التطوير SDK والربط |
| [right.sprx](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/src/modules/right) | IDC، ضمن OpenOrbis | GPL-3.0 (مستودع OpenOrbis) | مُضمَّن | شاشة معلومات التطبيق |
| [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg) (`PkgTool`، عبر OpenOrbis) | maxton | LGPL-3.0 | أداة | إنشاء PKG |
| [GoldHEN](https://github.com/GoldHEN/GoldHEN) | SiSTRo | لا ترخيص منشور | مطلوب على الجهاز | البرامج المنزلية وتثبيت PKG |
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) | GoldHEN | MIT | مرجع | دراسة الإضافات |
| [GoldHEN Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) | GoldHEN | GPL-3.0 | مرجع | دراسة الإضافات |
| [henloader_lp](https://github.com/GoldHEN/henloader_lp) | Andy Nguyen، Gezine، 15432 | MIT | مرجع | دراسة |
| [ps4debug](https://github.com/GoldHEN/ps4debug) | GoldHEN | لا ترخيص منشور | مرجع | دراسة |
| [VCFG](https://github.com/Melnikoff07/vcfg) | Melnikoff07 والمساهمون | MIT | مُكيَّف (المبدأ) | إدارة ملف الإضافات من أجل GnmScale، كما ظهرت في مشغّله |
| GnmScale | مطوّره (الاسم غير مؤكد) | لم يُتحقق منه | غير مضمَّن | إضافة مستقلة يثبّتها المستخدم |
| [PS4 Developer wiki](https://www.psdevwiki.com/ps4/) | مساهمو الويكي | لم يُتحقق منه | مرجع | توثيق العتاد والنظام |

## المحاكي وأدوات البناء

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | فريق shadPS4 | GPL-2.0 | أداة، مرجع | التجارب، ومرجع لمعالج الرسوم والفيديو |
| [LLVM, Clang, LLD](https://llvm.org/) | مشروع LLVM | Apache-2.0 مع استثناء LLVM | أداة | ترجمة برامج التظليل وتجميعها |
| [Meson](https://mesonbuild.com/) و[Ninja](https://ninja-build.org/) | مساهموهما | Apache-2.0 | أداة | بناء Mesa |
| [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) | مساهمو ZXing-C++ | Apache-2.0 | أداة | قراءة رموز QR أثناء التجارب |
| [OpenSSL](https://www.openssl.org/) 1.0 | مشروع OpenSSL | ترخيص OpenSSL وSSLeay | أداة | يتطلبه `PkgTool` |

## المشغّل والمودات والخدمات

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) | مساهمو Prism Launcher | GPL-3.0 | مرجع | تنسيق النسخ |
| [بيانات Prism الوصفية](https://meta.prismlauncher.org/) | Prism Launcher | لا ترخيص منشور | يُنزَّل | فهرس الإصدارات والمحملات |
| [HMCL](https://github.com/HMCL-dev/HMCL) | HMCL-dev | GPL-3.0 | مرجع | دراسة مشغّل آخر |
| [Modrinth](https://modrinth.com/) و[API](https://docs.modrinth.com/api/) الخاصة به | Modrinth | بحسب كل مود ومكوّن | يُنزَّل | البحث عن المودات وحزم المودات وتثبيتها |
| [CurseForge](https://www.curseforge.com/) | Overwolf | خدمة محتكرة | مرجع | للاستلهام فقط، غير مدعوم |
| [Forge](https://github.com/MinecraftForge/MinecraftForge) | فريق Minecraft Forge | LGPL-2.1 | يُنزَّل | محمّل مودات |
| [NeoForge](https://github.com/neoforged/NeoForge) | NeoForged | LGPL-2.1 | يُنزَّل | محمّل مودات |
| [Fabric](https://github.com/FabricMC/fabric-loader) | FabricMC | Apache-2.0 | يُنزَّل | محمّل مودات |
| [Quilt](https://github.com/QuiltMC/quilt-loader) | QuiltMC | Apache-2.0 | يُنزَّل | محمّل مودات |
| [Legacy Fabric](https://legacyfabric.net/) | فريق Legacy Fabric | بحسب المستودع | يُنزَّل | Fabric للإصدارات السابقة لـ 1.14 |
| [Controlify](https://github.com/isXander/Controlify) | isXander | LGPL-3.0 | مرجع | أفكار لوحدة التحكم |
| [mclo.gs](https://mclo.gs/) | Aternos | MIT (شيفرة الخدمة) | خدمة عبر الإنترنت | مشاركة تقرير تعطل بطلب من اللاعب |
| [ForgeWrapper](https://github.com/ZekerZhayard/ForgeWrapper) | ZekerZhayard | MIT | يُنزَّل | تشغيل إصدارات Forge الحديثة |
| [SpongePowered Mixin](https://github.com/SpongePowered/Mixin) | SpongePowered | MIT | أداة | ترجمة تخفيفنا الخاص بـ Fabric |

## مشغّلات Minecraft Java أخرى على PS4

نقلت ثلاثة فرق أخرى لعبة Minecraft Java إلى PS4. لم يُضمَّن أي ملف من ملفاتهم ولم تُؤخذ أي شيفرة من مشغّلاتهم؛ لكن عملهم منحنا أفكارًا. ونحن نشكرهم.

| المشروع | المؤلف | الترخيص | الاستخدام | الدور |
|---|---|---|---|---|
| [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher) | Wondermine (CyreneLauncher) | لا ترخيص منشور | مرجع | إصدارات Java الحديثة وMesa على PS4؛ أفكار: لوحة مفاتيح تفتح على حقول النص، استئناف التنزيلات، مشاركة السجلات |
| [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) | joaopradott-spec | لا ترخيص منشور | مرجع | نقل TLauncher إلى PS4؛ فكرة: لوحة مفاتيح تفتح على حقول النص |
| Roberix Launcher | Minu Studios | الشيفرة المصدرية غير منشورة | مرجع | مشغّل لـ PS4 مبني على CyreneLauncher، دُرس فقط |

## المودات المستخدمة في التجارب

لم يُضمَّن أي من هذه المودات.

| المود | المؤلف | الترخيص | الدور |
|---|---|---|---|
| [Entity Culling](https://github.com/tr7zw/EntityCulling) | tr7zw | tr7zw Protective License | قياسات الأداء |
| [FoamFix](https://github.com/asiekierka/FoamFix) | asie (asiekierka) | لا ترخيص منشور | قياسات الأداء |
| [Just Enough Items](https://github.com/mezz/JustEnoughItems) | mezz | MIT | تجارب المودات |
| [Biomes O' Plenty](https://github.com/Glitchfiend/BiomesOPlenty) | Glitchfiend (Adubbz، Amnet، Cheeserolls، Forstride، ted80) | CC BY-NC-ND 4.0 | تجارب المودات |
| [Distant Horizons](https://gitlab.com/distant-horizons-team/distant-horizons) | jeseibel والمساهمون | LGPL-3.0 | تجربة مكتبات Linux في المودات |
| [Axiom](https://modrinth.com/mod/axiom) | Moulberry | جميع الحقوق محفوظة | تجربة مكتبات Linux في المودات |
| [Flashback](https://github.com/Moulberry/Flashback) | Moulberry | جميع الحقوق محفوظة | تجربة مكتبات Linux في المودات |
| [Physics Mod](https://modrinth.com/mod/physicsmod) | haubna | جميع الحقوق محفوظة | تجربة مكتبات Linux في المودات وحزم المودات |
| [Caxton](https://gitlab.com/Kyarei/caxton) | flirora | MIT | تجربة مكتبات Linux في المودات |

## حزم المودات التي لُعبت على الجهاز

لا تتضمن الحزمة أيًا من حزم المودات هذه. الترخيص المذكور هو ما يعرضه Modrinth للحزمة، ولكل مود ترخيصه الخاص.

| حزمة المودات | المؤلف | الترخيص | الدور |
|---|---|---|---|
| [Fabulously Optimized](https://modrinth.com/modpack/fabulously-optimized) | فريق Fabulously Optimized (robotkoer والمساهمون) | BSD-3-Clause | تجارب التوافق |
| [Remarkably Optimized](https://modrinth.com/modpack/remarkably) | ThatDeeJay | MIT | تجارب التوافق |
| [THE DWELLERS](https://modrinth.com/modpack/dwellers-modpack) | Sfenel | CC BY-NC 4.0 | تجارب التوافق |
| [Vanilla Perfected](https://modrinth.com/modpack/vanilla-perfected) | demonjoeTV | MIT | تجارب التوافق |
| [Distant Horizons & Iris Shaders](https://modrinth.com/modpack/distant-horizons-iris-shaders) | Piotr_Barcz, SquireDot | جميع الحقوق محفوظة | تجارب التوافق |

## اللاعبون التجريبيون

لم يُضمَّن أي من هذه المشاريع.

| المشروع | المؤلف | الترخيص | الدور |
|---|---|---|---|
| [Baritone](https://github.com/cabaletta/baritone) | cabaletta وleijurv والمساهمون | LGPL-3.0 | التنقل الآلي أثناء التجارب الطويلة |
| [JARVIS-VLA](https://huggingface.co/CraftJarvis/JarvisVLA-Qwen2-VL-7B) | Muyao Li، Zihao Wang، Kaichen He، Xiaojian Ma، Yitao Liang (CraftJarvis) | MIT | نموذج يلعب Minecraft، للتجارب |
| [Lumine 2](https://huggingface.co/LumineResearch/Lumine2) | Lumine Research | Apache-2.0 | نموذج يلعب Minecraft، للتجارب |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | ggml-org | MIT | تشغيل هذه النماذج على الحاسوب |
| [MCP (Mod Coder Pack)](https://github.com/ModCoderPack/MCPMappingsArchive) | Searge وفريق MCP | نص خاص بالمشروع | أسماء الشيفرة لترجمة Baritone |

## مشاريع دُرست من أجل معالج رسوم PS4

لم تُؤخذ منها أي شيفرة.

| المشروع | المؤلف | الترخيص |
|---|---|---|
| [GPCS4](https://github.com/Inori/GPCS4) | Inori | GPL-3.0 |
| [ps4_gl_test](https://github.com/flatz/ps4_gl_test) | flatz | لا ترخيص منشور |
| [freegnm](https://github.com/lateleite/freegnm) | lateleite | MIT |
| [opengnm-stack](https://github.com/PS4-OpenGNM/opengnm-stack) | PS4-OpenGNM | MIT |
| [liborbis](https://github.com/orbisdev/liborbis) | orbisdev | لا ترخيص منشور |
| [SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) | OpenOrbis | إشعار SDL (`COPYING.txt`) |
| [RetroArch](https://github.com/libretro/RetroArch) | libretro | GPL-3.0 |
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante | GPL-3.0 وLGPL-3.0 |
| [Sodium](https://github.com/CaffeineMC/sodium) | CaffeineMC (jellysquid3) | Polyform Shield 1.0.0 |

## مراجع الواجهة

ألهمت هذه المشاريع والوثائق طريقة عرض المشغّل. ولم يُؤخذ أي من صورها أو مواردها.

| المرجع | المؤلف |
|---|---|
| [Playnite](https://playnite.link/) | Josef Nemec (ترخيص MIT) |
| [ES-DE](https://es-de.org/) | فريق ES-DE |
| [Modrinth App](https://modrinth.com/app) | Modrinth |
| [Prism Launcher](https://prismlauncher.org/) | مساهمو Prism Launcher |
| [مشغّل Minecraft الرسمي](https://www.minecraft.net/) | Mojang |
| [SKLauncher](https://skmedix.pl/) | skmedix |
| [TLauncher](https://tlauncher.org/) | TLauncher |
| [GDLauncher](https://github.com/gorilla-devs/GDLauncher) | gorilla-devs |
| [إرشادات Xbox لإمكانية الوصول](https://learn.microsoft.com/en-us/gaming/accessibility/) | Microsoft |
| [WCAG، تباين النص](https://www.w3.org/TR/WCAG21/) | W3C |

## Minecraft وPlayStation

| صاحب الحقوق | ما يملكه | في هذا المشروع |
|---|---|---|
| Mojang وMicrosoft | Minecraft وملفاته وعلاماته التجارية | غير مضمَّنة. ينزّلها الجهاز من خوادم Mojang. |
| Sony | PlayStation وPS4 وDualShock وبرامج النظام | علامات تجارية ذُكرت للإشارة إلى الجهاز |

هذا المشروع غير تابع لأي من أصحاب الحقوق والمؤلفين المذكورين.

</div>
