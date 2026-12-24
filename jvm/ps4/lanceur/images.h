/* Les images de Modrinth pour l'écran : demandées en dessinant, chargées par deux fils, gardées sur disque et en mémoire, toutes deux bornées.
 * Tout s'appelle depuis le fil d'affichage. */
#ifndef IMAGES_H
#define IMAGES_H
enum { IMG_ICONE, IMG_ENTETE, IMG_GRANDE, IMG_VIGNETTE };
void imagesInit(const char *dossier);       /* cache : dossier/meta/images */
void imagesTour(void);                      /* au début de chaque image : ce qui n'est plus demandé est abandonné */
/* Texture prête (et ses dimensions), sinon 0 : dessiner la forme générique. L'ordre des demandes fait la priorité. */
int imagesTex(const char *url, int genre, int *l, int *h);
int imagesEchec(const char *url, int genre);
int imagesEnCours(void);                    /* demandes pas encore servies (pour les essais) */
void imagesFin(void);                       /* arrête les fils et rend les textures */
#endif
