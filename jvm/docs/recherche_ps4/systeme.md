# Recherche PS4 : matériel, son, manette, clavier, veille (2e passe)

Légende : **[LU chemin:ligne]** lu dans nos fichiers ou dans tools/. **[LU URL]** source publique. **[DÉDUIT]** raisonnement à partir de ce qui est lu. **[MESURÉ]** fait rapporté par le coordinateur, non revérifié ici. **[NON CONFIRMÉ]** rien de fiable trouvé.

Chemins relatifs à `jvm/`. `tools/shadps4-src` = source shadPS4 ; `tools/oo` = OpenOrbis.

## 0. Correction : nos consoles

- **[MESURÉ]** Nos deux consoles tournent en 12.00 et 14.00 avec GoldHEN, et ça marche. La version précédente de ce document (« PPPwn seul, firmware ≤ 11.00 ») décrivait seulement l'état public. Il ne s'applique pas à nos consoles. Je n'ai rien revérifié sur console.
- **[LU URL]** Wololo (mai 2024) : PPPwn, jusqu'à 11.00 inclus, donne GoldHEN : https://wololo.net/2024/05/16/ps4-jailbreak-the-status-for-firmwares-11-02-11-50-and-above/
- **[NON CONFIRMÉ]** la méthode exacte utilisée pour 12.00 et 14.00 (aucune source publique fiable trouvée).

## 1. Matériel (Fat, Slim, Pro)

- **[LU URL]** Sony : CPU Jaguar 8 cœurs ; GPU 1,84 TFLOPS (Fat/Slim), 4,20 TFLOPS (Pro) ; RAM 8 Go GDDR5 ; HDMI HDR ; 2 ports USB 3.1 (Fat/Slim), 3 (Pro) : https://www.playstation.com/en-us/ps4/tech-specs/
- **[LU URL]** Wikipédia : 18 CU / 1 152 cœurs (Fat/Slim), 36 CU à 911 MHz (Pro) ; CPU 1,6 GHz (Pro 2,13 GHz) ; 176 Go/s (Fat/Slim), 217,6 Go/s (Pro) ; Pro : +1 Go DDR3 système, 5,5 Go pour les jeux contre 5 Go : https://en.wikipedia.org/wiki/PlayStation_4_technical_specifications
- **[LU URL]** Slim (CUH-2000) : gravure 16 nm (contre 28 nm), 165 W ; Pro 310 W ; même GPU, CPU, RAM que le Fat : https://en.wikipedia.org/wiki/PlayStation_4_technical_specifications ; https://www.backmarket.com/en-us/c/playstation/ps4-models
- **[DÉDUIT]** Fat et Slim ont le même comportement CPU, GPU et RAM. Le Pro a 2 fois plus de CU. Le GCN exact est incertain (sources contradictoires, GCN 1.1 ou 2) : **[NON CONFIRMÉ]**.

## 2. Vidéo

- **[LU URL]** Pro : 4K/HDR ; un téléviseur sans HDCP 2.2 peut limiter à 1080p. Format HDMI « Enhanced » pour le 4K : https://www.sony.ca/en/electronics/support/articles/00170959
- **[NON CONFIRMÉ]** résolutions de sortie Fat et Slim.
- **[LU chemin]** `tools/shadps4-src/src/core/libraries/videoout/` existe. Non étudié dans cette passe.
- **[DÉDUIT]** Viser 1080p. Ne pas compter sur le 4K hors Pro.

## 3. Audio (sceAudioOut)

API OpenOrbis :
- **[LU tools/oo/OpenOrbis/PS4Toolchain/include/orbis/AudioOut.h:33]** `sceAudioOutOpen(userId, port, index, length, sample_rate, param_type)`.
- **[LU tools/oo/.../include/orbis/AudioOut.h:36]** `sceAudioOutOutput(handle, buffer)`.
- **[LU tools/oo/.../include/orbis/_types/audio_out.h:5-8]** port `ORBIS_AUDIO_OUT_PORT_TYPE_MAIN = 0`.
- **[LU tools/oo/.../include/orbis/_types/audio_out.h:10-15]** formats : `S16_MONO = 0`, `S16_STEREO = 1`, `FLOAT_MONO = 3`, `FLOAT_STEREO = 4`.
- **[LU tools/oo/.../include/orbis/user.h:10]** `ORBIS_USER_SERVICE_USER_ID_SYSTEM = 0xFF`.

Notre code :
- **[LU ps4/son/son.h:5-7]** `SON_HZ 48000`, `SON_BLOC 512` (commentaire « 10,7 ms »), `SON_VOIX 64`.
- **[LU ps4/son/son_ps4.c:44-47]** chargement de `libSceAudioOut.sprx` si `sceAudioOutOpen` absent, via `sceKernelLoadStartModule`.
- **[LU ps4/son/son_ps4.c:49-55]** `aOpen(0xFF, 0, 0, SON_BLOC, SON_HZ, 1)` : utilisateur système, port MAIN, index 0, 512 échantillons, 48 kHz, S16 stéréo. Cohérent avec les en-têtes OpenOrbis.
- **[DÉDUIT]** Un bloc de 512 échantillons à 48 kHz = 10,7 ms. Avec un double tampon, la latence est de l'ordre de 20 ms (à mesurer).
- **[NON CONFIRMÉ]** granularité minimale et maximale acceptées par la PS4. Les seuls chiffres trouvés (64 à 65472) viennent de la doc PS Vita : https://docs.vitasdk.org/audioout_8h.html
- **[LU tools/shadps4-src/src/core/libraries/libs.cpp:132]** shadPS4 enregistre `libSceAudioOut.sprx`, mais **le dossier `audio/` n'existe pas dans cette copie** de `libraries/` (contenu : gnmdriver, kernel, libs.*, network, pad, videoout, error_codes.h). L'implémentation shadPS4 de sceAudioOut n'est donc pas lue ici.
- **[NON CONFIRMÉ]** formats HDMI (LPCM, Dolby) de la PS4 : la page Sony trouvée concerne la PS3 (https://www.sony.ca/en/electronics/support/audio-video/articles/00198507). Ne pas l'appliquer à la PS4.

## 4. Manette DualShock 4 (ScePadData)

Structure OpenOrbis :
- **[LU tools/oo/.../include/orbis/_types/pad.h:68-72]** `OrbisPadTouch` (x, y, id, reserve).
- **[LU tools/oo/.../_types/pad.h:83-98]** `OrbisPadData` : buttons, sticks, analog, `vec_float4 quat`, `vec_float3 vel`, `vec_float3 acell`, `OrbisPadTouchData touch`, `connected`, `timestamp` (u64), `ext[16]`, `count`, `unknown[15]`.
- **[LU tools/oo/.../_types/pad.h:101-120]** `OrbisPadColor` (barre lumineuse RGBA), `OrbisPadVibeParam` (moteurs), `OrbisPadExtParam`.
- **[LU tools/oo/.../include/orbis/Pad.h:23-34]** `scePadOpen`, `scePadOpenExt`, `scePadResetLightBar`, `scePadSetLightBar`, `scePadSetVibration`.

shadPS4 (structure de référence, plus détaillée) :
- **[LU tools/shadps4-src/src/core/libraries/pad/pad.h:16-22]** `ORBIS_PAD_MAX_TOUCH_NUM = 2`, `ORBIS_PAD_MAX_DATA_NUM = 64`, ports : standard 0, spécial 2, télécommande 16.
- **[LU .../pad/pad.h:161-172]** `OrbisPadTouch` (x, y u16 ; id u8 ; reserve[3]) et `OrbisPadTouchData` (touchNum u8, reserve[3], time u32, touch[2]), soit 24 octets.
- **[LU .../pad/pad.h:182-198]** `OrbisPadData` : buttons u32, stick gauche/droit, analogButtons (l2, r2), `orientation` (quaternion), **`acceleration` (ligne 188), `angularVelocity` (ligne 189)**, touchData (190), connected (191), timestamp u64, extensionUnitData, connectedCount.
- **[LU .../pad/pad.h:236-257]** `OrbisPadOpenParam` (8 octets), `OrbisPadLightBarParam` (r, g, b), `OrbisPadVibrationParam` (largeMotor, smallMotor).
- **[LU .../pad/pad.cpp:308-320]** `scePadOpen` : refuse si non initialisé, `userId < 0`, ou doublon `(userId, type, index)`.
- **[LU .../pad/pad.cpp:432-445]** `scePadRead(handle, data, num)` : `num` entre 1 et 64.
- **[LU .../pad/pad.cpp:468-472]** `scePadReadState` appelle `scePadRead(...,1)` : renvoie les données complètes (pas seulement les boutons, contrairement à la doc OpenOrbis `Pad.md`).
- **[LU .../pad/pad.cpp:352-355]** `scePadOpenExt` redirige vers `scePadOpen`, sans extension.

Notre code :
- **[LU ps4/gl/pad_jni.c:15-23]** `PadData` : buttons u32, lx ly rx ry l2 r2 pad[2], `quat[4]`, `vel[3]`, `acc[3]`, `touch[24]`, `connected`. La taille et les décalages (quaternion à 12, touch à 52, connected à 76) concordent avec la structure shadPS4, **mais les noms ne concordent pas** : notre `vel` est au décalage 28, qui est `acceleration` chez shadPS4 (ligne 188) et `vel` chez OpenOrbis. **[NON CONFIRMÉ]** lequel est juste : à trancher sur console (lire un capteur au repos : la gravité doit apparaître sur l'axe qui pèse).
- **[LU ps4/gl/pad_jni.c:31-34]** `scePadOpen(user, 0, 0, NULL)`, repli sur `scePadGetHandle`.
- **[LU ps4/gl/pad_jni.c:47]** `p.d.buttons >> 31` sert de condition d'exclusion, sans commentaire. **[NON CONFIRMÉ]** sa signification.
- **[LU ps4/lwjgl3/fenetre.c:11,228,242]** le curseur de menu lit la manette (`padLire`, `padPointeur`).
- **[DÉDUIT]** Notre code lit les boutons, les sticks, la connexion et le tactile. Il n'utilise ni la barre lumineuse, ni la vibration, ni le gyroscope (`grep` sur `ps4/gl/pad_jni.c` : aucune occurrence).
- **[LU URL]** DS4 : accéléromètre, gyroscope, barre lumineuse, pavé tactile, haut-parleur, prise casque 3,5 mm (Sony, TechRadar).
- **[NON CONFIRMÉ]** paramètres physiques de la vibration (un seul rapport cite une « vibration améliorée »).

Plusieurs manettes et écran partagé :
- **[LU tools/oo/.../include/orbis/_types/user.h:6-8]** 4 utilisateurs connectés au maximum (16 enregistrés).
- **[DÉDUIT]** 2 à 4 joueurs en écran partagé sont possibles au niveau utilisateur. Chaque utilisateur peut ouvrir un handle pad (`scePadOpen(userId, type, index)`, pad.cpp:308).
- **[NON CONFIRMÉ]** nombre maximal de manettes simultanées dans shadPS4 : aucune constante trouvée dans `src/`.

## 5. Utilisateurs

- **[LU tools/oo/.../include/orbis/UserService.h:13,16]** `sceUserServiceGetInitialUser`, `sceUserServiceGetLoginUserIdList`.
- **[LU ps4/gl/pad_jni.c:30-32]** on appelle `sceUserServiceInitialize` puis `sceUserServiceGetInitialUser`.

## 6. Clavier virtuel (sceImeDialog)

- **[LU tools/oo/.../include/orbis/ImeDialog.h:29]** `sceImeDialogInit(const OrbisImeDialogSetting*, OrbisImeSettingsExtended*)` ; :27 `GetStatus` ; :39 `Term`.
- **[LU tools/oo/.../include/orbis/_types/ime_dialog.h:160-177]** `OrbisImeDialogSetting` : userId, type, langues, bouton, filtre, option, maxTextLength, buffer wchar_t, posx/posy (float), alignements, placeholder, title.
- **[LU tools/shadps4-src/src/core/libraries/libs.cpp:168]** shadPS4 enregistre `libSceImeDialog.sprx`, mais le dossier `ime/` n'existe pas dans cette copie.
- **[DÉDUIT]** Notre code n'appelle pas le clavier virtuel (aucune occurrence dans `ps4/`). Si nous en avons besoin (saisie de pseudo, de serveur), il faudra écrire l'appel à partir de l'en-tête OpenOrbis, sans preuve de fonctionnement sur shadPS4.

## 7. Clavier et souris USB

- **[LU tools/shadps4-src/src/core/libraries/libs.cpp:163]** `libSceUsbd.sprx` est enregistré, mais le dossier `usbd/` est absent de cette copie.
- **[NON CONFIRMÉ]** support clavier et souris USB pour homebrew. Notre code n'utilise pas de clavier : le menu passe par la manette (`ps4/lwjgl3/fenetre.c`).

## 8. Disque, USB externe, sauvegardes

- **[LU URL]** disque 500 Go ou 1 To (fiche Sony).
- **[LU tools/shadps4-src/src/core/libraries/libs.cpp:139]** `libSceSaveData.sprx` est enregistré. Dossier `save_data/` absent de cette copie. En-tête OpenOrbis présent : `tools/oo/.../include/orbis/_types/save_data.h` (non lu).
- **[NON CONFIRMÉ]** formats de système de fichiers USB acceptés, et taille utile des sauvegardes.

## 9. Mise en veille, reprise, température, ventilateur

- **[LU tools/shadps4-src/src/core/libraries/libs.cpp:128]** `libSceSystemService.sprx` est enregistré, dossier absent dans cette copie.
- **[LU URL]** consommation : Slim 165 W, Pro 310 W. Le Slim est plus silencieux (https://www.digitaltrends.com/gaming/ps4-vs-ps4-slim/).
- **[NON CONFIRMÉ]** mise en veille et reprise pour homebrew, températures, régime du ventilateur.

## 10. Ce qui n'a pas été fait dans cette passe

- Lecture de `videoout/`, `save_data/`, `usbd/`, `ime/`, `audio/`, `system/` : absents, ou non lus.
- Aucune compilation, aucun essai sur console.

## Ce qui nous sert tout de suite

1. Pad : confirmer la position de `acceleration` et `angularVelocity` sur console (pad_jni.c:15-23 contre pad.h:188-189). C'est le seul désaccord de structure trouvé.
2. Audio : nos réglages (48 kHz, S16 stéréo, bloc 512) sont cohérents avec les en-têtes OpenOrbis. Mesurer la latence réelle.
3. Écran partagé : 4 utilisateurs maximum (user.h:6). Ouvrir un handle par utilisateur.
4. Clavier virtuel : pas utilisé. À écrire d'après `ImeDialog.h` si un besoin apparaît.
5. Firmware : nos consoles 12.00 et 14.00 avec GoldHEN sont **[MESURÉ]**. Ne rien en déduire pour d'autres consoles sans vérification.
