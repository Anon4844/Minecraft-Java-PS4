#ifndef PS4_MESA_H
#define PS4_MESA_H
int mesaOuvrir(int w, int h, int trois);    /* 0 si le pilote Mesa a pris l'écran ; trois : contexte 3.2 */
void *mesaFonction(const char *nom);
void mesaMontrer(int px, int py, int voir, int haut);
#endif
