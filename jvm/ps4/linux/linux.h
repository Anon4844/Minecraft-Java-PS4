/* Bibliothèques Linux (x86-64) des mods, chargées telles quelles depuis le mod du joueur. Voir charger.c. */
#ifndef LINUX_H
#define LINUX_H
typedef struct So So;
So *soOuvrir(const char *chemin);               /* NULL : refusée, soErreur() dit pourquoi */
void *soSymbole(So *s, const char *nom);
int soEst(const void *poignee);                 /* cette poignée vient-elle de soOuvrir ? */
const char *soErreur(void);
void soFilFini(void);                           /* à la fin d'un fil : destructeurs et variables par fil */
/* linux.c : une fonction du système, telle qu'un programme Linux l'attend ; NULL si on ne l'a pas */
void *linuxFonction(const char *nom);
int soDestructeur(void (*f)(void *), void *objet, void *so);
struct linux_objet { unsigned long long drapeaux; void *debut, *fin, *carte, *cadre; unsigned long long reste[7]; };
int soObjet(void *adresse, struct linux_objet *o);
const char *soFichier(const void *adresse, void **base);
int soParcourir(int (*f)(void *info, size_t taille, void *donnee), void *donnee);
void *soVariable(size_t *index);                /* __tls_get_addr */
void *linuxJava(const char *nom);               /* java.c : ce que notre programme donne aux bibliothèques de Java */
extern int linuxDessin;
#endif
