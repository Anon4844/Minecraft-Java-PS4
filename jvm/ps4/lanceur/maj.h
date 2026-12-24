/* Mises à jour du launcher par les « releases » de sa page GitHub. Sans affichage : ecran.c montre ce que majVoir donne.
 * Rien n'est installé sans la signature du manifeste (maj.sig) ; la mise en place se fait au démarrage (bascule.h). */
#ifndef MAJ_H
#define MAJ_H
#ifndef MAJ_RACINE
#define MAJ_RACINE "/data/mcps4"
#endif
enum { MAJ_RIEN, MAJ_NOUVELLE, MAJ_ENCOURS, MAJ_PRETE };
typedef struct {
    int etat, automatique;
    int ratee;                          /* la version proposée n'a pas démarré : plus d'installation d'office */
    char version[24], notes[600], erreur[320];
    long taille, recu;                  /* octets à télécharger, et reçus */
} MajVue;
void majInit(const char *racine, const char *app);      /* /data/mcps4 et /app0 ; après coeurInit */
void majVerifier(void);                 /* en arrière-plan, muet sans réseau */
void majInstaller(void);                /* télécharge en arrière-plan */
void majTour(int libre, int jeu);       /* à chaque image : installation d'office quand rien d'autre ne tourne */
void majArreter(void);
void majVoir(MajVue *v);
void majAutomatique(int oui);
int majRedemarrerSeul(void);            /* 1 : redémarrer maintenant, sans question */
int majOccupe(void);
void redemarrer(void);                  /* commandes.c : relance l'application */
#endif
