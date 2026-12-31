/* Compte GitHub du joueur, pour envoyer tout seul la ligne de compatibilité (partage.h) après une partie. Relié par code : l'adresse et le code
 * s'affichent, le joueur valide sur son téléphone ; son mot de passe ne passe jamais par ici. Rien ne part sans cette liaison, faite par lui.
 * L'application GitHub n'a qu'un droit, « Issues », et sur notre dépôt seulement : le jeton gardé ici n'ouvre rien d'autre du compte. */
#ifndef GITHUB_H
#define GITHUB_H
/* Client ID de l'application GitHub du projet (voir ps4/lanceur/GITHUB.md). Vide : la liaison n'est pas proposée. Ce n'est pas un secret. */
#ifndef GITHUB_CLIENT
#define GITHUB_CLIENT ""
#endif
enum { GITHUB_AUCUN, GITHUB_DEMANDE, GITHUB_CODE, GITHUB_RELIE, GITHUB_ECHEC };
typedef struct { int etat, relie, automatique, silencieux, envoyes, reste, echec; char code[16], adresse[64], nom[48], dernier[11], erreur[200]; } Github;
/* reste : secondes avant la fin du code ; echec : le dernier envoi a été refusé, le code QR redevient la solution */
void githubInit(const char *racine);
int githubDisponible(void);
void githubLire(Github *g);                 /* copie, à chaque image */
int githubConnecter(void);                  /* bloquant, dans un fil ; 0 : relié, envoi automatique allumé, mode silencieux éteint */
void githubAnnuler(void);
void githubOublier(void);                   /* efface le jeton de la console */
int githubRegler(int automatique, int silencieux);      /* 0 ou -1 */
int githubActif(void);                      /* relié et envoi automatique allumé */
int githubEnvoyer(const char *ligne);       /* bloquant. 0 : publié ; -1 : réessayer plus tard ; -2 : refusé */
#endif
