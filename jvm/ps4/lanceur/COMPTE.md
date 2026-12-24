# Connexion à un compte Microsoft

Le launcher montre une adresse et un code ; la personne les tape sur son téléphone. Le mot de passe ne passe jamais par la console.

Microsoft et Mojang exigent un identifiant propre à chaque launcher. Le propriétaire du projet le demande une seule fois :

1. Sur https://portal.azure.com, « Inscriptions d'applications », « Nouvelle inscription ». Comptes pris en charge : comptes Microsoft personnels. Pas d'adresse de redirection.
2. Dans « Authentification », autoriser les flux de clients publics.
3. Copier l'« ID d'application (client) ». Ce n'est pas un secret.
4. Remplir https://aka.ms/mce-reviewappid avec cet identifiant : tant que Mojang ne l'a pas accepté, la connexion est refusée (erreur 403).
5. Placer l'identifiant dans `COMPTE_CLIENT` (`compte.h`), ou pour un essai dans `/data/mcps4/launcher/client_microsoft.txt`.

Sans identifiant, le launcher ne propose pas la connexion et le jeu reste en solo et en écran partagé.
Le jeton de renouvellement est gardé dans `/data/mcps4/launcher/compte.txt`, lisible par l'application seule ; « Se déconnecter » l'efface.
