# Matrice de symboles : PS4 vs besoins d'une JVM et de Minecraft Java

Ce rapport a été généré à partir des dépôts `ps4sdk` (psxdev) et `OpenOrbis-PS4-Toolchain`, clonés en lecture seule. Les données détaillées sont dans `matrice_symboles_ps4_jvm.csv`.

## Méthode et limites

- **« présent »** signifie que le symbole est **déclaré** dans un header du SDK (`ps4sdk/include`, `ps4sdk/core`, `openorbis/include`, `openorbis/src`). Cela ne prouve pas que la fonction est **implémentée** ni qu'elle fonctionne sur la console.
- Pour `ps4sdk`, les fonctions libc sont des stubs résolus à l'exécution sur le firmware (README : firmware ~1.76 supporté). Leur présence dans le dépôt ne garantit donc rien sans console compatible.
- Les headers tiers (`stb/`, `tests/`, `third_party/`) sont exclus. Une première passe les avait inclus à tort (`glGenVertexArrays` n'était trouvé que dans un test de `stb`).
- Le « besoin » est une liste de symboles usuels d'une JVM HotSpot et de LWJGL 3 / OpenAL. Elle n'a pas été vérifiée contre une build réelle de JVM.

## Résultats par domaine

| Domaine | Déclarés | Total | Lecture |
|---|---|---|---|
| JVM : threads | 20 | 21 | `pthread_setname_np` absent (non bloquant) |
| JVM : mémoire | 12 | 12 | `mmap`/`mprotect` déclarés, mais PROT_EXEC pour le JIT non garanti |
| JVM : signaux | 7 | 7 | Déclarés (NPE, stack overflow) |
| JVM : temps | 8 | 8 | OK |
| JVM : liaison dynamique (dlopen) | 4 | 4 | OK (JNI) |
| JVM : fichiers | 21 | 21 | OK |
| JVM : réseau | 23 | 23 | OK (multijoueur, auth) |
| JVM : divers | 17 | 17 | OK |
| OpenGL 3.3 core (LWJGL) | 22 | 24 | Headers GLES2 seulement. Manquent `glGenVertexArrays` et `glBindVertexArray` (GL 3.0+, requis par Minecraft) |
| Fenêtre / input (GLFW, SDL) | 0 | 6 | Aucun header. Il faudrait une couche maison ou le pad PS4 |
| OpenAL | 0 | 8 | Aucun header. Il faut remplacer par `sceAudioOut` |
| GNM (GPU natif) | 6 | 6 | Déclarés dans `GnmDriver.h` (API bas niveau) |
| Audio PS4 (`sceAudioOut`) | 3 | 3 | OK |
| Manette PS4 (`scePad`) | 4 | 4 | OK |

## Conclusion

- **Système, fichiers, réseau, threads** : la plupart des symboles sont déclarés. Le risque principal est leur implémentation sur le firmware cible, pas leur absence.
- **Graphique** : c'est le point bloquant. Les headers donnent GLES2, pas OpenGL 3.3 core. Minecraft Java via LWJGL a besoin de VAO, qui n'existent pas en GLES2. Il faudrait une couche de traduction OpenGL vers GNM, ou un rendu logiciel.
- **Audio** : OpenAL n'existe pas. Il faut écrire une couche sur `sceAudioOut`.
- **Fenêtre et entrées** : pas de GLFW ni de SDL dans les SDK. Il faut tout écrire via les APIs PS4 (`scePad`, sortie vidéo).
- **JVM** : aucune JVM n'est portée. Les symboles POSIX étant présents, le travail porte sur la compilation et l'adaptation de HotSpot ou d'une JVM plus légère, avec une génération de code (JIT) à vérifier.

Ce qu'il faudrait vérifier avec une console compatible, qui n'a pas été fait ici : l'implémentation réelle de `pthread_create`, `mmap` avec PROT_EXEC et `dlopen` sur le firmware cible.
