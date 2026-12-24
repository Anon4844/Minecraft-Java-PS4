#ifndef ATELIER_H
#define ATELIER_H
#define ATELIER "/data/mcps4"
#define ATELIER_PORT 2222

typedef struct { void *ssh; int closed; } Sortie;
int sshStart(void);
int sshWrite(Sortie *o, const void *data, int n);       /* -1 : client parti */
int sshRead(Sortie *o, void *data, int n);              /* exactement n octets ; -1 : client parti */

int commande(Sortie *o, const char *ligne);             /* renvoie le code de sortie */
int atelierMain(void);                                  /* ne revient pas */

int runJava(const char *args_file);                     /* main.c */
#ifndef PS4_JAVA
#define PS4_JAVA 8                                      /* version de Java de cet exécutable */
#endif
int preparerSuite(const char *moteur, const char *options);      /* moteur et jeu du prochain démarrage */
void chargerSuite(void);
extern char *java_demande;                              /* main.c : options reçues d'un autre moteur, ou NULL */
void chargerNouveau(void *start_args, void *at_exit);   /* ne revient pas si la mise à jour démarre */
#endif
