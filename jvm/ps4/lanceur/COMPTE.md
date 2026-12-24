# Connexion à un compte Microsoft

Le launcher montre une adresse et un code ; la personne les tape sur son téléphone. Le mot de passe ne passe jamais par la console.

Il faut un identifiant d'application propre à ce launcher, puis l'accord de Mojang. Le propriétaire du projet le fait une seule fois. Informations relevées le 24/12/2026.

## Avant de commencer

Le formulaire de Mojang dit que l'application doit vérifier que la personne possède le jeu et exiger la connexion avant de permettre de jouer, sinon elle est refusée. Dès qu'un identifiant est en place, le launcher fait donc ainsi :

- un compte Microsoft qui possède le jeu doit avoir été connecté une fois sur la console avant de lancer Minecraft ;
- ce compte ouvre des profils hors ligne (huit au plus), pour jouer en solo sans réseau ;
- « Se déconnecter » efface aussi les profils hors ligne, jamais les mondes.

Sans identifiant, rien n'est demandé. **Le jour où il est placé dans `COMPTE_CLIENT`, une console sans compte connecté devra donc se connecter à Internet une fois avant de rejouer** : le dire dans les notes de cette version.

Le nom déclaré ne doit contenir ni Minecraft, ni Mojang, Microsoft, Xbox, Live, Discord ou Hypixel. Par exemple « Atelier PS4 ».

## A. Créer l'identifiant

1. Ouvrir https://entra.microsoft.com avec un compte Microsoft personnel. Microsoft peut demander une double vérification.
2. S'il y a déjà un annuaire (un « locataire ») à ce compte, passer à l'étape 4.
3. Sinon, créer un compte Azure gratuit : https://azure.microsoft.com/pricing/purchase-options/azure-account . Une carte bancaire non prépayée et un téléphone sont demandés ; une retenue temporaire d'environ 1 $ est possible. Rien n'est facturé tant qu'on ne passe pas au paiement à l'usage : ne pas le faire. Un étudiant à l'université peut utiliser « Azure for Students », sans carte.
4. « Entra ID » > « Inscriptions d'applications » (App registrations) > « Nouvelle inscription » (New registration).
5. Nom : le nom choisi. Types de comptes pris en charge : **Comptes personnels uniquement** (Personal accounts only). Aucune adresse de redirection. « Inscrire » (Register).
6. Dans « Authentification » (Authentication), onglet « Paramètres » s'il y en a un : **Autoriser les flux de clients publics** (Allow public client flows) sur **Oui**, puis « Enregistrer ».
7. Ne créer **aucun secret**. Ne rien ajouter dans « API autorisées » : `XboxLive.signin` et `offline_access` sont demandés au moment de la connexion.
8. Dans « Vue d'ensemble » (Overview), noter l'**ID d'application (client)** et l'**ID de l'annuaire (locataire)**. Ce ne sont pas des secrets.

## B. Demander l'accord de Mojang

Formulaire : https://aka.ms/mce-reviewappid (« AppID Review »). Les demandes sont examinées chaque semaine ; en envoyer plusieurs n'accélère rien. Lire avant le contrat de licence et https://aka.ms/mcusageguidelines .

Publier d'abord le dépôt public : le formulaire demande une adresse où voir le projet.

1. Règles lues : « Yes », après les avoir lues.
2. Adresse e-mail : celle du compte qui possède l'inscription (elle est recoupée avec le portail Azure).
3. Type de demande : « New AppID for Approval ».
4. Nom de l'application : le même qu'à l'étape A5.
5. « Application ID » : l'ID d'application (client).
6. « Tenant ID » : l'ID de l'annuaire.
7. Site : l'adresse du dépôt public.
8. Justification, en anglais. Modèle, à n'envoyer que si **chaque phrase est vraie** à ce moment-là :

   > Free, open source (GPL-2.0-or-later), non commercial launcher that runs Minecraft: Java Edition on homebrew-enabled (jailbroken) PlayStation 4 consoles. It ships no game files: they are downloaded from Mojang's official servers. Players sign in with the device code flow, so no password is typed on the console. The launcher checks that the account owns Java Edition and requires this sign-in before the game can be played. We need the Minecraft services API to sign in players and read their profile (name and UUID). Only the refresh token, name and UUID are stored, on the console. This is an unofficial project, not approved by or associated with Mojang or Microsoft.

9. Autres informations : rien d'obligatoire.

Dire clairement qu'il s'agit d'une console modifiée. Un refus est possible pour cette raison.

Ajouter aussi au dépôt public la mention « NOT AN OFFICIAL MINECRAFT PRODUCT. NOT APPROVED BY OR ASSOCIATED WITH MOJANG OR MICROSOFT » et un moyen de contact.

## C. Brancher l'identifiant

1. Pour un essai : mettre l'identifiant seul dans `/data/mcps4/launcher/client_microsoft.txt`.
2. Pour de bon : le placer dans `COMPTE_CLIENT` (`compte.h`), puis reconstruire.
3. Tant que Mojang n'a pas accepté, le launcher affiche « Mojang n'a pas encore autorisé ce launcher à connecter des comptes. » (réponse 403).
4. Pour savoir si c'est accepté, essayer de se connecter. Des témoignages disent qu'un courriel de refus type a été envoyé même à une demande acceptée, et que l'accès peut prendre 24 h après l'accord.

Sans identifiant, le launcher ne propose pas la connexion. Le jeton de renouvellement est gardé dans `/data/mcps4/launcher/compte.txt`, lisible par l'application seule ; « Se déconnecter » l'efface.
