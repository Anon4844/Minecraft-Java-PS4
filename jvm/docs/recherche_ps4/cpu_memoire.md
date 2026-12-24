# PS4 : CPU et mémoire (second tour)

Date : 2026-12-24. Étiquettes : **[lu]** = fichier local ou sortie d'outil (chemin:ligne donné) ; **[déduit]** = raisonnement sur ce qui est lu ; **[web]** = source publique en ligne ; **[NON CONFIRMÉ]** = rien de fiable trouvé.
Racine des chemins : `jvm/` du projet.

## 1. CPU Jaguar (cible LLVM `btver2`)

- **Jeu d'instructions exact [lu]** : `tools/llvm/bin/clang -march=btver2 -dM -E` définit AES, AVX, BMI, F16C, LZCNT, MOVBE, PCLMUL, POPCNT, PRFCHW, SSE à SSE4.2, SSE4A, XSAVE, XSAVEOPT. **Pas de macro** pour AVX2, FMA, BMI2 : ces trois jeux sont absents de la cible.
- **Architecture [web]** : 2 modules de 4 cœurs, sans multithreading clusterisé. L1 32 Ko instructions + 32 Ko données par cœur. L2 2 Mo par module, 16 voies, ECC, partagé par les 4 cœurs du module ; pas de L2 commun entre les deux modules [web, Wikipédia Jaguar ; Hot Chips 25 pour Kabini qui n'a qu'un module].
- **Latences du modèle de planification LLVM [lu via outil]** : `llvm-mca -mcpu=btver2` donne, en cycles (latence / débit inverse) :
  - `imulq %rbx,%rax` : 6 / 4 (1 uop)
  - `divq` 64 bits : 41 (2 uops, microcodé, non pipeliné)
  - `idivl` : 25 (2 uops)
  - `mulsd` : 4 / 2 ; `divsd` : 19 / 19
  - `addps xmm` : 3 / 1 ; `vaddps xmm` : 3 / 1
  - `vaddps ymm` : 3 / 2 (2 uops) ; `vmulps ymm` : 2 / 2 (2 uops)
  - `vmovaps ymm` depuis mémoire : 5 / 2 (2 uops) ; `vmovaps xmm` depuis mémoire : 5 / 1
  - `vcvtph2ps ymm` : 3 / 2 (2 uops)
  - **AVX 256 bits** : 2 uops et débit 2 cycles sur le modèle, donc deux moitiés 128 bits. **[déduit]** C'est le modèle LLVM, pas une mesure matérielle.
- **Modèle LLVM [web, X86ScheduleBtVer2.td sur llvm.googlesource.com]** : `LoadLatency` 5 cycles, pénalité de mauvaise prédiction 14 cycles, décodage 2 voies, tampon de 64 micro-opérations. Le modèle est dit fondé sur le guide AMD famille 16h (52128) et son annexe de latences.
- **Latence L1 et L2 mesurées** : **[NON CONFIRMÉ]**. Un forum cite environ 25 cycles load-to-use pour le L2 : source trop faible, à ne pas utiliser.
- **Coût entre modules [web]** : rien trouvé de mesuré. Le couplage inter-modules du Bulldozer (sondes, filtre) n'est pas documenté pour Jaguar. **[NON CONFIRMÉ]**
- **Cœurs pour le jeu** : la PS4 présente 6 cœurs au système via sysctl (`ps4/hotspot/systeme.c:186-188`, `HW_NCPU` = 6). Le 7e cœur a été débloqué pour les développeurs via le SDK en 2015 [web, Tom's Hardware, changelog FMOD].

## 2. HotSpot sur la famille AMD 0x16 (Jaguar)

Sources lues : `tools/jdk21u-bsd`, `tools/jdk17u-bsd`, `tools/jdk25u-bsd` (`src/hotspot/cpu/x86/vm_version_x86.cpp`, `share/compiler/`, `share/gc/`).

### 2.1 Choix faits seuls sur 0x16

- **UseAVX** : AVX1 est reconnu, AVX2 absent. `use_avx_limit = 1` (`jdk21u-bsd vm_version_x86.cpp:916`), donc `UseAVX` par défaut vaut 1 (lignes 921-926). Les drapeaux AVX2 et AVX-512 sont effacés (lignes 938-957). Les stubs qui exigent AVX2 ne sont pas utilisés.
- **Largeur vectorielle** : `max_vector_size` = 32 avec `UseAVX`=1 (`vm_version_x86.cpp:1328`). **Mais** pour une famille < 0x17, C2 ramène `MaxVectorSize` à 16 (`jdk21u-bsd vm_version_x86.cpp:1573-1574`, `jdk17u-bsd :1333-1335`, `jdk25u-bsd :1592`). **[lu]** Donc C2 n'émet pas de vecteurs 256 bits sur Jaguar. **[déduit]** Un `-XX:MaxVectorSize=32` serait sans doute écrasé par ce `FLAG_SET_DEFAULT` : à tester en retirant la ligne dans notre portage.
- **Drapeaux AMD** (`vm_version_x86.cpp:1505-1532`) : `UseAddressNop`, `UseNewLongLShift`, `UseSSE42Intrinsics` sont mis à vrai. `UseXmmLoadAndClearUpper`, `UseXmmRegToRegMoveAll`, `UseXmmI2F`, `UseXmmI2D` sont vrais car SSE4A est présent.
- **Non appliqués au 0x16** : `UseXMMForArrayCopy`, `UseUnalignedLoadStores` (seulement 0x15 et ≥0x17, lignes 1554-1575, 1580-1590), `UseFPUForSpilling` (≥0x17 seulement), `AllocatePrefetchStyle` (0x15 seulement). **[lu]**. Pour Jaguar, ces valeurs restent les défauts génériques : candidates à tester.

### 2.2 Threads de compilation et code cache

- **Nombre de CPU vu par la JVM** : 6, via `sysctl(HW_NCPU)` (`ps4/hotspot/systeme.c:186-188`). `os::active_processor_count()` reprend `_processor_count`, car le bloc FreeBSD `cpuset` est désactivé par `ps4/hotspot17/adapter.sh`. **[lu]**
- **Formule** (`tools/jdk17u-bsd/src/hotspot/share/compiler/compilationPolicy.cpp:436-449`) : `log_cpu = log2(6) = 2`, `loglog = log2(2) = 1`, `count = max(2*1*3/2, 2) = 3`. Répartition (lignes 485-488) : C1 = `count/3` = 1, C2 = 2. **[déduit]** Donc 1 thread C1 et 2 threads C2.
- **Code cache** : `ps4/main.c:35` fixe `ReservedCodeCacheSize=96m`. Par défaut en tiered, la taille est multipliée par 5 (`compilerDefinitions.cpp:296-298`). La segmentation (`SegmentedCodeCache`) n'est activée qu'à partir de 240 Mo (`compilerDefinitions.cpp:300-302`). **[déduit]** Avec 96 Mo, le code tiered reste dans un seul tas, sans segmentation.

### 2.3 Ramasse-miettes : Serial et Parallel

- **Notre portage** : `-XX:+UseSerialGC` (`ps4/main.c:29`). Le build exclut Parallel : `-DINCLUDE_PARALLELGC=0` (`ps4/hotspot17/build_hotspot.sh:17`), et le dossier `gc/parallel` est élagué (ligne 30 du même script). **[lu]**
- **Choix par défaut sans Parallel** : `gcConfig.cpp:102-105` prend Serial. **[lu]**
- **Coût de Parallel [déduit]** : compiler `gc/parallel` (60 fichiers dans `jdk17u-bsd`), passer `INCLUDE_PARALLELGC=1`, inclure `parallelArguments` (`gcConfig.cpp:38,62`). Les threads de ramasse-miettes passent alors par notre couche pthread (`ps4/hotspot/systeme.c`), **non testée** à grande échelle. Intérêt : pauses de jeune génération réparties sur 6 cœurs. Mesurer d'abord avec `-Xlog:gc` (Serial) pour savoir si les pauses valent l'effort.

### 2.4 CDS et démarrage

- **Notre build** : `-DINCLUDE_CDS=0` (`ps4/hotspot17/build_hotspot.sh:17`). Le dossier `cds` est élagué (ligne 30) et 56 fichiers référencent `INCLUDE_CDS`. **[lu]**
- **Coût [déduit]** : recompiler avec `INCLUDE_CDS=1`, générer l'archive directement sur console (`-Xshare:dump`), puis la mapper à une adresse fixe. Notre couche réserve la mémoire via `sceKernelReserveVirtualRange` (`systeme.c`), **le mappage fixe n'est pas vérifié**. Gain attendu sur le démarrage seulement, pas sur le jeu.

### 2.5 Préchauffage et grandes pages

- **Pré-touche (`-XX:+AlwaysPreTouch`)** : le commit de notre couche remet à zéro chaque morceau (`systeme.c:101`). Pré-toucher 1,5 Go au démarrage coûte donc un `memset` complet. **[déduit]** À mesurer : temps de démarrage contre à-coups.
- **Grandes pages (2 Mo)** : la couche retire `madvise` (`adapter.sh`, `r $F 's/::madvise...//'`), et rien n'indique que `UseLargePages` soit actif. Les tests de `systeme.c:135` alignent sur 2 Mo, sans lien avec HotSpot. **[NON CONFIRMÉ]** pour l'usage des grandes pages par HotSpot.

### 2.6 Options à essayer (avec la mesure)

- `-XX:UseAVX=0` contre `UseAVX=1` (défaut) : mesurer la durée d'un test de charge type cœur de jeu (boucles numériques, copies de tableaux).
- `-XX:CICompilerCount=4` (C1 1, C2 3) contre 3 : mesurer le temps jusqu'à la stabilisation du JIT (durée de la première partie).
- `-XX:ReservedCodeCacheSize=240m` : active la segmentation ; mesurer les pertes de cache et la mémoire.
- `-XX:+UseFPUForSpilling` (C2) : effet inconnu sur Jaguar, à mesurer.
- `-XX:-MaxFDLimit` et `-Xshare` : déjà traités par notre portage ou sans effet.

## 3. Mémoire

- **Constantes [lu, shadps4-src, émulateur public]** : `ORBIS_KERNEL_TOTAL_MEM` = 5248 Mo, `ORBIS_KERNEL_TOTAL_MEM_PRO` = 5888 Mo (`tools/shadps4-src/src/core/libraries/kernel/memory.h:9-10`). Mémoire flexible de base : 512 Mo (`memory.h:16`), base 64 Mo (`memory.h:15`). Direct = total - flexible (`src/core/memory.cpp:90`). **[déduit]** Environ 4,6 Go de direct (5248 - 512 Mo) et 512 Mo de flexible, en accord avec les 4,5 Go et 5 Go de 2013 [web, Digital Foundry].
- **Hôte** : `HW_PHYSMEM` = 4 Go (`ps4/hotspot/systeme.c:187`). HotSpot voit donc 4 Go au total.
- **Pages** : 16 Ko partout. `PAGE 0x4000` (`ps4/hotspot/systeme.c:11`), `Bsd::set_page_size(16384)` (`ps4/hotspot17/adapter.sh:26`), `GUEST_PAGE_BITS = 14` (`shadps4 memory.h:32`). Alignement 2 Mo pour les grands mappings côté émulateur (`memory.cpp:634`).
- **Types de mémoire [lu]** : `ORBIS_KERNEL_WB_ONION` = 0, `ORBIS_KERNEL_WC_GARLIC` = 3, `ORBIS_KERNEL_WB_GARLIC` = 10 (`tools/oo/OpenOrbis/PS4Toolchain/include/orbis/_types/kernel.h:95-97`, et `shadps4 memory.h:25-27`).
- **Usage actuel** : `ps4_commit` appelle `sceKernelAllocateDirectMemory(..., 0, ...)` (`systeme.c:92`), donc **WB_ONION**. Le tas et le code JIT sont en Onion, cohérents pour le CPU. Garlic n'est pas utilisé. **[déduit]** Un tampon GPU de sommets ou de textures passerait par Garlic, mais ce n'est pas le rôle de la JVM.
- **Limites** : `MAX_MORCEAUX` = 16384 morceaux engagés (`systeme.c:24`), refus au-delà de 16382 (`systeme.c:92`). Le suivi est fait par tableau, sous verrou.
- **Onion/Garlic, débits [web, non officiel]** : Onion ~10 Go/s, bus CPU 20 Go/s cité par un développeur de The Crew, Garlic 176 Go/s théoriques pour le GPU (140 Go/s effectifs selon WCCFtech). Ces chiffres ne se recoupent pas entièrement. **[NON CONFIRMÉ]**
- **TLB et pages 2 Mo** : **[NON CONFIRMÉ]**, rien trouvé sur le côté console.

## 4. Threads : affinité, priorités, 6 ou 7 cœurs

- **Notre code [lu]** : aucun appel `scePthreadSetprio`, `scePthreadAttrSetaffinity` ni `sched_*` dans `ps4/`. La couche remplit `cpuset_getaffinity` avec le masque 0x3f (6 cœurs) (`ps4/hotspot/include/sys/cpuset.h:6`).
- **shadps4 [lu]** : `Pthread::SetAffinity` est désactivé ("some games gets performance problems", `pthread.cpp:1097-1112`) ; le champ `prio` est stocké sans appel système (`pthread.cpp:592-594`). L'émulateur ne prouve donc pas que l'affinité aide.
- **SDK disponible [lu]** : `scePthreadAttrSetaffinity` (`tools/oo/.../libkernel.h:486`), `scePthreadSetprio` (`libkernel.h:683`), `__NR_cpuset_setaffinity` = 488 (`bits/syscall.h:351`). **Non testés** sur console.
- **7e cœur [déduit]** : passer de 6 à 7 cœurs suppose de changer `HW_NCPU` (`systeme.c:187`) et le masque (`cpuset.h:6`). La JVM dimensionnerait alors C1 et C2 autrement (formule ci-dessus). Risque : le 7e cœur est peut-être utilisé par le système ; à vérifier sur console.

## Expériences classées (gain attendu / effort)

1. **Mesurer les pauses GC avec `-Xlog:gc` sous Serial** : effort nul, donne la base avant tout changement de GC.
2. **`-XX:UseAVX=0` contre 1 et `-XX:CICompilerCount=4` contre 3** : effort faible, gain inconnu, à mesurer sur la même partie.
3. **Lever le plafond de `MaxVectorSize` (16 octets) sur 0x16** dans `vm_version_x86.cpp:1573` (ou équivalent JDK 17/25) : effort faible, gain possible sur les boucles numériques (C2 à 256 bits sur Jaguar, deux moitiés 128 bits d'après le modèle).
4. **`-XX:ReservedCodeCacheSize=240m`** : effort nul, active la segmentation ; surveiller la mémoire (heap 1 à 1,5 Go).
5. **`-XX:+AlwaysPreTouch`** : effort nul, coût au démarrage contre régularité ensuite.
6. **Passer à 7 cœurs** : effort faible côté `systeme.c`, risque de conflit avec le système ; gain CPU possible.
7. **Parallel GC** : effort élevé (60 fichiers, flags, threads sur notre couche), gain seulement si Serial pose un problème mesuré.
8. **Affinité (`scePthreadAttrSetaffinity`)** : effort moyen, gain incertain (l'émulateur a renoncé).
9. **CDS/AppCDS** : effort élevé (build et dump sur console), gain au démarrage seulement.
10. **Grandes pages** : effort élevé, gain non démontré.

## Ce qui reste incertain

- Latences L1 et L2 réelles de Jaguar, et coût inter-module : aucune mesure trouvée. Le modèle LLVM donne 5 cycles de chargement, à vérifier.
- Guide AMD 52128 et Agner Fog : non lus (PDF illisible via WebFetch).
- Effet réel de chaque option JVM sur Jaguar : tout reste à mesurer sur console.
- Mapping CDS à adresse fixe via notre couche : non vérifié.
- Valeurs 2013 de la mémoire réservée au système : non confirmées par Sony.
