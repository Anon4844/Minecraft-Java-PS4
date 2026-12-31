#ifndef ECRAN_H
#define ECRAN_H
#ifndef LANCEUR
#define LANCEUR "/data/mcps4/launcher"
#endif
void ecranInit(void);
/* Une image du launcher. 1 : args contient le fichier d'options du jeu à lancer. -1 : affichage perdu. */
int ecranImage(const char *bas, char *args, int max);
int ecranAttenteOuvrir(void);          /* l'écran de préparation, entre « Jouer » et la première image du jeu */
int ecranAttente(int echec);
void ecranAttenteFermer(void);
void ecranTouche(const char *nom);      /* bouton appuyé à distance (commande « touche » de l'atelier) */
const char *ecranOu(void);              /* ce qui est montré, pour les essais */
#endif
