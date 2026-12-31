/* Menu rapide à la manette (croix droite), d'après le menu circulaire de Controlify : ce qu'un clavier donne et pas une manette. Commun aux deux couches LWJGL. */
#ifndef PS4_ROUE_H
#define PS4_ROUE_H
#include "clavier.h"
/* Ce que le choix fait : une touche, F3 et une touche, ou une commande de triche tapée dans la discussion. */
enum { ROUE_RIEN, ROUE_TOUCHE, ROUE_F3, ROUE_COMMANDE, ROUE_DEUX };        /* DEUX : une touche de mod avec Ctrl, Maj ou Alt */
typedef struct { int genre, code2, code3; const char *commande; int avec; } RoueChoix;
void roueDossier(const char *d);            /* où est options.txt */
void roueOuvrir(int joueur, int ouvrir);
int roueOuverte(int joueur);
/* boutons et stick droit de cet instant ; vrai quand un choix vient d'être fait (elle est alors refermée) */
int roueLire(int joueur, unsigned int boutons, const int stick[2], const int gauche[2], RoueChoix *choix);
void roueDessiner(int joueur, int w, int h, ClavierRect rect, void *ctx);
#endif
