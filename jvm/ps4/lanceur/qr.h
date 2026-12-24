/* Code QR d'une adresse courte : versions 1 à 4, correction M, mode octets (62 au plus). Sans dépendance. */
#ifndef QR_H
#define QR_H
#define QR_MAX 33
/* m[y * côté + x] : 1 noir. Renvoie le côté (21 à 33), 0 si le texte est trop long. La marge blanche (4 modules) est à l'affichage. */
int qrFaire(const char *texte, unsigned char m[QR_MAX * QR_MAX]);
#endif
