#ifndef DISTANT_H
#define DISTANT_H
#include <stdint.h>
/* Ordre d'un joueur à distance (commande « piloter ») : 200 ms de clavier et de souris,
 * en six tranches. touches : codes LWJGL, 0 : rien, 256 à 258 : boutons de la souris. */
typedef struct { int16_t dx, dy, molette, touches[6][8]; } Ordre;
void distantOrdre(const Ordre *o);
int padMenu(void);     /* 1 : un menu est ouvert (pointeur visible) */
#endif
