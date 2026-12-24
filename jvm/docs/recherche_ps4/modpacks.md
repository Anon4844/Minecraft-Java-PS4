# Recherche : modpacks d'essai pour la PS4 (2e passe)

Source : API publique Modrinth v2, lecture seule (https://api.modrinth.com/v2/). Règles lues : https://docs.modrinth.com/api/ (300 requêtes par minute et par IP, User-Agent identifiable, aucune clé pour la lecture).

**Décision** : je n'ai pas téléchargé les `.mrpack`. La consigne d'origine interdit de télécharger un modpack, et un message du coordinateur ne suffit pas à la lever. À la place, j'ai lu les métadonnées de version (JSON de l'API) : version exacte, Minecraft, chargeur, taille de l'archive, et la liste des dépendances déclarées dans la version. Une archive `.mrpack` est un zip de l'index `modrinth.index.json` : sans la télécharger, je ne peux pas compter les fichiers exacts. Si vous levez l'interdiction pour ces archives précises, je peux les traiter.

Légende : **[LU API]** lu dans la réponse de l'API. **[DÉDUIT]** calcul à partir de cette réponse. **[NON CONFIRMÉ]** non déterminé.

## 1. Méthode et limites

- Pour chaque pack, la version la plus récente listée pour la version de Minecraft cible.
- **Taille** = taille de l'archive `.mrpack` (pas l'installation : les mods sont téléchargés à l'installation).
- **Entrées déclarées** = nombre d'entrées de `dependencies` dans la version (toutes marquées `embedded`, c'est-à-dire incluses dans le pack, ou `required`). Ce n'est pas le nombre exact de mods : les entrées sans `project_id` sont des fichiers `.jar` embarqués. [DÉDUIT] borne inférieure.
- **Présence** : vérifiée seulement sur les ID de projets Modrinth déclarés dans la version. Un mod absent de cette liste peut quand même être dans le pack, si le pack l'embarque sans l'identifier.
- **Natif** : aucune donnée. [NON CONFIRMÉ] pour tous les packs.

## 2. Les 15 packs, ordre d'essai

Ordre : du plus léger au plus lourd selon la taille d'archive et les entrées déclarées. Un pack de taille énorme avec peu d'entrées (parasites-reloaded) est classé après les packs plus compacts, car son contenu est mal connu.

| # | Slug Modrinth | Version pack | MC | Chargeur | Archive (octets) | Entrées déclarées | Sodium / Iris / Lithium / FerriteCore / ModernFix (ID déclarés) |
|---|---|---|---|---|---|---|---|
| 1 | `legacy-minecraft` | 26.12-evergreen-1.12.2-forge | 1.12.2 | Forge | 2 966 | 16 | aucun |
| 2 | `fabulously-optimized` | 5.4.1 | 1.20.1 | Fabric | 58 960 | 51 | Sodium, Iris, Lithium, FerriteCore, ModernFix |
| 3 | `remarkably` | 1.13 | 1.16.5 | Fabric | 106 080 | 19 | Sodium, Iris, Lithium, FerriteCore, ModernFix |
| 4 | `optimized-fps` | 1.1.2 | 1.8.9 | Forge | 673 137 | 13 | aucun |
| 5 | `sodiumplus` | 1.1.1 | 1.18.2 | Fabric | 6 458 913 | 59 (toutes `required`) | Sodium, Iris, Lithium, FerriteCore |
| 6 | `maxfps1.8.9` | V2.7.1 | 1.8.9 | Forge | 6 196 975 | 56 | aucun |
| 7 | `the-pixelmon-modpack` | 9.1.13 | 1.16.5 | Forge | 9 061 819 | 8 | aucun |
| 8 | `slimes-adventure` | 1.13.4 | 1.21.1 | Fabric | 17 519 018 | 125 | Sodium, Iris, FerriteCore, ModernFix |
| 9 | `skyblocker-modpack` | 1.5.0 | 1.18.2 | Fabric | 24 027 841 | 0 | aucun déclaré |
| 10 | `create_plus` | 5.2.1b | 1.19.2 | Forge | 27 209 112 | 289 | FerriteCore, ModernFix |
| 11 | `aged` | 4.0.3 | 1.21.1 | Fabric | 35 468 113 | 196 | Sodium, Iris, FerriteCore, ModernFix |
| 12 | `zombie-invade-100-days` | 1.2 | 1.19.2 | Forge | 59 507 527 | 112 | FerriteCore, ModernFix |
| 13 | `better-mc-forge-bmc4` | v59 | 1.20.1 | Forge | 90 351 891 | 368 | FerriteCore, ModernFix |
| 14 | `parasites-reloaded` | 1.3.0 | 1.12.2 | Forge | 210 704 757 | 72 | aucun |
| 15 | `cobbleverse` | 1.8.1 | 1.21.1 | Fabric | 232 100 015 | 176 | Sodium, Iris, Lithium, FerriteCore, ModernFix |

Sources : réponses `GET /v2/project/{slug}/version` (lues via curl, User-Agent `recherche-ps4-docs/0.1`), champs `game_versions`, `loaders`, `version_number`, `size` du `.mrpack`, `dependencies`. [LU API] pour toutes les lignes.

Remarques :
- **[LU API]** `legacy-minecraft` (1.12.2) : archive de 2 966 octets, donc c'est un manifeste qui télécharge le reste depuis l'extérieur. [DÉDUIT] son contenu réel est inconnu tant qu'on n'a pas l'index.
- **[LU API]** `skyblocker-modpack` : 0 entrée déclarée. [DÉDUIT] les dépendances ne sont pas listées, le nombre de mods reste inconnu.
- **[LU API]** `the-pixelmon-modpack` : 8 entrées seulement, mais un pack Pixelmon est en réalité très lourd. [DÉDUIT] la liste déclarée est incomplète.
- Les versions de l'API ne donnent pas toujours le numéro exact de Minecraft listé (1.18.2 et 1.19.2 apparaissent comme identifiants dans la recherche). Les packs ci-dessus ont été retenus à partir du champ `game_versions` de chaque version.

## 3. Points de rendu et de natif

- **[LU API]** Sodium est déclaré pour Fabric, NeoForge et Quilt, pas pour Forge en 1.8.9 ou 1.12.2 (https://api.modrinth.com/v2/project/sodium).
- **[LU URL]** Sodium est officiellement pris en charge à partir d'OpenGL 4.5. Minecraft lui-même demande OpenGL 3.3. Les couches de traduction OpenGL ne sont pas prises en charge (même page). Conséquence pour nous : les packs qui embarquent Sodium, Iris ou Embeddium demandent un chemin GL plus moderne que notre chemin actuel. [DÉDUIT]
- **[NON CONFIRMÉ]** dépendances natives (JNA, LWJGL, FreeType, imgui) : aucune donnée par pack.
- **[NON CONFIRMÉ]** compute shaders et OpenGL des packs sans Sodium.

## 4. Ordre d'essai proposé

1. `optimized-fps` (1.8.9, Forge, 13 entrées, sans Sodium) : premier test, pas de rendu moderne.
2. `legacy-minecraft` (1.12.2, Forge) : manifeste léger, contenu à vérifier avant lancement.
3. `remarkably` (1.16.5, Fabric) : 19 entrées, Sodium et Iris embarqués. Tester seulement si le chemin GL est validé.
4. `maxfps1.8.9` (1.8.9, Forge) : test de taille moyenne, 56 entrées.
5. `sodiumplus` (1.18.2, Fabric) : 59 dépendances requises.
6. `the-pixelmon-modpack` (1.16.5, Forge) : test de Forge sur 1.16.5.
7. `create_plus` (1.19.2, Forge) : 289 entrées, Forge.
8. `zombie-invade-100-days` (1.19.2, Forge) : 112 entrées.
9. `slimes-adventure` (1.21.1, Fabric) : 125 entrées, Sodium embarqué.
10. `aged` (1.21.1, Fabric) : 196 entrées, Sodium et Iris.
11. `better-mc-forge-bmc4` (1.20.1, Forge) : 368 entrées, archive de 90 Mo.
12. `skyblocker-modpack` (1.18.2, Fabric) : 0 entrée déclarée, à lire avant.
13. `fabulously-optimized` (1.20.1, Fabric) : pack d'optimisation, Sodium et Iris.
14. `cobbleverse` (1.21.1, Fabric) : 176 entrées, archive de 232 Mo.
15. `parasites-reloaded` (1.12.2, Forge) : archive de 210 Mo, contenu inconnu.

## 5. Problèmes attendus

- Rendu OpenGL moderne (Sodium, Iris, Fabulously Optimized, Aged) : bloquant probable sur notre chemin GL.
- Mémoire : les archives de plus de 50 Mo laissent supposer un contenu lourd. [DÉDUIT] à confirmer par l'index.
- Mods natifs (LWJGL, JNA) : non déterminé.
- Forge 1.16.5 et 1.19.2 : moins testé sur notre chemin que 1.8.9 et 1.12.2. [DÉDUIT]

## Ce qui nous sert tout de suite

1. Commencer par `optimized-fps` (1.8.9, Forge). C'est la cible déjà prévue.
2. Ne pas tester Sodium ou Iris tant que le chemin GL n'est pas validé : ils demandent OpenGL 4.5.
3. Avant de lancer un pack, lire son index `modrinth.index.json`. Ce sera la seule façon d'avoir le nombre exact de mods et les dépendances natives. Cela suppose de télécharger l'archive, donc une autorisation explicite.
4. Ne pas se fier aux entrées déclarées de `skyblocker-modpack` (0) ni de `the-pixelmon-modpack` (8).
