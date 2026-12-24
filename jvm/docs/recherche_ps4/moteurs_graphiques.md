# Moteurs et bibliothèques graphiques pour homebrew PS4 : recherche documentaire

Date de la recherche : décembre 2026. Sources publiques uniquement. Aucun document du SDK Sony, aucun programme téléchargé ou exécuté, aucune compilation, aucune modification hors de ce fichier.

Légende : **[C]** confirmé par une page lue directement ; **[S]** seulement par un extrait de résultat de recherche (non ouvert) ; **[?]** non confirmé.

---

## 1. Projets publics

### 1.1 Tableau récapitulatif

| Projet | Licence | Activité | API offerte | Points forts | Limites | Réutilisable ? |
|---|---|---|---|---|---|---|
| freegnm | - | - | - | - | Introuvable lors de la recherche [S] | Non vérifié |
| OpenOrbis PS4 Toolchain | GPL-3.0 (LLVM embarqué : Apache 2.0) [C] | Beta ; feuille de route : v0.6 débogage, v0.7 rendu GPU finalisé, v1.0 stable [C] | Échantillon SDL2 (port SDL-PS4 de znullptr) ; en-têtes EGL/GLES et FreeType ; crédit « piglet » sans exemple [C] | Chaîne d'outils sans SDK Sony | gnm et videoout non mentionnés dans la page ; date du dernier commit non visible [C] | Chaîne d'outils oui ; bibliothèque graphique à vérifier |
| GPCS4 | GPL-3.0 [C] | Projet « juste démarré », discord « non maintenu » [C] | Vulkan 1.3 requis côté PC ; traduction Gnm vers Vulkan « loin d'être finie » [C] | Référence sur PM4 et Gnm ; démos compute, cube maps [C] | Windows seulement ; AVX requis ; recompilateur de shaders GCN vers SPIR-V « loin d'être fini » [C] | Idées et connaissance Gnm ; code à ne pas copier sans vérifier la licence GPL |
| flatz/ps4_gl_test | Non affichée [C] | 2 commits, aucune date visible [C] | OpenGL ES (titre du README) [C] | Test GL de référence | Repose sur un SDK « à passer en open source », hôtes Linux et Wine [C] | Idée seulement ; pas de licence claire |
| SDL-PS4 (znullptr) | - | - | Backend non vérifié | - | Page non ouverte (404) [?] | Non vérifié |
| PVR_PSP2 et Piglet (Vita) | - | PVR_PSP2 v3.9 [S] | GL ES 2.0 par Piglet (Pigs In A Blanket) ; crédit de rétro-ingénierie de Piglet sur PS4 [S] | Pile GL ES réutilisable sur Vita | PVR_PSL2 introuvable ; pas de confirmation sur PS4 [?] | Piste à vérifier |
| vitaGL (Rinnegatamante) | - | - | OpenGL pour la Vita [S] | Modèle de pilote GL minimal sur console | Spécifique Vita [S] | Modèle d'architecture |
| Mesa radeonsi (GCN2) | MIT | Active (projet Mesa) | OpenGL complet via Gallium [S] | Complet, conformance | Plus lent ; coût de compilation [?] | Déjà porté chez nous |
| CyreneLauncher | - | - | Java 17/21 et Mesa sur PS4 selon la mémoire du projet (non vérifié ici) | - | - | À lire directement |

Non recherché en détail faute de résultats : orbisGl, gnm d'OpenOrbis, raylib, ports RetroArch, ScummVM, Vulkan/RADV sous Linux PS4, bibliothèques de présentation videoout. Ces points restent à traiter.

### 1.2 Détails par projet

- **OpenOrbis** : toolchain en beta, sans SDK Sony [C] (github.com/OpenOrbis/OpenOrbis-PS4-Toolchain). Le consolemods.org le décrit aussi comme bêta, avec une date de mise à jour ancienne [S] (consolemods.org/wiki/PS4:OpenOrbis_SDK).
- **GPCS4** : émulateur PC (et non homebrew) [C] (github.com/Inori/GPCS4/blob/master/ReadMe.md). Il indique que la PM4 peut être décodée pour retrouver les appels Gnm, « beaucoup de travail restant » [C]. Dernière activité signalée début 2020 et août 2023 [S].
- **flatz/ps4_gl_test** [C] (github.com/flatz/ps4_gl_test) : pas de description ; étiqueté OpenGL ES.
- **Piglet / PVR** : Pigs In A Blanket remercie les travaux de rétro-ingénierie de Piglet sur PS4 [S] (gamebrew.org). Le nom « PVR_PSL2 » n'a pas été retrouvé. Les versions Vita (PVR_PSP2 3.9) sont documentées [S].
- **Vulkan sur PS4 Linux** : un forum Phoronix signale Vulkan via le pilote fermé AMDGPU-PRO, sans Mesa [S] (phoronix.com/forums). Ce point n'a pas été confirmé.

---

## 2. Rendu hors écran, barrières, shaders, présentation

Résultat : **aucune source lue** sur ce point. Les pages ouvertes (OpenOrbis, GPCS4, flatz) ne décrivent ni les barrières, ni le cache de shaders, ni videoout/HDR/60-120 Hz/1080p-4K. Pour GPCS4, seule la structure générale PM4 puis Gnm puis Vulkan est connue [C]. Tout le reste est **[?]**.

Pistes à ouvrir ensuite (non lues) : le code de GPCS4 (`src/` côté GNM), les exemples OpenOrbis, les pages SDL-PS4 et piglet, les dépôts Linux pour PS4 cités par Phoronix.

---

## 3. Mesa radeonsi sur GCN2 : options et coûts

Source principale : documentation Mesa des variables d'environnement [C] (docs.mesa3d.org/envvars.html).

### 3.1 Variables confirmées

- `AMD_DEBUG` : options radeonsi. Pour les diagnostics, les plus utiles sont `info`, `vs`, `ps`, `cs` (affichage des shaders), `noir`/`nonir`/`noasm` (sans impression du IR), `checkir` (contrôles supplémentaires, coût), `safe`/`safer`/`safest` (désactivent des optimisations), `mono` (shaders monolithiques à la demande), `nooptvariant` (désactive les variantes optimisées), `nowc` (désactive le write combining GTT), `nodma`, `nocompute`.
- `usellvm` : demande LLVM comme compilateur de shaders quand c'est possible [C]. Le choix par défaut n'est pas précisé sur cette page.
- `nodcc`, `nodisplaydcc`, `nohyperz`, `notiling` : désactivent des fonctions matérielles, à utiliser seulement pour le débogage [C].
- `radeonsi_no_infinite_interp`, `radeonsi_clamp_div_by_zero` : contournements de corruption ou de blocage [C].
- Cache de shaders : `MESA_SHADER_CACHE_DIR` (dossier), `MESA_SHADER_CACHE_DISABLE`, `MESA_SHADER_CACHE_MAX_SIZE` (1 Go par défaut), `MESA_SHADER_CACHE_SHOW_STATS` [C].
- `ACO_DEBUG` (validateir, noopt, nosched, etc.) est documenté dans la section RADV, pas radeonsi [C].

### 3.2 Non confirmé (en partie résolu au second tour : voir section 5)

- **glthread** (`mesa_glthread`) : pas documenté sur la page envvars lue [?]. Option connue dans Mesa mais non vérifiée ici.
- **ACO pour radeonsi sur GCN2 (GFX7)** : les extraits trouvés parlent de ACO pour RADV [S] ; des tables GFX6-8 existent dans le code [S]. Aucune source ne confirme qu'ACO est utilisé par radeonsi sur GCN2 [?].
- **NIR contre LLVM sur radeonsi** : la page ne liste pas de drapeau nir/llvm explicite [C] ; le choix réel est à lire dans le code source de Mesa [?].
- **Coût de désactivation des validations** : `checkir` et `safe*` ralentissent ou désactivent les optimisations. Le gain réel sur GCN2 n'est pas mesuré [?].

### 3.3 Coûts connus (sourcés)

- `checkir` : vérifications supplémentaires, ralentit la compilation [C].
- `safe*` : désactive des optimisations, donc un shader plus lent [C].
- `MESA_SHADER_CACHE_MAX_SIZE` : au-delà de la taille, le cache est purgé ; la valeur par défaut de 1 Go est à surveiller sur une console [C].

---

## 4. Minecraft 1.21.2 à 26.x, Vulkan, et exigences de Sodium

### 4.1 Exigences OpenGL de Minecraft

- Valeur citée : **OpenGL 3.3** [S] (Modrinth, page Sodium) ; autre valeur citée : **OpenGL 3.2 depuis la 1.17** [S] (SourceForge). Les deux sont des extraits de recherche, pas une lecture du site officiel. **Non confirmé.**
- Le wiki Minecraft et la page officielle Mojang n'ont pas pu être lus (délai dépassé puis 404) [?].
- Framebuffers, blocs d'uniformes (UBO), tampons de texels, extensions requises : **non recherché de façon fiable** [?].

### 4.2 Sodium

- Support officiel : **OpenGL 4.5 ou plus récent** [C] (github.com/CaffeineMC/sodium, lu directement).
- Un fork communautaire indique 4.6 [S].
- Les traductions OpenGL (GL4ES, ANGLE, GLonD3D12) ne sont pas supportées [C].
- Les fonctions employées par Sodium (buffers persistants, multi-draw indirect, UBO, tampons de texels) : **non confirmées** [?].

### 4.3 Vulkan annoncé par Mojang

- Annonce le 18 février 2026 [S] (TechSpot, GamingOnLinux, Windows Central : extraits uniquement, page Mojang non lue).
- Plan : Vulkan dans les snapshots pendant l'été 2026, bascule OpenGL/Vulkan possible pendant les tests, OpenGL retiré quand Vulkan sera stable [S].
- Exigences minimales : à mettre à jour ; certaines cartes de plus de 10 ans pourraient ne pas être supportées [S].
- Mods : tout mod basé sur OpenGL devra être revu ; Mojang conseille de réduire les appels OpenGL directs [S].
- Sodium 0.9.x annoncé pour Minecraft 26.2 avec un support Vulkan précoce [S] (CurseForge). Non vérifié.

---

## Ce qui nous sert tout de suite

1. **Garder Mesa pour toute version qui exige OpenGL 4.x** (Sodium et ses semblables). Notre OpenGL maison ne couvre ni le rendu hors écran ni les blocs d'uniformes, donc il ne peut pas servir ces mods. Pour la version cible actuelle (1.17.1 à 1.20.4), viser les mods dont l'exigence reste 3.3.
2. **Mesa, réglages sûrs** : `MESA_SHADER_CACHE_DIR` pointé vers un stockage persistant, `MESA_SHADER_CACHE_MAX_SIZE` adapté à la console. Ne pas garder `checkir` ni `safe*` dans le lanceur de production.
3. **Avant de régler glthread ou le compilateur** : lire `src/gallium/drivers/radeonsi/` et la doc envvars de la version Mesa réellement embarquée. Ne rien supposer sur ACO/LLVM pour GCN2 tant que ce n'est pas lu.
4. **GPCS4 et flatz** : bons repères pour la compréhension de PM4 et Gnm, mais licence GPL-3 (GPCS4) et licence absente (flatz). Ne rien copier sans décision explicite.
5. **Sources à ouvrir en priorité** (non lues) : docs Mesa radeonsi, page Minecraft Wiki sur OpenGL, page officielle Mojang Vulkan, exemples OpenOrbis, SDL-PS4.

## Limites de cette recherche

- Pages non lues : Mojang (délai), Minecraft Wiki (404), SDL-PS4 (404).
- freegnm et PVR_PSL2 non trouvés. orbisGl, raylib, RetroArch, ScummVM, RADV et videoout : non recherchés en détail.
- Aucune information fiable sur les barrières, le cache de shaders côté PS4, ni sur la présentation (videoout, HDR, 60/120 Hz, 1080p/4K).

## Sources

- OpenOrbis : https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain
- GPCS4 : https://github.com/Inori/GPCS4/blob/master/ReadMe.md
- flatz/ps4_gl_test : https://github.com/flatz/ps4_gl_test
- Mesa envvars : https://docs.mesa3d.org/envvars.html
- Sodium (CaffeineMC) : https://github.com/CaffeineMC/sodium
- Sodium (Modrinth) : https://modrinth.com/project/Sodium
- Vulkan Minecraft (TechSpot) : https://www.techspot.com/news/111417-minecraft-java-edition-finally-moving-opengl-multi-threaded.html
- Vulkan Minecraft (GamingOnLinux) : https://www.gamingonlinux.com/2026/02/minecraft-java-is-switching-from-opengl-to-vulkan-for-the-vibrant-visuals-update/comment_id=290320
- Vulkan Minecraft (Windows Central) : https://www.windowscentral.com/gaming/minecraft/minecraft-java-edition-is-moving-to-a-new-graphics-api-for-its-vibrant-visuals-update
- Pigs In A Blanket / Piglet : https://gamebrew.org/wiki/Pigs_In_A_Blanket_Vita
- PVR_PSP2 (Vita) : https://gamebrew.org/wiki/PVR_PSP2_Vita
- vitaGL : https://awesome.ecosyste.ms/projects/github.com%2FRinnegatamante%2FvitaGL
- Phoronix (Linux PS4, AMDGPU-PRO) : https://www.phoronix.com/forums/forum/software/linux-gaming/922738-playstation-4-running-linux-can-now-use-amdgpu-pro-with-vulkan
- Mesa RADV : https://docs.mesa3d.org/drivers/radv.html

---

## Second tour (sources locales et GitHub)

Légende : **[L]** lu dans les fichiers du projet ou dans la page ; **[D]** déduit d'un fichier lu, non exécuté. Aucune compilation, aucun programme lancé. Les fichiers sont cités en chemin relatif à `jvm/`.

## 5. Notre Mesa (tools/mesa, build/mesa)

Base : `tools/mesa/src` est le fork `orbis-ports/mesa-ps4` (`PORT-PROVENANCE.json`, [L]) ; 47 patchs de portage dans `tools/mesa/src/orbis-port/patches/` [L]. Build : `ps4/mesa/construire.sh` et `build/mesa/config.txt` [L].

| Question | Réponse | Preuve |
|---|---|---|
| glthread compilé ? | **Oui** : `main/glthread*.c` figurent dans `libmesa.a` (objets `main_glthread.c.o` etc.) [L] | `tools/mesa/src/src/mesa/meson.build:103` ; `build/mesa/obj/build.ninja` |
| glthread actif ? | **Probablement oui, par défaut**. `radeonsi` met `mesa_glthread_driver` à `true` ; la lecture se fait dans le chemin DRI. Non vérifié à l'exécution. | `src/gallium/drivers/radeonsi/driinfo_radeonsi.h:4` [L] ; `src/gallium/frontends/dri/dri_context.c:209` [L] ; `DRI_CONF_MESA_GLTHREAD_DRIVER(false)` par défaut pour le reste, `driinfo_gallium.h:3` [L] |
| Patchs glthread PS4 | 0004 (requêtes de liaison locales), 0006 (lots de 128 Ko), 0008 (petits `texsubimage2d` asynchrones) | `orbis-port/patches/0004…`, `0006…`, `0008…` [L] (titres seulement) |
| Cache de shaders disque actif ? | **Non, à la compilation**. `construire.sh` passe `-Dshader-cache=disabled` et `-Dzlib=disabled -Dzstd=disabled` ; `config.txt` confirme `shader-cache : disabled`. Sans `ENABLE_SHADER_CACHE`, `disk_cache.c` est écarté et `disk_cache.h` fournit des stubs `static inline` (vers l. 273-276). Une variable d'environnement ne peut pas le réactiver. | `ps4/mesa/construire.sh:28` [L] ; `build/mesa/config.txt:382` [L] ; `meson.build:1299-1302` [L] ; `util/disk_cache.c:24` [L] ; `util/disk_cache.h:273-276` [L] |
| Conséquence sur `si_disk_cache_create` | Le code appelle `disk_cache_create` qui est un stub ; le retour est vraisemblablement `NULL` (non lu à la ligne près) : **aucun cache disque** en pratique. | `gallium/drivers/radeonsi/gfx/si_gfx_screen.c:81-120` [L] ; [D] pour le retour NULL |
| Activer le cache | Il faut changer le build : `shader-cache` exige la compression (`meson.build:1941` : « Shader Cache requires compression »). Le script désactive zlib et zstd, donc il faut une de ces bibliothèques portée sur PS4 avant d'activer le cache. | `meson.build:1938-1946` [L] ; `ps4/mesa/construire.sh:28` [L] |
| Patch 0023 | Ajoute un journal « pourquoi le cache est coupé » sur PS4. Confirme que le cache est coupé en pratique. | `orbis-port/patches/0023-util-orbis-log-why-disk-cache-is-off.patch` [L] |
| Compilateur : ACO ou LLVM ? | **ACO**. `-Damd-use-llvm=false` et `-Dllvm=disabled` : `AMD_LLVM_AVAILABLE` vaut 0, donc `si_gfx_screen.c` pose `use_aco = true` et `si_shader_info.c` prend la branche sans LLVM (`use_aco_amd = true`). Pas de LLVM dans l'arbre de build (aucun objet `ac_llvm`). | `meson.build:2115` [L] ; `si_gfx_screen.c:897-900` [L] ; `si_shader_info.c:469` [L] ; `build/mesa/config.txt` (ligne LLVM : skipped) [L] |
| ACO accepte GFX7 ? | **Oui** : `aco_is_gpu_supported` renvoie vrai pour GFX6, GFX7 et GFX8. Pour GFX ≤ 7, ACO applique `lower_subdword`. | `amd/compiler/aco_interface.cpp:376-382` [L] ; `aco_interface.cpp:78` [L] |
| Mode de compilation | `buildtype=release`, `-DNDEBUG`, `-O3` (1167 entrées dans `compile_commands.json`). Assertions désactivées. | `build/mesa/config.txt` [L] ; `build/mesa/obj/compile_commands.json` (grep `-DNDEBUG`, `-O3`) [L] |
| Variables d'environnement côté PS4 | `egl_ps4.c` pose `MESA_LOG=file` et `MESA_LOG_FILE`, rien sur glthread, le cache ou le compilateur. | `ps4/mesa/egl_ps4.c:59` [L] |

### Options pour réduire le coût processeur sur GFX7

Ce qui est déjà en place : glthread (oui), ACO (oui), `-O3` sans NDEBUG (oui).

Ce qui coûte du temps et qu'il faut écarter du lanceur de production (variables `AMD_DEBUG`, liste lue dans `docs/envvars.rst` [L] et `src/gallium/drivers/radeonsi`) : `checkir`, `safe`/`safer`/`safest`, `vs`/`ps`/`cs`/`gs` (affichage des shaders), `noir`/`nonir`/`noasm` (inactifs sans affichage), `mono` (compilation à la demande), `nooptvariant`, `bo_history`, `bo_all`, `ibcachesflush`, `check_vm`.

Levier principal non fait : **cache disque**. Il demande un changement de build (compression) puis un test sur PS4. Gain attendu : moins de recompilation de shaders à chaque lancement [D]. Coût : mémoire et stockage (`MESA_SHADER_CACHE_MAX_SIZE`, 1 Go par défaut [L]).

Variante ACO : `AMD_FORCE_SHADER_USE_ACO` n'a d'effet que si `use_aco` est faux, donc sans intérêt chez nous [L].

Les réglages `nodcc` et `nohyperz` sont des outils de débogage, pas des gains [L].

## 6. Minecraft : appels OpenGL par version (jars clients)

Méthode [L] : extraction de `build/lanceur_pc/data/libraries/com/mojang/minecraft/<v>/minecraft-<v>-client.jar` vers `build/recherche/mc-<v>/x/` ; `javap -c -p` avec `tools/jdk21/bin/javap` sur toutes les classes ; recensement des appels `org/lwjgl/opengl/*`. Les classes sont obfusquées (`aaa.class`), mais les noms LWJGL restent lisibles.

Fichiers produits : `build/recherche/mc-<v>/javap.txt`, `build/recherche/mc-<v>/gl_calls.txt`, `build/recherche/tableau_gl.tsv` (147 fonctions, colonnes : fonction, classe LWJGL, version minimale déduite, nombre d'appels par version, présence chez nous), script `build/recherche/tableau2.sh`.

Version minimale : déduite du nom de classe LWJGL (`GL30`, `GL32C`, etc. = OpenGL 3.0, 3.2…). Les extensions ARB/EXT/KHR sont marquées « extension ». C'est une borne, pas une exigence réelle [D].

Shaders [L] : 1.20.4 : `#version 150` (161 fichiers) ; 1.21.11 : `#version 330` (93 fichiers) ; 22 fichiers 1.21.11 utilisent des blocs d'uniformes (`uniform … {` ou `layout(std140)`), 0 en 1.20.4 ; 10 utilisent `texelFetch` ou `samplerBuffer` en 1.21.11 contre 19 en 1.20.4.

Résultats clés [L] :
- Appels distincts par version : 111 (1.20.4), 110 (1.21.1), 115 (1.21.4), 126 (1.21.11).
- Exige OpenGL 3.1 ou plus, seulement dans 1.21.11 : `glCopyBufferSubData`, `glDrawArraysInstanced`, `glDrawElementsInstanced`, `glGetActiveUniformBlockName`, `glGetUniformBlockIndex`, `glTexBuffer`, `glUniformBlockBinding`, `glBindBufferRange` (3.2, 2 appels).
- Exige 3.3 (samplers), 1.21.11 seulement : `glBindSampler`, `glGenSamplers`, `glDeleteSamplers`, `glSamplerParameteri`, `glSamplerParameterf`.
- Exige 3.2 (sync, base vertex) : `glFenceSync`, `glClientWaitSync`, `glDeleteSync` (dès 1.21.4), `glDrawElementsBaseVertex`, `glDrawElementsInstancedBaseVertex` (1.21.11).
- Extensions ARB/KHR/EXT en 1.21.11 : `ARB_direct_state_access` (`glCreateBuffers`, `glNamedBufferStorage`, `glCreateFramebuffers`, `glNamedFramebufferTexture`…), `ARB_buffer_storage` (`glBufferStorage`), `ARB_vertex_attrib_binding` (`glBindVertexBuffer`…), `KHR_debug` et `EXT_debug_label` (`glObjectLabel`, `glPushDebugGroup`…), `ARB_timer_query`.

Présence chez nous [L/D] : la colonne « chez_nous » est un test textuel. Notre couche a deux conventions : `ps4/lwjgl3/*.c` appelle de vrais noms `glXxx` (framebuffers, VAO, shaders, `glMapBuffer`, `glBlitFramebuffer`), et `ps4/gl/gl.c` expose `gl_Xxx` (≈110 fonctions, dont la fonction fixe `gl_Clear`, `gl_BindTexture`). Le JNI généré par `ps4/gl/gen_jni.sh` ne couvre que GL11 à GL15, GL20, `ARBMultitexture` et `EXTBlendFuncSeparate` [L]. Donc : 62 fonctions marquées « non » n'ont pas de nom trouvé ; certaines sont peut-être émulées sous un autre nom. À vérifier à l'exécution.

Ce qui manque donc chez nous, à partir du tableau : tampons d'uniformes (`glBindBufferRange`, `glUniformBlockBinding`, `glGetUniformBlockIndex`, `glGetActiveUniformBlockName`), tampon de texels (`glTexBuffer`), samplers (`glBindSampler` et famille), instanciation (`glDrawArraysInstanced`, `glDrawElementsInstanced`), synchronisation (`glFenceSync`, `glClientWaitSync`), `glCopyBufferSubData`, `glMapBufferRange`, toute la famille DSA et `ARB_buffer_storage`, `KHR_debug`.

Ce qui est présent ou partiellement présent : `glBindFramebuffer`, `glBlitFramebuffer`, `glFramebufferTexture2D`, `glRenderbufferStorage`, `glBindVertexArray`, `glMapBuffer`, `glDrawRangeElements` (`ps4/lwjgl3`).

## 7. Projets GitHub (second tour)

Lu sur GitHub sauf mention contraire.

| Projet | Existence | Licence | Activité | API / contenu | Réutilisable |
|---|---|---|---|---|---|
| lateleite/freegnm | Oui [L] | MIT [L] | Non datée ; 6 commits ; pas de release [L] | Bibliothèque GNM en réécriture Zig, « en développement », beaucoup de fonctions manquantes [L] ; outils gcn-dis, psb-dis, gnf-*, pm4-dis ; pas de videoout ni de Vulkan [L] ; cite du code de Mesa et d'AMD PAL [L] | Oui (MIT, attribution) |
| antrusd/freegnm, xOx-Liy-Codez-XD-oXo/freegnm | Oui (forks) [S] | - | - | Fork C sur la branche `c` [S] | - |
| PS4-OpenGNM/opengnm-stack | Oui [L] | MIT [L] | Non datée ; 3 commits [L] | `opengnm` (sceGnm*), `opengnm-psbc` (compilateur SPIR-V vers binaire PS4 avec Mesa 26.2.0 NIR+ACO), `vulkan-ps4` (ICD Vulkan 1.0), exemples ; pas de videoout ni de couche GL [L] | Oui (MIT) ; compilateur de shaders intéressant |
| (même projet) revendications | - | - | - | « Entièrement fonctionnel et validé matériellement sur FW 9.00 » ; seuls VS et PS sont validés pour les shaders ; affirmation du projet, non vérifiée [L] | - |
| orbisdev/liborbis | Oui [L] | Non visible [L] | Non datée ; 150 commits [L] | `liborbisGl`, `liborbis2d`, `liborbisXbmFont` ; pas de GL ES 2 ni piglet visible [L] | À lire (licence absente) |
| OpenOrbis/OpenOrbis-PS4-Toolchain | Oui [L] | GPL-3.0 [L] | Beta [L] | Voir section 1 | Oui (GPL) |
| OpenOrbis/SDL-PS4 | Oui [L] | Non visible (`COPYING.txt`) [L] | Non datée ; fork du miroir SDL d'après dmiller423/SDL-PS4 [L] | SDL 2.0 [L] ; backend non identifiable [L] | Non vérifié |
| libretro/RetroArch | Oui [L] | GPL-3.0 [L] | Non datée [L] | `Makefile.orbis` et `Makefile.orbis.salamander` présents [L] ; port PS4 annoncé, sortie publique « à définir » [S] | Oui (GPL) ; le port PS4 n'est pas publié |
| ScummVM sur PS4 | Non trouvé [S] | - | - | Ports existants : PS3 (PSL1GHT, SDL), Vita (VitaSDK, SDL2), PSP [S] | - |
| raylib sur PS4 | Port annoncé déc. 2023 (raylib 5.0 PS4 et Vita, Wololo) [S] | - | - | Dépôt non identifié [S] | À vérifier |
| orbis-ports/mesa-ps4 | Oui [L] | Non visible [L] | Non datée [L] | « RADV sur PS4 (Orbis) » : pilote Vulkan, winsys sans DRM, WSI de sortie vidéo, CHIP_LIVERPOOL/GLADIUS [L] ; c'est notre base `tools/mesa` [L] | Déjà utilisé |

Mesa / Linux PS4 : le fork ci-dessus est un pilote RADV, pas radeonsi. Le forum Phoronix signale Vulkan via AMDGPU-PRO [S].

### 7.1 videoout de ShadPS4 (tools/shadps4-src/src/core/libraries/videoout, [L])

- Fréquence de vblank : `GPUSettings.vblank_frequency` vaut 60 par défaut (`core/emulator_settings.h:426`). Thread temps réel avec `AccurateTimer` (`driver.cpp:340-346`).
- Taux de rafraîchissement déclarés : 23.98, 50, 59.94, 119.88 et 89.91 Hz (`video_out.h:22-27`). Le port utilise 59.94 Hz par défaut (`video_out.h:88`).
- Saut de flip : `flip_rate` ne déclenche qu'un vblank sur `flip_rate + 1` (`driver.cpp:369`).
- HDR : `is_hdr` vient de l'attribut PSF `support_hdr` et de `presenter->IsHDRSupported()` (`video_out.cpp:365-367`, `441-442`). Capacité BT.2020 PQ annoncée à `sceVideoOutGetDeviceCapabilityInfo` (`video_out.cpp:362-372`).
- Tampons : emplacements `buffer_slots`, `prev_index` et `current_buffer`, file limitée à 16 flips en attente (`driver.cpp:296`, `252`, `68`).
- Résolution : `SceVideoOutResolutionStatus` a des valeurs par défaut de 1280×720 (`video_out.h:84-87`) ; aucune trace de 1080p ni 4K trouvée dans videoout. La résolution réelle vient du présentateur, non lu.
- Non lu : le présentateur (Vulkan ou autre), la rotation réelle des tampons par `SubmitFlipInternal`, le mode plein écran.

## Ce qui nous sert (second tour)

1. **Cache disque : faux actuellement.** Il est coupé au build. Pour l'activer il faut porter zlib ou zstd sur PS4, puis changer `construire.sh`. Gain possible à mesurer.
2. **glthread : déjà actif par défaut** (à confirmer à l'exécution par un journal). Ne pas l'ajouter en réglage.
3. **Compilateur : ACO** sur GFX7, déjà. Pas de LLVM à régler.
4. **Minecraft 1.21.11 demande plus que notre couche** : tampons d'uniformes, tampon de texels, samplers, synchronisation, instanciation, DSA. Pour 1.20.4 (`#version 150`, pas d'UBO), l'écart est réduit mais existe (`glDrawArraysInstanced`, `glFenceSync` absents).
5. **OpenGNM (MIT) a un compilateur NIR+ACO vers binaire PS4 et un ICD Vulkan** : piste à lire, sous réserve que les revendications soient vraies.
6. **freegnm (MIT)** : outils de décodage GCN, PM4 et GNF utiles ; pas de présentation ni de rendu complet.

## Ce qui reste incertain

- Glthread actif à l'exécution : non vérifié, seulement lu dans le code.
- Retour exact de `disk_cache_create` en mode stub.
- Présence réelle des fonctions « non » : test textuel, peut manquer des émulations.
- Projets sans dépôt identifié : freegnm (fork XOx/antrusd, pas de date), SDL2 PS4 de znullptr, raylib PS4.
- Licences non visibles : liborbis, OpenOrbis/SDL-PS4, mesa-ps4.
- Présentateur de videoout et rotation réelle : non lus.
- Pages Mojang et wiki Minecraft : toujours inaccessibles.

## Sources du second tour

- Mesa local : `tools/mesa/src/src/mesa/meson.build:103`, `tools/mesa/src/src/gallium/drivers/radeonsi/driinfo_radeonsi.h:4`, `tools/mesa/src/src/gallium/frontends/dri/dri_context.c:209`, `tools/mesa/src/src/util/disk_cache.c:24`, `tools/mesa/src/src/util/disk_cache.h:273-276`, `tools/mesa/src/meson.build:1299-1302,1938-1946,2115`, `tools/mesa/src/src/gallium/drivers/radeonsi/gfx/si_gfx_screen.c:81-120,897-900`, `tools/mesa/src/src/gallium/drivers/radeonsi/gfx/si_shader_info.c:440-470`, `tools/mesa/src/src/amd/compiler/aco_interface.cpp:76-80,376-386`, `build/mesa/config.txt`, `ps4/mesa/construire.sh`, `ps4/mesa/egl_ps4.c`, `tools/mesa/src/PORT-PROVENANCE.json`
- Docs Mesa variables : https://docs.mesa3d.org/envvars.html
- Minecraft (javap local) : `build/recherche/mc-*/` ; tableau `build/recherche/tableau_gl.tsv`
- ShadPS4 videoout : `tools/shadps4-src/src/core/libraries/videoout/` et `core/emulator_settings.h`
- freegnm : https://github.com/lateleite/freegnm
- OpenGNM : https://github.com/PS4-OpenGNM/opengnm-stack
- liborbis : https://github.com/orbisdev/liborbis
- RetroArch : https://github.com/libretro/RetroArch
- mesa-ps4 : https://github.com/orbis-ports/mesa-ps4
- OpenOrbis SDL-PS4 : https://github.com/OpenOrbis/SDL-PS4
- Wololo (raylib PS4) : cité par Wikipedia, extrait seulement
