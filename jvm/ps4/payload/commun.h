/* SSH permanent (payload) : ce que partagent le serveur, les commandes et le système. */
#ifndef COMMUN_H
#define COMMUN_H
#include <stddef.h>

#ifndef PORT
#define PORT 2223                       /* 2222 reste à l'atelier de l'application */
#endif
#ifndef DOSSIER
#define DOSSIER "/data/ssh_payload"     /* clé de la console et journal */
#endif
#ifndef RACINE
#define RACINE "/data"                  /* dossier par défaut des commandes et de sftp */
#endif
#define TITRE  "MCPS00189"              /* notre application (ps4/build_pkg.sh) */

typedef struct { void *ssh; int closed; } Sortie;
int sshWrite(Sortie *o, const void *data, int n);       /* -1 : client parti */
int commande(Sortie *o, const char *ligne);             /* renvoie le code de sortie */
void arretDemande(void);

int serveurOuvrir(void);                /* 0 : port réservé ; -1 : déjà lancé ou impossible */
void serveurTourner(void);              /* revient après « arreter » */

/* système (systeme_ps4.c ou systeme_pc.c) */
void journal(const char *fmt, ...);
void sysNotifier(const char *texte);
void sysEtat(char *out, size_t n);
int sysLancer(const char *titre, char *out, size_t n);
int sysFermer(const char *titre, char *out, size_t n);
int sysTourne(const char *titre);       /* pid, 0 : non, -1 : impossible à savoir */
int sysTuer(char *out, size_t n);
int sysClore(char *out, size_t n);
int sysReprendre(char *out, size_t n);
void sysProcessus(Sortie *o);
void sysPreparerSocket(int fd);
long sysMaintenant(void);               /* secondes d'horloge, pour repérer une veille */

void *memAllouer(size_t n);             /* memoire.c */
void memRendre(void *p);
void *memRetailler(void *p, size_t n);
#endif
