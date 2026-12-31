/* Clavier à l'écran, pour écrire à la manette : un par joueur, commun aux deux couches LWJGL. */
#ifndef PS4_CLAVIER_H
#define PS4_CLAVIER_H
/* touche au code de LWJGL 2 et de GLFW (0 : aucune), et caractère (0 : aucun) */
typedef struct { int code2, code3, car; } ClavierFrappe;
#define CLAVIER_MAX 8
void clavierOuvrir(int joueur, int ouvrir);
int clavierOuvert(int joueur);
/* boutons enfoncés à cet instant ; renvoie le nombre de frappes écrites dans f */
int clavierLire(int joueur, unsigned int boutons, ClavierFrappe f[CLAVIER_MAX]);
/* dessine des rectangles pleins dans la zone de ce joueur, origine en haut à gauche, rgb 0xRRVVBB */
typedef void (*ClavierRect)(void *ctx, int x, int y, int w, int h, unsigned int rgb);
void clavierDessiner(int joueur, int w, int h, ClavierRect rect, void *ctx);
/* texte centré sur (cx, cy), police du clavier, e : taille d'un point */
void clavierTexte(ClavierRect rect, void *ctx, int cx, int cy, int e, const char *utf8, unsigned int rgb);
#endif
