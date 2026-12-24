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
/* Pour la demande suivante seulement : à partir de cet octet (réponse 206 ; 200 : le serveur renvoie tout). */
void httpsDepuis(Connexion *c, long octet);
int httpsCode(Connexion *c);                                        /* code de la réponse dont le corps arrive */
/* Ligne d'en-tête envoyée à ce seul hôte (« Authorization: ... ») ; NULL : plus aucune. */
int httpsEntete(Connexion *c, const char *hote, const char *ligne);
char *httpsPoster(Connexion *c, const char *url, const char *type, const char *corps, int *code);      /* réponse quel que soit le code, à libérer */
/* Code HTTP, ou négatif si le réseau a échoué. corps != NULL : POST de ce type. */
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui);
char *httpsTexte(Connexion *c, const char *url, int *code);         /* à libérer ; NULL si le code n'est pas 200 */
extern char https_erreur[320];
#endif
