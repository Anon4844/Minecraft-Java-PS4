/* Compte Microsoft, par code : la console montre une adresse et un code, la personne les tape sur son téléphone. Son mot
 * de passe ne passe jamais par ici.
 * Sans identifiant d'application, le jeu reste en solo sous un nom local. */
#ifndef COMPTE_H
#define COMPTE_H
/* Identifiant de l'application chez Microsoft : à demander par le propriétaire du projet, puis à faire accepter par Mojang
 * (voir ps4/lanceur/COMPTE.md). Vide : la connexion n'est pas proposée. Ce n'est pas un secret. */
#ifndef COMPTE_CLIENT
#define COMPTE_CLIENT ""
#endif
enum { COMPTE_AUCUN, COMPTE_DEMANDE, COMPTE_CODE, COMPTE_VERIFIE, COMPTE_PRET, COMPTE_ECHEC };
typedef struct { int etat; char code[16], adresse[128], nom[32], erreur[256]; int reste; } Compte;      /* reste : secondes avant la fin du code */
void compteInit(const char *racine);
int compteDisponible(void);
void compteLire(Compte *c);                 /* copie de l'état, à chaque image */
int compteConnecter(void);                  /* bloquant, dans un fil ; 0 : connecté */
void compteAnnuler(void);
void compteOublier(void);                   /* efface tout de la console, profils hors ligne compris */
/* Avant de jouer : nom, uuid et jeton. 1 : en ligne ; 0 : compte connu mais réseau ou jeton refusé (solo sous son nom) ; -1 : aucun compte */
int comptePourJeu(char nom[32], char uuid[33], char *jeton, int max);
/* Dès qu'un identifiant est en place, un compte Microsoft qui possède le jeu doit avoir été connecté une fois sur cette console ;
 * il ouvre des profils hors ligne, pour le solo sans réseau. Sans identifiant : rien n'est demandé, comme avant. */
#define PROFILS_MAX 8
int compteManque(void);                     /* 1 : connexion nécessaire avant de jouer */
int profils(char noms[][17], int max);      /* leur nombre ; aucun sans compte vérifié */
int profilAjouter(const char *nom);         /* et le choisit. 0, -1 : nom refusé, -2 : déjà pris, -3 : trop de profils, -4 : pas de compte, -5 : écriture */
int profilRetirer(const char *nom);         /* le nom seulement : aucun monde n'est touché */
int profilChoisir(const char *nom);         /* NULL : le compte Microsoft */
int profilActif(char nom[17]);              /* 1 : jouer sous ce profil */
#endif
