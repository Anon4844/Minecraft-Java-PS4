<img src="images/logo.png" alt="" width="120">

# Atelier Minecraft PS4

[English](README.md) · **Français** · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [العربية](README.ar.md) · [Deutsch](README.de.md) · [Español](README.es.md)

Minecraft Java Edition qui tourne entièrement sur une PS4, en homebrew. Aucun ordinateur n'est nécessaire pour jouer.

Projet de Jems - L'Archiviste, sous licence GPL-2.0 ou ultérieure.

![Accueil du launcher](images/launcher-accueil.png)

## Ce que c'est

Le jeu et le launcher s'exécutent sur la console :

- un launcher écrit en C, piloté à la manette ;
- une machine virtuelle Java avec compilation à la volée (Java 8, 17, 21 et 25) ;
- une traduction d'OpenGL vers la puce graphique de la PS4 ;
- le pilote Mesa, utilisé d'office à partir de Minecraft 1.21.2, et en secours quand un shader est refusé.

Le paquet (PKG) ne contient aucun fichier de Minecraft. Le launcher les télécharge chez Mojang.

## Ce qui marche

- Créer, lancer et supprimer des instances, présentées en grille ou en carrousel.
- Choisir la version de Minecraft et le chargeur de mods.
- Chercher et installer des mods, des shaders, des packs de ressources et des modpacks depuis Modrinth.
- Mettre à jour, éteindre ou retirer un mod.
- Vérifier les mods d'une instance (dépendances manquantes, doublons, mauvaise version) et réparer ce qui peut l'être.
- Changer les réglages du jeu (image, son, confort) sans lancer Minecraft.
- Choisir pour chaque instance le moteur graphique, la mémoire et les plugins GoldHEN.
- Jouer à la manette, avec le son.
- Reprendre un téléchargement coupé là où il s'était arrêté.
- Voir la place prise sur le disque et faire le ménage, sans toucher aux mondes ni aux mods.
- Après un plantage, préparer un rapport à partager : un lien et un code QR, ou une copie sur clé USB. Rien n'est envoyé sans votre accord.
- Partager, si vous le voulez, les données techniques d'une partie pour alimenter les niveaux de compatibilité. Il faut un compte GitHub, et rien n'est envoyé sans votre accord.
- Activer le plugin GnmScale pour le jeu, si vous l'avez installé vous-même. La compatibilité avec ce launcher n'a pas été vérifiée.

## Écran partagé à deux (Minecraft 1.8.9, avec ou sans Forge)

Comme sur l'édition Bedrock :

1. Le joueur 1 lance le jeu et joue en plein écran.
2. Une fois son monde chargé, le joueur 2 allume sa manette et appuie sur OPTIONS (Start).
3. La PS4 lui demande de choisir son compte.
4. L'écran se partage en deux et le joueur 2 entre dans le monde, sans passer par les menus.

Le son vient du joueur 1. Le joueur 2 commence avec une distance d'affichage plus courte. Aucun serveur ni second compte n'est nécessaire : tout reste dans la console. Le joueur 2 peut sortir par son menu et revenir quand il veut ; le joueur 1 retrouve alors tout l'écran.

Il faut deux manettes et deux utilisateurs connectés sur la PS4. Le réglage est dans les options de l'instance : actif d'office en Vanilla, à activer avec Forge, car les mods sont alors chargés deux fois.

## Écrire sans clavier

Aucun clavier n'est nécessaire. Le clavier de la PS4 s'ouvre tout seul quand vous cliquez sur un champ de texte : nom du monde, adresse d'un serveur, recherche, enclume. Il s'ouvre aussi avec la discussion et les panneaux.

| En partie | Action |
|---|---|
| Pavé tactile (clic) | Écrire dans la discussion |
| Croix directionnelle droite | Écrire une commande : le « / » est déjà mis |

Dans un menu, un clic sur le pavé tactile ouvre le clavier à tout moment, par exemple pour écrire dans un livre. Si la console refuse le sien, un clavier dessiné par le jeu le remplace.

## Mises à jour du launcher

Le launcher cherche les nouvelles versions dans les « Releases » de ce dépôt. Il regarde à chaque ouverture. Avec le réglage « Installer automatiquement », actif d'office, il télécharge la mise à jour, puis redémarre seul quand personne ne touche la manette. Sans ce réglage, il demande avant. Si une version ne démarre pas, l'ancienne revient. Chaque mise à jour est signée, et le launcher vérifie la signature.

## Captures

| Choix de la version | Choix du chargeur |
|---|---|
| ![Versions](images/launcher-versions.png) | ![Chargeurs](images/launcher-chargeurs.png) |

| Mods installés | Vérification des mods |
|---|---|
| ![Mods installés](images/launcher-mods.png) | ![Vérification](images/launcher-verification.png) |

| Rapport de plantage | Stockage |
|---|---|
| ![Rapport de plantage](images/launcher-rapport.png) | ![Stockage](images/launcher-stockage.png) |

| Minecraft 1.8.9 | Minecraft 1.21.1 avec Fabric |
|---|---|
| ![Jeu 1.8.9](images/jeu-1.8.9.png) | ![Jeu 1.21.1](images/jeu-1.21.1-fabric.png) |

Les captures du launcher ont été faites sur ordinateur, avec des instances d'exemple.

## Installation

Il faut :

- une PS4 avec GoldHEN ;
- une connexion réseau sur la console.

Les consoles essayées utilisent les logiciels système 12.00 et 14.00.

1. Téléchargez le PKG depuis la page « Releases » de ce dépôt.
2. Copiez-le sur une clé USB, ou dans `/data/pkg` sur la console.
3. Installez-le avec le Package Installer de GoldHEN.
4. Lancez « Atelier Minecraft PS4 ».

## Première utilisation

1. Choisissez « Nouvelle instance ».
2. Choisissez la version de Minecraft.
3. Choisissez un chargeur de mods, ou « Vanilla ».
4. Choisissez « Jouer ».

Au premier lancement d'une version, le launcher télécharge le jeu, les bibliothèques, les sons et les textures. Cela prend du temps. Les versions récentes de Forge et NeoForge construisent aussi leurs fichiers à ce moment.

Le jeu démarre en solo sous le nom local « Joueur ». Des réglages graphiques allégés sont posés une seule fois par instance. Vous pouvez ensuite les changer.

Les instances utilisent le format de Prism Launcher. Les données du launcher sont dans `/data/mcps4` sur la console.

## Commandes du launcher

| Écran | Commandes |
|---|---|
| Accueil | Croix : jouer. Triangle : chercher par nom. Carré : options et mods. L2 : nouvelle instance. R2 : modpacks. L1 et R1 : page. OPTIONS : paramètres. |
| Listes | Haut et bas : se déplacer. Croix : choisir. Rond : retour. L1 et R1 : sauter. |
| Catalogue Modrinth | Croix : voir. Triangle : chercher. Carré : installés. L1 et R1 : page. L2 et R2 : onglet (mods, shaders, packs de ressources, modpacks, vérification). Gauche et droite : catégorie. OPTIONS : tri. |
| Fiche d'un mod | Croix : installer. Carré : retirer. L1 et R1 : onglet. L2 et R2 : défiler. Triangle : agrandir une image. |
| Installés | Croix : éteindre ou rallumer. Triangle : fiche. Carré : mettre à jour. OPTIONS : tout mettre à jour. R1 : retirer. |
| Clavier du launcher | Croix : écrire. Carré : effacer. Triangle : chercher. Rond : fermer. |

## Commandes en jeu

Le jeu reçoit la manette comme un clavier et une souris.

| En partie | Action |
|---|---|
| Stick gauche | Se déplacer |
| Stick droit | Regarder |
| Croix | Sauter |
| R2 | Frapper, casser |
| L2 | Utiliser, poser |
| L1 et R1 | Changer d'objet dans la barre |
| Triangle ou Carré | Inventaire |
| Rond | Jeter l'objet |
| L3 | Courir |
| R3 | S'accroupir (marche et arrêt) |
| Croix directionnelle haut | Changer de vue |
| Croix directionnelle gauche | Liste des joueurs |
| Croix directionnelle bas | Prendre le bloc visé |
| Croix directionnelle droite | Commande (« / ») |
| Pavé tactile (clic) | Discussion |
| OPTIONS | Pause |

| Dans les menus | Action |
|---|---|
| Stick gauche | Déplacer le pointeur |
| Croix directionnelle | Avancer d'une case |
| Croix | Clic gauche |
| Carré | Clic droit |
| Triangle | Ranger un objet d'un coup |
| L1, R1 ou stick droit | Faire défiler |
| Pavé tactile (clic) | Ouvrir le clavier |
| Rond ou OPTIONS | Fermer |

## Versions et chargeurs

Versions jouées sur console : 1.7.10, 1.8.9, 1.12.2, 1.14.4, 1.15.2, 1.16.5, 1.17.1, 1.18.2, 1.19.4, 1.20.1, 1.20.4, 1.20.6, 1.21.1, 1.21.4, 1.21.11 et 26.1.2.

Le launcher propose d'autres versions finales, marquées comme non essayées.

| Chargeur | Remarque |
|---|---|
| Forge | Pas proposé pour 1.13.x |
| NeoForge | Versions récentes |
| Fabric | Legacy Fabric avant 1.14, Fabric à partir de 1.14 |
| Quilt | À partir de 1.14 |
| Vanilla | Le jeu d'origine, sans mods |

Une version « jouée » ne veut pas dire que tous ses chargeurs fonctionnent. Détail des essais :

| Version | Chargeur | Verdict | ms par image |
|---|---|---|---|
| 1.21.1 | fabric | Argent | 37.3 |
| 1.21.1 | neoforge | Argent | 50.6 |
| 1.21.1 | forge | Argent | 41.5 |
| 1.21.11 | fabric | Argent | 37.4 |
| 1.21.11 | neoforge | Argent | 50.9 |
| 1.20.1 | quilt | Or | 25.4 |
| 1.20.1 | fabric | Platine | 24.1 |
| 1.20.1 | forge | Or | 31.7 |
| 1.20.1 | neoforge | Bronze | 55.2 |
| 1.20.4 | neoforge | Platine | 22.8 |
| 1.20.6 | fabric | Bronze | 60.9 |
| 1.8.9 | forge | Platine | 16.8 |
| 1.12.2 | forge | Platine | 17.6 |
| 1.12.2 | Vanilla | Platine | 16.9 |
| 1.7.10 | forge | Argent | 51.2 |
| 1.7.10 | Vanilla | Platine | 20.5 |
| 1.8.9 | Vanilla | Or | 33.4 |
| 1.8.9 | fabric | Platine | 17.3 |
| 1.16.5 | Vanilla | Or | 31.5 |
| 1.16.5 | forge | Or | 26.7 |
| 1.16.5 | fabric | Platine | 21.5 |
| 1.16.5 | quilt | Platine | 18.1 |
| 1.14.4 | Vanilla | Argent | 20.5 |
| 1.14.4 | forge | Argent | 22.3 |
| 1.15.2 | Vanilla | Argent | 19.6 |
| 1.15.2 | forge | Argent | 23.4 |
| 1.17.1 | Vanilla | Platine | 24.1 |
| 1.18.2 | Vanilla | Platine | 21.8 |
| 1.19.4 | Vanilla | Platine | 20.0 |
| 1.20.1 | Vanilla | Platine | 21.2 |
| 1.20.4 | Vanilla | Bronze | 52.9 |
| 1.20.6 | Vanilla | Argent | 44.1 |
| 1.21.1 | Vanilla | Bronze | 55.4 |
| 1.21.4 | Vanilla | Argent | 39.0 |
| 1.21.11 | Vanilla | Bronze | 79.9 |
| 26.1.2 | Vanilla | Or | 32.0 |

Mesures faites le 24 décembre 2026 sur deux PS4 (logiciels système 12.00 et 14.00) : une partie neuve par essai, temps moyen par image en tournant la caméra, juste après l'arrivée dans le monde. Niveaux repris de ProtonDB. Platine : 40 images par seconde ou plus, rien à changer. Or : 30 ou plus, ou parfait après réglages. Argent : défauts mineurs, 20 ou plus. Bronze : jouable mais gênant, 10 ou plus, ou plantages. Cassé : ne démarre pas ou injouable. « on shadPS4 » : essayé dans l'émulateur seulement, pas sur une vraie PS4. Une version absente du tableau n'a pas été mesurée.

## Matériel des essais

| Support | Logiciel | Disque |
|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | Émulateur, sur PC | |
| PS4 Fat (Aeolia A2, 0x10300) | 12.00 avec GoldHEN | Disque dur, 500 Go |
| PS4 Slim | 14.00 avec GoldHEN | Disque dur à 5400 tr/min, 250 Go |

La PS4 Pro n'a jamais été essayée.

## Limites connues

- La connexion à un compte Microsoft est écrite mais pas encore ouverte : il manque un identifiant d'application accepté par Mojang. Le jeu est donc en solo, avec un nom local.
- L'écran partagé est limité à deux joueurs et à Minecraft 1.8.9.
- Pas de CurseForge.
- Shaders : ils demandent OptiFine, Iris ou Oculus. Aucun n'a été essayé sur PS4, et Iris et Oculus ne marcheront sans doute pas.
- Un shader ou un pack de ressources installé se choisit ensuite dans les options du jeu.
- Minecraft 1.14.4 et 1.15.2 : le contour lumineux des entités manque.
- Le tout premier lancement avec Forge peut s'arrêter pendant l'installation. Relancez alors l'instance.
- Sodium et Embeddium demandent OpenGL 4.5 et ne sont pas pris en charge.
- Minecraft 26.2 et les versions suivantes n'ont jamais été essayées.
- Les gros modpacks n'ont été essayés que dans l'émulateur : quelques-uns fonctionnent, d'autres plantent.
- Les réglages par instance et les corrections de modpacks de la version 01.01 n'ont été essayés que sur ordinateur et dans l'émulateur.
- Certaines combinaisons de version et de chargeur ne démarrent pas.
- Le premier lancement demande le réseau.

## Accès à distance

La version publiée ne contient aucun serveur SSH ni aucune clé d'accès.

Un serveur SSH existe dans la version Debug, construite sans `PUBLIC=1`. Le réglage « Version Debug » n'apparaît dans les paramètres que si vous avez construit cette version et l'avez posée vous-même dans `/data/mcps4/debug/` (script `ps4/debug.sh`). Le serveur ne démarre que si elle est en marche, ou si le fichier `/data/mcps4/ssh.actif` existe, et n'accepte que le réseau local et la clé publique intégrée à la compilation. Cette variante sert au développement et ne se distribue pas : wolfSSL et wolfSSH (GPL-3.0) ne peuvent pas être liés avec HotSpot (GPL-2.0 seulement).

## Organisation du code

Les chemins sont donnés à partir du dossier `jvm/`.

| Dossier | Contenu |
|---|---|
| `ps4/licences/` | Licences des composants tiers |
| `ps4/lanceur/` | Launcher : écran, téléchargements, instances, Modrinth |
| `ps4/hotspot*/` | Adaptation de HotSpot (Java 8, 17, 21, 25) à la PS4 |
| `ps4/gfx/`, `ps4/gl/` | Dessin sur la puce graphique et OpenGL à fonctions fixes |
| `ps4/glsl/` | Traducteur de shaders GLSL |
| `ps4/mesa/` | Construction et liaison du pilote Mesa |
| `ps4/lwjgl3/`, `ps4/java_lwjgl*/` | Fenêtre, manette, son et OpenGL vus par LWJGL |
| `ps4/son/` | Mélangeur audio |
| `ps4/ssh/`, `ps4/payload/` | Commandes du programme et accès de développement |
| `ps4/java_forge/`, `ps4/java_fabric/` | Allègements pour Minecraft 1.8.9 |
| `jamvm/` | Correctifs de JamVM, premier moteur essayé |
| `src/`, `launcher_ps4/` | Premier prototype d'interpréteur |
| `tests/` | Essais sur PC, émulateur et console |

## Compilation, en grandes lignes

La compilation se fait sous Linux. Elle n'est pas automatisée de bout en bout.

Les sources tierces et les outils ne sont pas dans le dépôt. Les scripts les attendent dans `tools/` : toolchain OpenOrbis, LLVM, JDK Temurin 8, 17, 21 et 25, sources OpenJDK du portage BSD, Mbed TLS 3.6, TweetNaCl, libwebp, stb, LWJGL, Mesa. La variante d'essai demande en plus wolfSSL, wolfSSH et votre propre clé publique SSH (voir `ps4/build_ps4.sh`).

1. `ps4/mesa/construire.sh` : pilote Mesa.
2. `PUBLIC=1 MOTEUR=hotspot ps4/build_ps4.sh`, puis `hotspot17`, `hotspot21` et `hotspot25`.
3. `ps4/jre17.sh`, `ps4/jre21.sh` et `ps4/jre25.sh` : classes Java réduites.
4. `ps4/lanceur/jars.sh` : fichiers Java du launcher.
5. `PUBLIC=1 ps4/build_pkg.sh` : le PKG, dans `build/public/`.

## Crédits

Ce projet repose sur le travail de nombreuses personnes. Trois autres équipes ont aussi porté Minecraft Java sur PS4 : merci à [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher), à [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) et à Roberix Launcher (Minu Studios). La liste complète est dans [CREDITS.fr.md](CREDITS.fr.md).

## Licence

Le code de ce projet est distribué sous licence GPL-2.0 ou, à votre choix, toute version ultérieure (SPDX : `GPL-2.0-or-later`). Les programmes construits contiennent HotSpot : ils se distribuent sous GPL-2.0. Les composants tiers gardent leurs propres licences, indiquées dans [CREDITS.fr.md](CREDITS.fr.md). Les textes des licences et les adresses des sources sont dans [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Avertissement

Ce projet n'est ni affilié, ni approuvé, ni soutenu par Mojang, Microsoft ou Sony. Minecraft est une marque de Mojang et Microsoft. PlayStation, PS4 et DualShock sont des marques de Sony.

Le projet ne fournit aucun fichier du jeu. Le logiciel est fourni sans garantie. L'utilisation d'une console modifiée est sous votre responsabilité.

Si l'utilisation de LLM vous pose problème, sachez que ce projet a été entièrement réalisé par des Clankers. Seules mes idées et mes conseils sont humains dans ce processus.
