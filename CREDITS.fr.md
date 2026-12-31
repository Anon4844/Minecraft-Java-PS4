# Crédits

Merci aux auteurs des projets ci-dessous.

La colonne « Usage » indique comment le travail a servi :

- **Embarqué** : présent dans le PKG.
- **Adapté** : repris ou modifié dans notre code.
- **Outil** : utilisé pour compiler ou tester, non distribué.
- **Référence** : étudié ou source d'inspiration, sans code repris.
- **Service en ligne** : contacté seulement quand le joueur le demande.
- **Téléchargé** : obtenu par la console à l'utilisation, non distribué par ce projet.

« Aucune licence publiée » signifie que nous n'avons pas trouvé de fichier de licence dans le dépôt du projet le 24 décembre 2026. « Non vérifiée » signifie que nous n'avons pas pu la contrôler. Les lignes sur les bibliothèques des mods Linux, et les nouveaux mods et modpacks, ont été ajoutées et vérifiées le 31 décembre 2026.

Les textes des licences des composants distribués sont dans [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Java

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [OpenJDK et HotSpot](https://openjdk.org/) | Oracle et les contributeurs d'OpenJDK | GPL-2.0 seulement, avec exception Classpath pour certaines parties | Embarqué, adapté | Machine virtuelle et bibliothèques natives |
| [Portage BSD d'OpenJDK](https://github.com/battleblow) (jdk8u, jdk17u, jdk21u, jdk25u) | battleblow et les contributeurs du portage BSD | GPL-2.0, avec exception Classpath pour certaines parties | Embarqué, adapté | Base de notre adaptation PS4 |
| [Eclipse Temurin](https://adoptium.net/) 8, 17, 21, 25 | Eclipse Adoptium | GPL-2.0 avec exception Classpath | Embarqué, outil | Classes Java, `zipfs.jar`, `nashorn.jar`, compilation |
| [JamVM](https://github.com/jserv/jamvm) | Robert Lougher | GPL-2.0 ou ultérieure | Adapté | Premier moteur, et moteur de repli à la compilation |
| [jamvm-ps4](https://github.com/sleirsgoevy/jamvm-ps4) | sleirsgoevy | aucune licence publiée | Référence | Portage antérieur de JamVM sur PS4 |

## Bibliothèques incluses dans le paquet

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6 | Les contributeurs de Mbed TLS | Apache-2.0 ou GPL-2.0 ou ultérieure (prise sous GPL) | Embarqué | HTTPS et empreintes |
| [TweetNaCl](https://tweetnacl.cr.yp.to/) | Daniel J. Bernstein et coauteurs | Domaine public | Embarqué | Signature des mises à jour |
| [libwebp](https://github.com/webmproject/libwebp) | Google | BSD-3-Clause | Embarqué | Images du launcher |
| [stb](https://github.com/nothings/stb) | Sean Barrett et contributeurs | Domaine public ou MIT | Embarqué | Images et fonctions de LWJGL |
| [zlib](https://zlib.net/) (copie d'OpenJDK) | Jean-loup Gailly, Mark Adler | zlib | Embarqué | Décompression |
| fdlibm (copie d'OpenJDK) | Sun Microsystems | Licence libre de Sun | Embarqué | Calculs mathématiques |
| Courbes elliptiques `sunec` (copie d'OpenJDK 8, issue de NSS) | Sun, Mozilla et contributeurs | LGPL-2.1 ou ultérieure | Embarqué | HTTPS côté Java 8 |
| [dyncall](https://dyncall.org/) (copie de LWJGL) | Daniel Adler, Tassilo Philipp | ISC | Embarqué | Appels natifs de LWJGL 3 |
| [musl](https://musl.libc.org/) (via OpenOrbis) | Rich Felker et contributeurs | MIT | Embarqué | Bibliothèque C |
| [libc++ et libc++abi](https://libcxx.llvm.org/) (via OpenOrbis) | Projet LLVM | Apache-2.0 avec exception LLVM | Embarqué | Bibliothèque C++ |
| [Certificats racines Mozilla](https://wiki.mozilla.org/CA) | Mozilla | MPL-2.0 | Embarqué | Vérification HTTPS |

## Bibliothèques pour les mods Linux

Certains mods faits pour Linux ont besoin de ces bibliothèques. Elles sont dans `atelier-ps4.pkg`. `atelier-ps4-leger.pkg` les télécharge depuis les « Releases » de ce dépôt, seulement quand un mod en a besoin. Les fichiers ne sont pas modifiés.

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [libstdc++ et libgcc](https://gcc.gnu.org/) (GCC) | Free Software Foundation et les contributeurs de GCC | GPL-3.0 avec la « GCC Runtime Library Exception » | Embarqué | Bibliothèques d'exécution C++ et GCC |
| [Eclipse Temurin](https://adoptium.net/) 17, 21, 25 : `libawt`, `libawt_headless`, `libfontmanager`, `libfreetype`, `libinstrument`, `libjli` | Eclipse Adoptium et les contributeurs d'OpenJDK | GPL-2.0 avec exception Classpath | Embarqué | Dessin de texte et agents Java pour certains mods |
| [HarfBuzz](https://github.com/harfbuzz/harfbuzz) (dans `libfontmanager`) | Les auteurs de HarfBuzz | « Old MIT » | Embarqué | Mise en forme du texte |
| [FreeType](https://freetype.org/) (`libfreetype`) | David Turner, Robert Wilhelm, Werner Lemberg et contributeurs | Licence FreeType ou GPL-2.0 | Embarqué | Rendu des polices |

## Outils de la variante d'essai, absents du paquet publié

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [wolfSSL](https://github.com/wolfSSL/wolfssl) | wolfSSL Inc. | GPL-3.0 ou ultérieure | Essais | HTTPS et chiffrement |
| [wolfSSH](https://github.com/wolfSSL/wolfssh) | wolfSSL Inc. | GPL-3.0 ou ultérieure | Essais | Accès SSH de développement |

## Jeu, LWJGL et graphisme

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [LWJGL 2](https://github.com/LWJGL/lwjgl) | Projet LWJGL | BSD-3-Clause | Embarqué, adapté | `lwjgl-ps4.jar` : 2.9.4 avec nos classes PS4 |
| [LWJGL 3](https://github.com/LWJGL/lwjgl3) | Projet LWJGL | BSD-3-Clause | Embarqué, adapté | Liens natifs et jars 3.2.2 corrigés |
| [Mesa](https://www.mesa3d.org/) | Projet Mesa | MIT principalement | Embarqué | Pilote OpenGL radeonsi ; ses registres servent aussi de référence |
| [mesa-ps4](https://github.com/orbis-ports/mesa-ps4) | orbis-ports et contributeurs | MIT principalement (Mesa) | Embarqué | Portage de Mesa sur PS4 |
| [mesa-orbis](https://github.com/CyreneLauncher/mesa-orbis) | CyreneLauncher | MIT principalement (Mesa) | Embarqué | Copie du portage utilisée pour la construction |
| [orbis-compat](https://github.com/orbis-ports/orbis-compat) | Mikołaj Mikołajczyk | MIT, un en-tête BSD-3-Clause | Embarqué | Compatibilité système pour Mesa |
| [orbis-porting-kit](https://github.com/orbis-ports/orbis-porting-kit) | Mikołaj Mikołajczyk | MIT, un script d'édition de liens GPL-3.0 | Outil | Configuration de compilation de Mesa |
| [Documentation GPU d'AMD](https://gpuopen.com/) | AMD | non vérifiée | Référence | Registres et instructions de la puce (GCN) |

## Polices

| Police | Auteur | Licence | Usage |
|---|---|---|---|
| [Source Sans Pro](https://github.com/adobe-fonts/source-sans) Semibold | Adobe (Paul D. Hunt) | SIL OFL 1.1 | Embarquée (texte du launcher) |
| [Noto Sans Arabic et Noto Sans CJK](https://github.com/notofonts) | Google et Adobe | SIL OFL 1.1 | Embarquées (textes arabes, chinois, japonais et coréens du launcher) |
| [DejaVu Sans Mono](https://dejavu-fonts.github.io/) | Équipe DejaVu, d'après Bitstream Vera | Licence Bitstream Vera et DejaVu | Embarquée (écran de développement) |
| [DejaVu Sans](https://dejavu-fonts.github.io/) | Équipe DejaVu, d'après Bitstream Vera | Licence Bitstream Vera et DejaVu | Embarquée (dessin de texte de certains mods) |

## PS4 : outils et homebrew

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis | GPL-3.0 | Embarqué (modules vides `libc.prx` et `libSceFios2.prx`), outil | SDK et édition de liens |
| [right.sprx](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/tree/master/src/modules/right) | IDC, dans OpenOrbis | GPL-3.0 (dépôt OpenOrbis) | Embarqué | Écran d'information de l'application |
| [LibOrbisPkg](https://github.com/maxton/LibOrbisPkg) (`PkgTool`, via OpenOrbis) | maxton | LGPL-3.0 | Outil | Création du PKG |
| [GoldHEN](https://github.com/GoldHEN/GoldHEN) | SiSTRo | aucune licence publiée | Requis sur la console | Homebrew et installation du PKG |
| [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) | GoldHEN | MIT | Référence | Étude des plugins |
| [GoldHEN Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) | GoldHEN | GPL-3.0 | Référence | Étude des plugins |
| [henloader_lp](https://github.com/GoldHEN/henloader_lp) | Andy Nguyen, Gezine, 15432 | MIT | Référence | Étude |
| [ps4debug](https://github.com/GoldHEN/ps4debug) | GoldHEN | aucune licence publiée | Référence | Étude |
| [VCFG](https://github.com/Melnikoff07/vcfg) | Melnikoff07 et contributeurs | MIT | Adapté (principe) | Gestion du fichier de plugins pour GnmScale, vue dans son launcher |
| GnmScale | son développeur (nom non confirmé) | non vérifiée | Non inclus | Plugin indépendant, installé par l'utilisateur |
| [PS4 Developer wiki](https://www.psdevwiki.com/ps4/) | Les contributeurs du wiki | non vérifiée | Référence | Documentation du matériel et du système |

## Émulateur et outils de compilation

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | Équipe shadPS4 | GPL-2.0 | Outil, référence | Essais, et référence sur le GPU et la vidéo |
| [LLVM, Clang, LLD](https://llvm.org/) | Projet LLVM | Apache-2.0 avec exception LLVM | Outil | Compilation et assemblage des shaders |
| [Meson](https://mesonbuild.com/) et [Ninja](https://ninja-build.org/) | Leurs contributeurs | Apache-2.0 | Outil | Construction de Mesa |
| [ZXing-C++](https://github.com/zxing-cpp/zxing-cpp) | Contributeurs de ZXing-C++ | Apache-2.0 | Outil | Relecture des codes QR pendant les essais |
| [OpenSSL](https://www.openssl.org/) 1.0 | Projet OpenSSL | Licence OpenSSL et SSLeay | Outil | Requis par `PkgTool` |

## Launcher, mods et services

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher) | Contributeurs de Prism Launcher | GPL-3.0 | Référence | Format des instances |
| [Métadonnées Prism](https://meta.prismlauncher.org/) | Prism Launcher | aucune licence publiée | Téléchargé | Catalogue des versions et des chargeurs |
| [HMCL](https://github.com/HMCL-dev/HMCL) | HMCL-dev | GPL-3.0 | Référence | Étude d'un autre launcher |
| [Modrinth](https://modrinth.com/) et son [API](https://docs.modrinth.com/api/) | Modrinth | Selon chaque mod et composant | Téléchargé | Recherche et installation des mods et modpacks |
| [CurseForge](https://www.curseforge.com/) | Overwolf | Service propriétaire | Référence | Inspiration seulement, non pris en charge |
| [Forge](https://github.com/MinecraftForge/MinecraftForge) | Équipe Minecraft Forge | LGPL-2.1 | Téléchargé | Chargeur de mods |
| [NeoForge](https://github.com/neoforged/NeoForge) | NeoForged | LGPL-2.1 | Téléchargé | Chargeur de mods |
| [Fabric](https://github.com/FabricMC/fabric-loader) | FabricMC | Apache-2.0 | Téléchargé | Chargeur de mods |
| [Quilt](https://github.com/QuiltMC/quilt-loader) | QuiltMC | Apache-2.0 | Téléchargé | Chargeur de mods |
| [Legacy Fabric](https://legacyfabric.net/) | Équipe Legacy Fabric | Selon le dépôt | Téléchargé | Fabric pour les versions avant 1.14 |
| [Controlify](https://github.com/isXander/Controlify) | isXander | LGPL-3.0 | Référence | Idées pour la manette |
| [mclo.gs](https://mclo.gs/) | Aternos | MIT (code du service) | Service en ligne | Partage d'un rapport de plantage, à la demande du joueur |
| [ForgeWrapper](https://github.com/ZekerZhayard/ForgeWrapper) | ZekerZhayard | MIT | Téléchargé | Lancement de Forge récent |
| [SpongePowered Mixin](https://github.com/SpongePowered/Mixin) | SpongePowered | MIT | Outil | Compilation de notre allègement Fabric |

## Autres launchers Minecraft Java pour PS4

Trois autres équipes ont porté Minecraft Java sur PS4. Aucun de leurs fichiers n'est inclus et aucun code de leurs launchers n'est repris ; leur travail nous a donné des idées. Nous les remercions.

| Projet | Auteur | Licence | Usage | Rôle |
|---|---|---|---|---|
| [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher) | Wondermine (CyreneLauncher) | aucune licence publiée | Référence | Java récent et Mesa sur PS4 ; idées : clavier ouvert sur les champs de texte, reprise des téléchargements, partage des journaux |
| [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) | joaopradott-spec | aucune licence publiée | Référence | Portage de TLauncher sur PS4 ; idée : clavier ouvert sur les champs de texte |
| Roberix Launcher | Minu Studios | code source non publié | Référence | Launcher pour PS4 basé sur CyreneLauncher, étudié seulement |

## Mods utilisés pour les essais

Aucun de ces mods n'est inclus.

| Mod | Auteur | Licence | Rôle |
|---|---|---|---|
| [Entity Culling](https://github.com/tr7zw/EntityCulling) | tr7zw | tr7zw Protective License | Mesures de performance |
| [FoamFix](https://github.com/asiekierka/FoamFix) | asie (asiekierka) | aucune licence publiée | Mesures de performance |
| [Just Enough Items](https://github.com/mezz/JustEnoughItems) | mezz | MIT | Essais de mods |
| [Biomes O' Plenty](https://github.com/Glitchfiend/BiomesOPlenty) | Glitchfiend (Adubbz, Amnet, Cheeserolls, Forstride, ted80) | CC BY-NC-ND 4.0 | Essais de mods |
| [Distant Horizons](https://gitlab.com/distant-horizons-team/distant-horizons) | jeseibel et contributeurs | LGPL-3.0 | Essais des bibliothèques Linux des mods |
| [Axiom](https://modrinth.com/mod/axiom) | Moulberry | Tous droits réservés | Essais des bibliothèques Linux des mods |
| [Flashback](https://github.com/Moulberry/Flashback) | Moulberry | Tous droits réservés | Essais des bibliothèques Linux des mods |
| [Physics Mod](https://modrinth.com/mod/physicsmod) | haubna | Tous droits réservés | Essais des bibliothèques Linux des mods et des modpacks |
| [Caxton](https://gitlab.com/Kyarei/caxton) | flirora | MIT | Essais des bibliothèques Linux des mods |

## Modpacks joués sur console

Aucun de ces modpacks n'est inclus. La licence est celle affichée sur Modrinth pour le pack ; chaque mod garde la sienne.

| Modpack | Auteur | Licence | Rôle |
|---|---|---|---|
| [Fabulously Optimized](https://modrinth.com/modpack/fabulously-optimized) | L'équipe de Fabulously Optimized (robotkoer et contributeurs) | BSD-3-Clause | Essais de compatibilité |
| [Remarkably Optimized](https://modrinth.com/modpack/remarkably) | ThatDeeJay | MIT | Essais de compatibilité |
| [THE DWELLERS](https://modrinth.com/modpack/dwellers-modpack) | Sfenel | CC BY-NC 4.0 | Essais de compatibilité |
| [Vanilla Perfected](https://modrinth.com/modpack/vanilla-perfected) | demonjoeTV | MIT | Essais de compatibilité |
| [Distant Horizons & Iris Shaders](https://modrinth.com/modpack/distant-horizons-iris-shaders) | Piotr_Barcz, SquireDot | Tous droits réservés | Essais de compatibilité |

## Joueurs d'essai

Aucun de ces projets n'est inclus.

| Projet | Auteur | Licence | Rôle |
|---|---|---|---|
| [Baritone](https://github.com/cabaletta/baritone) | cabaletta, leijurv et contributeurs | LGPL-3.0 | Déplacements automatiques pendant les longs essais |
| [JARVIS-VLA](https://huggingface.co/CraftJarvis/JarvisVLA-Qwen2-VL-7B) | Muyao Li, Zihao Wang, Kaichen He, Xiaojian Ma, Yitao Liang (CraftJarvis) | MIT | Modèle qui joue à Minecraft, pour les essais |
| [Lumine 2](https://huggingface.co/LumineResearch/Lumine2) | Lumine Research | Apache-2.0 | Modèle qui joue à Minecraft, pour les essais |
| [llama.cpp](https://github.com/ggml-org/llama.cpp) | ggml-org | MIT | Exécution de ces modèles sur PC |
| [MCP (Mod Coder Pack)](https://github.com/ModCoderPack/MCPMappingsArchive) | Searge et l'équipe MCP | Texte propre au projet | Noms du code pour compiler Baritone |

## Projets étudiés pour le GPU de la PS4

Aucun code n'en a été repris.

| Projet | Auteur | Licence |
|---|---|---|
| [GPCS4](https://github.com/Inori/GPCS4) | Inori | GPL-3.0 |
| [ps4_gl_test](https://github.com/flatz/ps4_gl_test) | flatz | aucune licence publiée |
| [freegnm](https://github.com/lateleite/freegnm) | lateleite | MIT |
| [opengnm-stack](https://github.com/PS4-OpenGNM/opengnm-stack) | PS4-OpenGNM | MIT |
| [liborbis](https://github.com/orbisdev/liborbis) | orbisdev | aucune licence publiée |
| [SDL-PS4](https://github.com/OpenOrbis/SDL-PS4) | OpenOrbis | Notice de SDL (`COPYING.txt`) |
| [RetroArch](https://github.com/libretro/RetroArch) | libretro | GPL-3.0 |
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante | GPL-3.0 et LGPL-3.0 |
| [Sodium](https://github.com/CaffeineMC/sodium) | CaffeineMC (jellysquid3) | Polyform Shield 1.0.0 |

## Références pour l'interface

Ces projets et documents ont inspiré la présentation du launcher. Aucune de leurs images ni de leurs ressources n'est reprise.

| Référence | Auteur |
|---|---|
| [Playnite](https://playnite.link/) | Josef Nemec (licence MIT) |
| [ES-DE](https://es-de.org/) | Équipe ES-DE |
| [Modrinth App](https://modrinth.com/app) | Modrinth |
| [Prism Launcher](https://prismlauncher.org/) | Contributeurs de Prism Launcher |
| [Launcher officiel de Minecraft](https://www.minecraft.net/) | Mojang |
| [SKLauncher](https://skmedix.pl/) | skmedix |
| [TLauncher](https://tlauncher.org/) | TLauncher |
| [GDLauncher](https://github.com/gorilla-devs/GDLauncher) | gorilla-devs |
| [Recommandations d'accessibilité Xbox](https://learn.microsoft.com/en-us/gaming/accessibility/) | Microsoft |
| [WCAG, contraste du texte](https://www.w3.org/TR/WCAG21/) | W3C |

## Minecraft et PlayStation

| Titulaire | Ce qui lui appartient | Dans ce projet |
|---|---|---|
| Mojang et Microsoft | Minecraft, ses fichiers et ses marques | Non inclus. Téléchargé par la console depuis les serveurs de Mojang. |
| Sony | PlayStation, PS4, DualShock et les logiciels système | Marques citées pour désigner la console |

Ce projet n'est affilié à aucun des titulaires et auteurs cités.
