/* Où en est le démarrage du jeu, lu dans ce qu'il écrit : pour l'écran de préparation. */
#ifndef ATTENTE_H
#define ATTENTE_H
void attenteZero(void);                 /* nouveau jeu */
void attenteLigne(const char *l);       /* une ligne du journal, sans son retour ; appelée de n'importe quel fil */
int attentePourcent(void);              /* 0 à 99, ne recule jamais */
const char *attenteEtape(void);         /* clé française de l'étape, jamais NULL */
#endif
