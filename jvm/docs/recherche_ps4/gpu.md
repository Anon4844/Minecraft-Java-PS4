# GPU de la PS4 (Liverpool) et du PS4 Pro (Neo) : recherche documentaire

Statut : premier tour (web) et second tour (sources locales en lecture seule). Marques : **[lu]** = vu dans le fichier cité ; **[déduit]** = conclu à partir de ce qui est lu, à confirmer ; **[non confirmé]** = non vérifié.

Sources primaires AMD (PDF SI, ISA), psdevwiki et Mesa GitLab ont refusé l'accès (401/403/Anubis). Les chemins locales `tools/mesa/src/...` et `tools/shadps4-src/...` ont été lus directement. Chemins relatifs au dossier `jvm/`.

## 1. Chiffres (premier tour)

| Paramètre | PS4 (Liverpool) | PS4 Pro (Neo) | Source |
|---|---|---|---|
| Architecture | GCN 2e génération (Bonaire), « GCN 1.1 » ou « 2.0 » selon la source | « GCN 4 » dans un tableau, texte flou | [Wikipedia, AMD Liverpool](https://en.wikipedia.org/wiki/AMD_Liverpool) ; [TechPowerUp](https://techpowerup.com/gpudb/2085/playstation-4-gpu) |
| CU actives | 18 (20 sur la puce) | 36 (40 sur la puce) | [Wikipedia](https://en.wikipedia.org/wiki/AMD_Liverpool) |
| Shaders | 1152 (64 par CU) | 2304 | [Wikipedia](https://en.wikipedia.org/wiki/AMD_Liverpool) |
| Fréquence | 800 MHz | 911 MHz | [Wikipedia](https://en.wikipedia.org/wiki/AMD_Liverpool) |
| TMU / ROP | 72 / 32 | 144 / 32 | [Wikipedia](https://en.wikipedia.org/wiki/AMD_Liverpool) (gameranx : 18 TMU, à écarter) |
| FP32 | 1,843 TFLOPS | 4,19 TFLOPS | [Wikipedia](https://en.wikipedia.org/wiki/AMD_Liverpool) |
| Mémoire | GDDR5 8 Go, bus 256 bits, 176 Go/s | 8 Go + 512 Mo, 217,6 Go/s | [Wikipedia](https://en.wikipedia.org/wiki/AMD_Liverpool) |
| Files de calcul | 8 ACE x 8 files = 64 ; ring graphique HP3D réservé au système | non précisé | [eteknix](https://www.eteknix.com/playstation-4-amd-radeon-r9-290x-gpu-share-8-asynchronous-compute-engines/) ; article « Orbis GPU » (atwiki, source d'origine inconnue) : 2 rings, 10 pipes, **non confirmé** |
| LDS, wavefront | LDS 64 Ko par CU ; wavefront 64 threads ; 4 SIMD-VU de 16 voies par CU | idem | [Wikipedia GCN](https://en.wikipedia.org/wiki/Graphics_Core_Next) |
| Tailles L1, L2 | **non confirmé** | | |

## 2. Rendu hors écran : CB, relecture, barrières

### 2.1 Registres (offsets lus dans `tools/mesa/src/src/amd/registers/gfx7.json`)

Adresse = 0x28000 + index dword x 4. Toutes les entrées sont `chips: ["gfx7"]`.

| Registre | Adresse | gfx7.json |
|---|---|---|
| CB_COLOR0_BASE | 0x28C60 | ligne 5279 [lu] |
| CB_COLOR0_PITCH | 0x28C64 | 5284 |
| CB_COLOR0_SLICE | 0x28C68 | 5290 |
| CB_COLOR0_VIEW | 0x28C6C | 5296 |
| CB_COLOR0_INFO | 0x28C70 | 5302 |
| CB_COLOR0_ATTRIB | 0x28C74 | 5308 |
| CB_COLOR0_CMASK / FMASK | 0x28C7C / 0x28C84 | 5314 / 5325 |
| CB_TARGET_MASK | 0x28238 (dword 0x08E) | entrée présente |
| CB_SHADER_MASK | 0x2823C (dword 0x08F) | entrée présente |
| DB_Z_INFO | 0x28040 | ligne 2958 |
| DB_DEPTH_SIZE | 0x28058 | 2990 |
| DB_HTILE_DATA_BASE | 0x28014 | 2914 |
| DB_DEPTH_CONTROL / DB_SHADER_CONTROL | 0x28800 / 0x2880C | noms lus par index |
| PA_SC_SCREEN_SCISSOR_TL / PA_SC_VPORT_SCISSOR_0_TL | 0x28030 / 0x28250 | noms lus par index |

Champs [lu] de gfx7.json :
- **CB_COLOR0_INFO** (ligne 9093) : ENDIAN 0-1 ; FORMAT 2-6 ; LINEAR_GENERAL 7 ; NUMBER_TYPE 8-10 ; COMP_SWAP 11-12 ; FAST_CLEAR 13 ; COMPRESSION 14 ; BLEND_CLAMP 15 ; BLEND_BYPASS 16 ; SIMPLE_FLOAT 17 ; ROUND_MODE 18 ; CMASK_IS_LINEAR 19 ; FMASK_COMPRESSION_DISABLE 26.
- **CB_COLOR0_ATTRIB** (9078) : TILE_MODE_INDEX 0-4 ; FMASK_TILE_MODE_INDEX 5-9 ; FMASK_BANK_HEIGHT 10-11 ; NUM_SAMPLES 12-14 ; NUM_FRAGMENTS 15-16 ; FORCE_DST_ALPHA_1 17.
- **CB_COLOR0_PITCH** (9112) : TILE_MAX 0-10 (unité : 8 pixels) ; FMASK_TILE_MAX 20-30.
- **CB_COLOR0_SLICE** (9118) : TILE_MAX 0-21.
- **CB_COLOR0_VIEW** (9123) : SLICE_START 0-10 ; SLICE_MAX 13-23.
- **DB_Z_INFO** : FORMAT 0-1 (Z_16=1, Z_24=2, Z_32_FLOAT=3) ; NUM_SAMPLES 2-3 ; TILE_SPLIT 13-15 ; TILE_MODE_INDEX 20-22 ; TILE_SURFACE_ENABLE 29.
- **ColorFormat** : COLOR_8_8_8_8 = 10 ; **SurfaceNumber** : UNORM 0, SRGB 6, FLOAT 7 ; **SurfaceSwap** : SWAP_STD 0, SWAP_ALT 1.

Pour un RGBA8 linéaire, la valeur déduite par radeonsi est : INFO = FORMAT 10 << 2 (+ NUMBER_TYPE 0 UNORM, COMP_SWAP 0 standard). Mode de tuilage linéaire : TILE_MODE_INDEX = 8 (`DisplayLinearAligned`, `tools/shadps4-src/src/video_core/amdgpu/tiling.h:90` [lu]). Le champ LINEAR_GENERAL (bit 7) est aussi possible ; shadps4 le lit dans `regs_color.h:156`.

### 2.2 Ordre d'écriture (radeonsi, GFX6-8, [lu])

- `si_state.c:2829-2846` : 13 registres d'un bloc à partir de CB_COLOR0_BASE (BASE, PITCH, SLICE, VIEW, INFO, ATTRIB, DCC_CONTROL, CMASK, CMASK_SLICE, FMASK, FMASK_SLICE, CLEAR_WORD0, CLEAR_WORD1), puis DCC_BASE sur GFX8.
- `si_state.c:2850-2857` : CB_COLOR0_INFO remis à 0 pour les cibles inutilisées.
- `si_state.c:2716-2729` : cas des formats invalides.
- Les valeurs viennent de `ac_descriptors.c` : `cb_color_base = va >> 8` (ligne 1497) ; `cb_color_pitch = nblk_x/8 - 1` et `cb_color_slice = (nblk_x*nblk_y)/64 - 1` (1571-1572) ; TILE_MODE_INDEX de `ac_tile_mode_index` (1568, fonction en ligne 630) ; `cb_color_info` avec COMP_SWAP, BLEND_CLAMP, NUMBER_TYPE et SIMPLE_FLOAT (1465-1475) [lu].

### 2.3 Notre écriture pour un render target (gfx.c, [lu])

`ps4/gfx/gfx.c:228-232`, fonction `setTarget(mem, w, h, p, swap)` : une écriture de 6 registres à partir de 0x318 (= 0x28C60 CB_COLOR0_BASE) :
- BASE = `mem >> 8` (adresse en unités de 256 octets) ;
- PITCH = `p/8 - 1` ;
- SLICE = `p*ALIGN(h,8)/64 - 1` (cohérent avec `(nblk_x*nblk_y)/64 - 1` de radeonsi, si nblk = pixels) ;
- VIEW = 0 ;
- INFO = `10<<2 | swap<<11 | 1<<17` (COLOR_8_8_8_8, COMP_SWAP, SIMPLE_FLOAT) ;
- ATTRIB = 8 (DisplayLinearAligned).

Pas de CMASK, FMASK, DCC, CLEAR : cohérent avec le besoin. CB_TARGET_MASK est écrit à `gfx.c:333` (0x08E, `color_mask`) et CB_SHADER_MASK une fois à `gfx.c:289` (0x08F = 0xF). Pitch aligné sur 128 pixels pour l'écran (`gfx.c:188`) et sur 64 pour les textures (`gfx.c:85-112`). Base alignée 256 octets (`gfxTexCreate`, `ALIGN(...,256)`) [lu].

Profondeur à l'écran (`gfx.c:275-281`, [lu]) : `DB_Z_INFO` = `3 | 2<<13 | 2<<20` (Z_32_FLOAT, TILE_SPLIT 2, TILE_MODE_INDEX 2) ; DB_STENCIL_INFO 0 ; DB_Z_READ_BASE = DB_Z_WRITE_BASE = `depth >> 8` ; DB_DEPTH_SIZE = `(pitch/8-1) | (dh/8-1)<<11` ; DB_DEPTH_SLICE = `pitch*dh/64-1`. DB_HTILE non écrit [déduit : HTILE désactivé]. Les noms de champs DB_DEPTH_SIZE à confirmer dans gfx7.json.

### 2.4 Relecture : événements et barrières

**Notre séquence (`gfx.c:523-528`, [lu]) :**
1. `EVENT_WRITE` (PKT3 0x46) : event PS_PARTIAL_FLUSH (16, gfx7.json:886) avec event index 4 (`CsVsPsPartialFlush` dans `tools/shadps4-src/src/video_core/amdgpu/pm4_cmds.h:416`).
2. `ACQUIRE_MEM` (PKT3 0x58, 6 mots) : CP_COHER_CNTL = `1<<6 | 1<<22 | 1<<23 | 1<<25` = CB0_DEST_BASE_ENA + TCL1_ACTION_ENA + TC_ACTION_ENA + CB_ACTION_ENA (bits lus dans gfx7.json, entrée CP_COHER_CNTL ligne 9391) ; taille `~0`, base 0, poll 10.

**Ce que fait radeonsi (lu) :**
- `si_barrier.c:355-362` : CB flush meta = event `FLUSH_AND_INV_CB_META` (46) pour CMASK/FMASK/DCC ; DB meta = event `FLUSH_AND_INV_DB_META` (44) pour HTILE.
- `si_barrier.c:454-456` : sur GFX6-8, un CP_COHER_CNTL.DEST_BASE attend l'inactivité : SURFACE_SYNC/ACQUIRE_MEM doit être le dernier.
- `si_barrier.c:463-466` : invalidation L1 et L2 = TC_ACTION_ENA + TCL1_ACTION_ENA ; `si_barrier.c:470-480` : GFX6-7 n'ont pas de write-back L2 (`TC_WB_ACTION_ENA` ignoré, WB seulement GFX8+).
- Pour la profondeur : `DB_ACTION_ENA` (bit 26) et `DB_DEST_BASE_ENA` (bit 14), plus `FLUSH_AND_INV_DB_DATA_TS` (43) ou `DbCacheFlushAndInv` (42 dans pm4_cmds.h:394).

**Côté shadps4 (lu) :** `tools/shadps4-src/src/video_core/amdgpu/liverpool.cpp:828-831` : `AcquireMem` est ignoré (`break`). Sa synchronisation des render targets passe par le rasterizer (`OnFence` à `liverpool.cpp:741-745` pour EVENT_WRITE_EOP). Il ne traite pas le même chemin que nous.

**Ordre conseillé [déduit]** : fin des draws dans la cible → `EVENT_WRITE` CB_META (46) si CMASK/FMASK/DCC utilisés (pas notre cas) → `ACQUIRE_MEM` avec CB_ACTION + TC_ACTION + TCL1 → draws de lecture. Si la profondeur est relue : ajouter DB_ACTION et l'événement 44 avant l'ACQUIRE_MEM.

**Piège de profondeur** : aucun chemin de relecture de la profondeur dans notre code. Une relecture passerait par DB_Z_READ_BASE, avec la même séquence de flush DB.

### 2.5 Ce que nous faisons (gfx.c:532-561, [lu])

`gfxCopyToTex` copie l'écran vers une texture linéaire : drawnToReadable() ; setTarget(texture) ; draw quad avec SCREEN comme texture ; drawnToReadable() ; setTarget(écran). Deux barrières complètes et deux `setTarget` par copie.

## 3. Descripteurs

### 3.1 V# (buffer), écrit dans `bufferDesc` (`gfx.c:80-85`, [lu])
- mot 0 : adresse basse (`addr`) ;
- mot 1 : adresse haute | `stride << 16` ;
- mot 2 : NUM_RECORDS (`count`) ;
- mot 3 : `4 | 5<<3 | 6<<6 | 7<<9 | nfmt<<12 | dfmt<<15` (DST_SEL XYZW = R G B A, NUM_FORMAT, DATA_FORMAT).

Appel des constantes de shader (`gfx.c:395-398`) : stride 16, count 4 (64 octets), dfmt 14 (32_32_32_32), nfmt 7 (FLOAT).

Cohérence : `ac_descriptors.c:814-830` (`ac_build_buffer_descriptor`) a la même structure (mot 0 base, mot 1 base hi + stride, mot 2 taille, mot 3 DST_SEL/format). Positions exactes des champs de mot 3 non vérifiées dans radeonsi [non confirmé].

### 3.2 T# (texture), écrit dans `textureDesc` (`gfx.c:131-139`, [lu])
- mot 0 : `base >> 8` ;
- mot 1 : `base >> 40 | 10 << 20` (DATA_FORMAT 8_8_8_8, NUM_FORMAT UNORM) ;
- mot 2 : `(w-1) | (h-1)<<14 | 4<<28` ; le champ de bits 28-31 est à confirmer ;
- mot 3 : DST_SEL (4,5,6 ; pour SCREEN 6,5,4) `| 7<<9 | 8<<20 | 9<<28` : TILING_INDEX = 8 (linéaire) ; **9<<28 à vérifier** (champ TYPE ?) ;
- mot 4 : `(pitch-1)<<13` ;
- mots 5-7 : 0.

### 3.3 S# (échantillonneur), `gfx.c:383-388` et `gl.c:483-486`, [lu]
- mot 0 : CLAMP_X = 2 (bits 0-2), CLAMP_Y = 2 (bits 3-5) ; `clamp` vaut 2 (CLAMP_LAST_TEXEL) [déduit de SI] ;
- mot 2 : XY_MAG_FILTER = 1 (bits 20-21) et XY_MIN_FILTER = 1 (bits 22-23) = bilinéaire.
- Aucun mipmap (niveaux : `gl.c:637` n'accepte que level 0), aucune anisotropie.

### 3.4 Emplacements dans le bloc de données (`glsl/glsl.h:27-29`, [lu])
`GLSL_T_CONST = 0` (V# des constantes), `GLSL_T_ATTR(i) = 4 + 4i` (V# d'attribut), `GLSL_T_TEX(i) = 68 + 12i` (T# sur 8 mots, puis S# sur 4).

## 4. Instructions (traducteur `ps4/glsl/gcn.c`, [lu])

- **Constantes uniformes** (`gcn.c:226-241`) : S_LOAD_DWORDx4 du V# (opcode SMRD 2) puis `smrd(8+t, r, cst, i)` = S_BUFFER_LOAD_DWORD{,X2,X4,X8,X16} avec décalage `i` en dwords. Regroupement par puissances de 2 (t = 4..0). Limite : 72 SGPR (`gcn.c:~236`). **[non confirmé]** : la limite de 255 dwords du décalage immédiat SMRD n'est pas traitée dans les lignes lues.
- **Descripteurs** (`gcn.c:158, 270`) : S_LOAD_DWORDx8 (T#) puis x4 (S#), S_LOAD_DWORDx4 (V# d'attribut).
- **Échantillonnage MIMG** (`gcn.c:136-161`) : mot 0 = `0xF0000000 | opcode<<18 | dmask<<8` ; mot 1 = `vaddr | vdata<<8 | (srsrc/4)<<16 | (ssamp/4+2)<<21`. Opcodes (`gcn.c:151-156`) : 32 = IMAGE_SAMPLE, 36 = IMAGE_SAMPLE_L, 37 = IMAGE_SAMPLE_B, 39 = IMAGE_SAMPLE_LZ, 14 = IMAGE_GET_RESINFO, 0 = IMAGE_LOAD (texelFetch avec LOD constant nul), 1 = IMAGE_LOAD_MIP ; +16 pour les variantes avec décalage. **Numéros SI [déduit]** : à confirmer dans l'ISA.
- **Absent** : IMAGE_SAMPLE_D (gradient explicite). `textureGrad` est refusé (`glsl/calcul.c`, branche `Grad`). `dFdx`, `dFdy`, `fwidth` sont refusés (`glsl/calcul.c:532`).
- **Texture implicite** : `calcul.c:~477` choisit TEX_AUTO en PS et TEX_ZERO en VS (LOD 0).

## 5. Dérivées, WQM, mipmaps, anisotropie

- `gcn.c:212` : une texture TEX_AUTO ou TEX_BIAS met `wqm = 1` ; `gcn.c:~229-230` sauvegarde EXEC (S_MOV_B64) puis S_WQM_B64 EXEC. Ainsi les quads de 2x2 pixels sont pleins, ce qui fournit les dérivées implicites. [lu pour le code ; numéros d'opcodes SOP1 déduits]
- Pour implémenter dFdx dans le traducteur : différence entre voisins de quad, par DPP `quad_perm` (VOP DPP, absent de notre code). **[non confirmé]** : numéros et encodage DPP sur GFX7 à lire dans l'ISA.
- Mipmaps : non (gl.c:637 ignore les niveaux > 0, pas de bits de filtre mip dans S#). Anisotropie : non (`gl.c:656-659` ne gère que MAG, MIN, WRAP).

## 6. Performances (lu et déduit)

- `gfx.c:322-345` : chaque `gfxDraw` ré-émet l'état complet (`etats`, descripteurs, `sh`). radeonsi n'émet que les registres modifiés (`si_state.c:158, 1164` : `radeon_opt_set_context_reg`).
- Deux barrières complètes par `gfxCopyToTex` (`gfx.c:552, 558`), avec invalidation L2 (`TC_ACTION_ENA`) à chaque fois. radeonsi regroupe les drapeaux de barrière dans `si_barrier.c` et n'émet qu'une fois.
- Textures linéaires (`gfxTexCreate`) : pas de tuilage, donc moins de localité pour l'échantillonnage. **[déduit, à mesurer]**.
- Calcul asynchrone : aucun dispatch ACE dans gfx.c lu ; **[non confirmé]** pour le reste du code.
- Mesa GFX6-7 : pas de write-back L2, seulement des invalidations (`si_barrier.c:470-480`).

## 7. Procédure : framebuffer hors écran dans notre `gl.c`

**Constat (lu)** :
- `ps4/lwjgl3/ecran_gl.c:13` : `suivre()` met `gl_muet = 1` dès qu'un FBO non écran est lié. Les draws vers un FBO sont donc **supprimés** (`gl.c:261` submit, `gl.c:343` contrôle de dessin).
- `ecran_gl.c:48-52` : `glFramebufferTexture2D` ne garde qu'un FBO de taille écran (`ecran_fb`, `gl_tex_ecran`). Les draws qui échantillonnent cette texture sont sautés (`gl.c:261`, `gl.c:343`) : la texture reçoit son contenu par `glCopyTexSubImage2D` → `gfxCopyToTex`.
- `glBlitFramebuffer` est vide (`ecran_gl.c:54`).

**Étapes proposées** :
1. `ps4/gfx/gfx.c` : ajouter `gfxBindTarget(int tex)` et `gfxUnbindTarget()` autour de `setTarget(textures[tex].mem, w, h, pitch, 0)` (même motif que `gfxCopyToTex`, `gfx.c:553`). Avant de changer la cible, appeler `drawnToReadable()` (`gfx.c:523`).
2. `gfx.c` : viewport du FBO, calqué sur `gfx.c:556` (y inversé par rapport à la hauteur de la texture) ; tenir compte de `target_w`/`target_h` (`gfx.c:229`).
3. Profondeur : soit une zone DB dédiée allouée comme les textures (même motif que `depth`, `gfx.c:275-281`), soit désactiver le test (`gfx.c:336`, `ctx1(0x200, …)`) pour le premier essai.
4. `ps4/lwjgl3/ecran_gl.c` : garder `fb[lie].couleur` (déjà renseigné à la ligne 50) comme texture cible. Retirer la coupure `suivre()` pour les FBO qui ont une texture.
5. `ps4/gl/gl.c:261` et `gl.c:343` : avant `gfxDraw`, si la cible liée est un FBO avec texture, appeler `gfxBindTarget(texs[...].gfx)` ; après, `gfxUnbindTarget()`. Ne pas le faire quand le FBO est l'écran.
6. `ps4/gl/gl.c:496` (`gl_Clear`) : `gfxClear` agit sur la cible courante ; l'appeler dans le même cadre que le bind.
7. Après les draws dans la cible : `drawnToReadable()`, plus DB_ACTION et événement 44 si la profondeur est relue (voir 2.4).
8. Une fois la relecture en place, supprimer les branches `gl_tex_ecran` et `gl_muet` pour les FBO.

**Risques** : alignement de base 256 octets (déjà vrai pour `gfxTexCreate`) ; pitch multiple de 8 pixels (vrai, 64) ; cohérence de `textures[tex].h` avec la hauteur réelle pour la slice ; double `setTarget` à chaque bascule (coût) ; le test sur un jeu réel n'a pas été fait ici.

## Sources

Locales (lecture seule) :
- `tools/mesa/src/src/amd/registers/gfx7.json` : registres CB/DB, CP_COHER_CNTL, DB_Z_INFO, ColorFormat, SurfaceNumber, EventType (lignes citées ci-dessus).
- `tools/mesa/src/src/gallium/drivers/radeonsi/si_state.c` : 158, 1164, 2716-2729, 2770-2857.
- `tools/mesa/src/src/gallium/drivers/radeonsi/si_barrier.c` : 330-500, 820-840.
- `tools/mesa/src/src/amd/common/ac_descriptors.c` : 630, 814-830, 1262-1300, 1465-1475, 1497, 1568-1572.
- `tools/shadps4-src/src/video_core/amdgpu/` : tiling.h:81-93, regs_color.h:117-260, pm4_cmds.h:372-402, 411-420, 422-460, 516-540, pm4_opcodes.h:46-55, liverpool.cpp:700-760, 828-831.
- Projet : `ps4/gfx/gfx.c`, `ps4/gl/gl.c`, `ps4/lwjgl3/ecran_gl.c`, `ps4/glsl/gcn.c`, `ps4/glsl/calcul.c`, `ps4/glsl/glsl.h`.

Web (premier tour) : [Wikipedia AMD Liverpool](https://en.wikipedia.org/wiki/AMD_Liverpool), [Wikipedia GCN](https://en.wikipedia.org/wiki/Graphics_Core_Next), [TechPowerUp](https://techpowerup.com/gpudb/2085/playstation-4-gpu), [eteknix](https://www.eteknix.com/playstation-4-amd-radeon-r9-290x-gpu-share-8-asynchronous-compute-engines/), [shadPS4](https://github.com/shadps4-emu/shadPS4) (pas de détail GPU), [GPUOpen machine-readable ISA](https://gpuopen.com/machine-readable-isa/) (pas de GCN).

## Ce qui nous sert tout de suite

1. Notre « rendu hors écran » n'existe pas : les draws vers un FBO sont supprimés (`ecran_gl.c:13`). La seule relecture est la copie écran → texture (`gfxCopyToTex`). Commencer par la procédure section 7, étapes 1 à 5.
2. Pour une cible RGBA8 linéaire, les 6 registres de `setTarget` sont corrects (lus contre gfx7.json et radeonsi).
3. Relecture : PS_PARTIAL_FLUSH + ACQUIRE_MEM avec CB_ACTION | TC_ACTION | TCL1 (`gfx.c:523-528`) est le bon motif. Ajouter DB si la profondeur est relue.
4. Les draws refont tout l'état : passer à une mise à jour seulement quand la valeur change. C'est le gain le plus simple.
5. Les dFdx, textureGrad et mipmaps manquent. Sans dFdx, le mode WQM suffit pour les textures implicites.
6. Vérifier le mot 3 de T# (`9<<28`) et le mot 2 (`4<<28`) dans l'ISA avant de les toucher.

## Incertitudes

- Numéros d'opcodes MIMG et SMRD (section 4) : déduits, pas lus dans l'ISA.
- Champs T# (mots 2, 3, 4) : valeurs lues dans le code, positions non confirmées.
- Champs DB_DEPTH_SIZE et DB_Z_READ_BASE : non confirmés dans gfx7.json.
- Limite de 255 dwords SMRD pour les uniformes : non vérifiée.
- Tuilage (tables TILE_MODE_INDEX de GFX7) : non lu dans `ac_surface.c`.
- Aucune console ni compilation touchée ; rien n'a été testé.
