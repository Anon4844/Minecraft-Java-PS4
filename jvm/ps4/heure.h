/* Heure juste dans notre processus, sans jamais toucher à l'horloge de la console (souvent fausse sur une PS4 jamais
 * reliée au PSN : Java et le launcher refusaient alors les certificats). Voir heure.c. */
#ifndef HEURE_H
#define HEURE_H
#include <stddef.h>
void heureDemarrer(const char *dossier);    /* dernier décalage connu, puis demande SNTP dans un fil à part */
void heureRelancer(void);                   /* nouvelle demande si aucune n'a encore abouti */
int heureAttendre(int ms);                  /* au plus ms ; 1 : un serveur a répondu */
void heureFiger(void);                      /* avant Java : le décalage ne change plus dans ce processus */
int heureSerie(void);                       /* change à chaque nouveau décalage appliqué */
void heureEtat(char *o, size_t max);        /* heure système, heure corrigée, origine */
#endif
