# Niveaux de compatibilité

| Niveau | Nom | Anglais | Un rapport le donne quand |
|---|---|---|---|
| 5 | Platine | Platinum | parfait d'office : au moins 40 images/s, **joué par une vraie personne** (15 min pour nos propres parties, 10 pour un rapport de joueur), ni plantage ni réglage à changer |
| 4 | Or | Gold | au moins 30 images/s ; **niveau le plus haut d'un test automatique**, même sans défaut ; ou 40 et plus mais réglages à changer ou partie de moins de 10 min |
| 3 | Argent | Silver | défauts mineurs : au moins 20 images/s |
| 2 | Bronze | Bronze | jouable mais gênant : au moins 10 images/s, ou plantage après 2 min de jeu |
| 1 | Cassé | Borked | ne démarre pas ou injouable : moins de 10 images/s, ou échec avant 2 min |
| 0 | Pas testée | Untested | rien à juger (moins de 2 min sans plantage ni avis) |

**Avis du joueur** (1 à 5, facultatif) : plus bas que la mesure, il l'emporte ; plus haut, il ajoute un niveau au plus, jamais après un plantage. Sans images/s mesurées, il sert seul.

**Sujet** : sorte (version, modpack, mod, shader), identifiant et version Modrinth, Minecraft, chargeur. Un échec n'accuse que ce qu'on peut désigner : un mod seulement s'ils sont 3 au plus, sans modpack ni mod hors catalogue ; un modpack modifié ne compte pas.

**Mods éteints sur PS4** (`ete` dans la ligne du rapport : leur nombre)
- Un modpack dont au moins un mod est éteint, par le launcher ou par le joueur parce qu'il ne marche pas sur PS4, s'arrête à **Argent**, quelle que soit sa vitesse. **Bronze** si ce mod est au cœur du pack (Physics Mod dans Zombie Invade) : noté à la main dans `remarques.tsv`.
- Le joueur voit la liste avant de lancer le jeu.
- Dans nos totaux (top 100), ces modpacks sont comptés à part, jamais parmi les compatibles.

**Moteur graphique et greffons**
- La ligne du rapport (`v=2`) dit le moteur (`mot` : 0 inconnu, 1 Atelier, 2 Mesa, 3 autre), le nombre de greffons GoldHEN actifs pour le jeu (`plg`, -1 inconnu) et si GnmScale en est (`gs`). Aucun greffon n'est nommé. Les lignes `v=1` restent lues : moteur et greffons inconnus.
- La liste déroulante du formulaire (valeurs exactes seulement) corrige le moteur de la ligne, sauf si la ligne dit déjà « autre ».
- Une partie avec un autre moteur ou avec des greffons actifs ne compte dans aucun niveau. Greffons inconnus : elle compte.
- Atelier et Mesa comptent ensemble. L'entrée de `compat.json` porte `mot` (`atelier` ou `mesa`) si tous les rapports retenus disent le même ; sinon le champ est absent.
- Les textes libres (autre moteur ou greffons, remarque) restent dans l'issue : jamais repris, jamais interprétés.

**Plusieurs rapports** : médiane pondérée (le plus bas à égalité). Poids 4 pour la version actuelle du launcher, 1 sinon ; doublé sous 90 jours ; ignoré après un an. Trois joueurs sur la version actuelle : les anciens sont écartés. Une voix par compte, sujet et version du launcher. Sans rapport sur la version actuelle, l'entrée est marquée ancienne.

**Confiance** : 1 ou 2 joueurs faible, 3 à 9 moyenne, 10 et plus forte.

**Trois origines, jamais mélangées**
- « Mesuré par nous sur PS4 » : nos essais sur vraies consoles (`resume.sh`). Un parcours automatique marche et tourne : il prouve que le jeu démarre et tient, pas qu'on y joue bien. Il est annoncé « test automatique » et s'arrête à Or ; seule une partie jouée par une personne (« joueur » dans la dernière colonne de `resultats.tsv`) ouvre Platine. Erreurs graves : Bronze au plus. Défaut connu (dernière colonne de `remarques.tsv`) : niveau plafonné.
- « Communauté » : rapports des joueurs.
- « on shadPS4 » : essayé seulement dans l'émulateur. C'est testé, avec son vrai niveau, mais cela ne passe jamais devant une mesure sur PS4 ou de la communauté pour la même chose.

Une version non testée du même projet (même Minecraft et chargeur) est proposée comme indication, annoncée comme telle. Rien n'est bloqué faute de mesure.
