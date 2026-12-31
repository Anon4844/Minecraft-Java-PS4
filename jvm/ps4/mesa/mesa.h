#ifndef PS4_MESA_H
#define PS4_MESA_H
int mesaOuvrir(int w, int h, int trois);    /* 0 si le pilote Mesa a pris l'écran ; trois : contexte 3.2 */
void *mesaFonction(const char *nom);
int mesaAttacher(int oui);                   /* prend ou rend le contexte pour le fil appelant */
void mesaMontrer(int px, int py, int voir, int haut);
void *rangementFonction(const char *nom);     /* comme mesaFonction, pour le jeu : les textures inutilisées peuvent être mises de côté */
void rangementImage(void);                    /* une fois par image */
int ps4_images_mo(int *sur);                  /* dans Mesa : Mo d'images pris, et la taille de la réserve */
#endif
