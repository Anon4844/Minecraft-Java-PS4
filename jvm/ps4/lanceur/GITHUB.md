# Relier un compte GitHub (envoi automatique des résultats)

Le joueur relie son compte par un code, comme sur une télévision. Après chaque partie, la ligne technique du partage de compatibilité devient un
formulaire « [compat] » du dépôt, sous son nom. Le mode silencieux, qu'il allume lui-même, n'affiche plus rien ; le nombre d'envois reste dans les Paramètres.

Tant que `GITHUB_CLIENT` (ps4/lanceur/github.h) est vide, l'entrée « Compte GitHub » n'apparaît pas et le code QR reste la seule voie.

## À faire une fois, par le propriétaire du dépôt

1. GitHub, Settings, Developer settings, **GitHub Apps**, New GitHub App (surtout pas « OAuth App » : son jeton ouvrirait tous les dépôts publics du joueur).
2. Nom : libre, par exemple « Atelier Launcher ». Homepage URL : l'adresse du dépôt.
3. Décocher « Webhook : Active ». Cocher **Enable Device Flow**.
4. Repository permissions : **Issues, Read and write**. Rien d'autre.
5. « Any account » pour l'installation, puis créer, et installer l'application sur le seul dépôt Minecraft-Java-PS4.
6. Recopier le **Client ID** (commence par « Iv »). Il n'est pas secret. Ne créer aucun « client secret » : il ne sert pas ici.

Essai sans réseau : `bash tests/github/lancer.sh`.
