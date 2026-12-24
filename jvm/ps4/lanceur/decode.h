/* Images venues du réseau (WebP, PNG, JPEG, GIF) vers des pixels R V B A, sans confiance : octets et dimensions bornés avant de décoder. */
#ifndef DECODE_H
#define DECODE_H
#include <stddef.h>
#define IMAGE_OCTETS (2 * 1024 * 1024)      /* au-delà, ni gardée ni décodée */
#define IMAGE_COTE 4096
#define IMAGE_POINTS (4 * 1024 * 1024)      /* largeur x hauteur */
/* Réduite pour tenir dans boiteL x boiteH (jamais agrandie) ; première image d'une animation. NULL : refusée ou abîmée. À libérer par free. */
unsigned char *imageDecoder(const unsigned char *d, size_t n, int boiteL, int boiteH, int *l, int *h);
#endif
