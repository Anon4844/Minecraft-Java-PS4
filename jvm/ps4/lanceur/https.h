/* Client HTTPS (wolfSSL, ou Mbed TLS dans la variante PUBLIC) : certificats vérifiés, connexions gardées ouvertes. Une Connexion par thread. */
#ifndef HTTPS_H
#define HTTPS_H
#include <stddef.h>
typedef struct Connexion Connexion;
typedef int (*Recevoir)(void *qui, const void *data, int n);        /* autre que 0 : abandonner */
int httpsInit(void);
Connexion *httpsOuvrir(void);
void httpsFermer(Connexion *c);
void httpsFiltre(Connexion *c, int (*permis)(const char *url));     /* vérifié à chaque adresse, redirections comprises */
/* Code HTTP, ou négatif si le réseau a échoué. corps != NULL : POST de ce type. */
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui);
char *httpsTexte(Connexion *c, const char *url, int *code);         /* à libérer ; NULL si le code n'est pas 200 */
extern char https_erreur[320];
#endif
