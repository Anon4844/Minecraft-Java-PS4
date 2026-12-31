#include <ctype.h>
#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/time.h>
#ifndef PUBLIC
#include <wolfssl/ssl.h>
#endif
#include "https.h"
#include "langues.h"
#include "racines.h"            /* racines_pem[] : autorités de confiance de Mozilla */

#ifdef PUBLIC
#include "tls_mbed.h"
#else
typedef WOLFSSL Tls;
#endif
struct Connexion { int (*permis)(const char *url); char hote[128]; int fd; Tls *ssl; char buf[16384]; int n, p; long depuis; int code; char ehote[128], *entete; };
#ifndef PUBLIC
static WOLFSSL_CTX *ctx;
#endif
char https_erreur[320];
/* heure.c (console) : absent des programmes d'essai sur PC, d'où « weak ». */
int heureSerie(void) __attribute__((weak));
int heureAttendre(int ms) __attribute__((weak));
void heureRelancer(void) __attribute__((weak));
static int serie(void) { return heureSerie != NULL ? heureSerie() : 0; }

int httpsInit(void) {
#ifdef PUBLIC
    static int pret;
    int rc = pret ? 0 : tlsInit();
    pret = rc == 0;
    return rc;
#else
    static int vue;
    int s = serie();
    if(ctx != NULL && s == vue) return 0;
    /* wolfSSL écarte au chargement les autorités que l'heure dit périmées : on recharge quand elle a été corrigée.
     * L'ancien contexte n'est pas libéré, un autre fil peut s'en servir (deux ou trois fois au plus). */
    if(wolfSSL_Init() != WOLFSSL_SUCCESS || (ctx = wolfSSL_CTX_new(wolfTLS_client_method())) == NULL) return -1;
    vue = s;
    wolfSSL_CTX_SetMinVersion(ctx, WOLFSSL_TLSV1_2);
    if(wolfSSL_CTX_load_verify_buffer_ex(ctx, (const unsigned char *)racines_pem, sizeof(racines_pem) - 1, WOLFSSL_FILETYPE_PEM, 0,
                                         WOLFSSL_LOAD_FLAG_IGNORE_ERR) != WOLFSSL_SUCCESS) return -2;
    wolfSSL_CTX_set_verify(ctx, WOLFSSL_VERIFY_PEER, NULL);
    return 0;
#endif
}
static void raccrocher(Connexion *c) {
#ifdef PUBLIC
    if(c->ssl != NULL) { tlsLiberer(c->ssl); c->ssl = NULL; }
#else
    if(c->ssl != NULL) { wolfSSL_free(c->ssl); c->ssl = NULL; }
#endif
    if(c->fd >= 0) { close(c->fd); c->fd = -1; }
    c->hote[0] = 0; c->n = c->p = 0;
}
Connexion *httpsOuvrir(void) { Connexion *c = calloc(1, sizeof(*c)); if(c != NULL) c->fd = -1; return c; }
void httpsFermer(Connexion *c) { if(c != NULL) { raccrocher(c); free(c->entete); free(c); } }
void httpsDepuis(Connexion *c, long octet) { c->depuis = octet; }
int httpsCode(Connexion *c) { return c->code; }
int httpsEntete(Connexion *c, const char *hote, const char *ligne) {
    free(c->entete); c->entete = NULL;
    if(ligne == NULL) return 0;
    if(strpbrk(ligne, "\r\n") != NULL || (c->entete = strdup(ligne)) == NULL) return -1;       /* une seule ligne : rien à glisser derrière */
    snprintf(c->ehote, sizeof(c->ehote), "%s", hote);
    return 0;
}
void httpsFiltre(Connexion *c, int (*permis)(const char *url)) { c->permis = permis; }

static int appeler(Connexion *c, const char *hote) {
    struct addrinfo demande, *h = NULL;
    struct sockaddr_in a;
    struct timeval tv = { 20, 0 };
    int un = 1, essai = 0, heure;
    if(c->ssl != NULL && strcmp(c->hote, hote) == 0) return 0;
encore:
    heure = serie();
#ifndef PUBLIC
    {
        static pthread_mutex_t v = PTHREAD_MUTEX_INITIALIZER;
        pthread_mutex_lock(&v); httpsInit(); pthread_mutex_unlock(&v);
    }
#endif
    raccrocher(c);
    memset(&a, 0, sizeof(a));
    {
        static pthread_mutex_t v = PTHREAD_MUTEX_INITIALIZER;       /* une recherche de nom à la fois */
        int rc;
        memset(&demande, 0, sizeof(demande)); demande.ai_family = AF_INET; demande.ai_socktype = SOCK_STREAM;
        pthread_mutex_lock(&v); rc = getaddrinfo(hote, NULL, &demande, &h); pthread_mutex_unlock(&v);      /* passe par net_ps4.c sur la console */
        if(rc != 0 || h == NULL) { snprintf(https_erreur, sizeof(https_erreur), _T("%s introuvable"), hote); return -1; }
        a.sin_addr = ((struct sockaddr_in *)h->ai_addr)->sin_addr; freeaddrinfo(h);
    }
    a.sin_family = AF_INET; a.sin_port = htons(443);
    if((c->fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) { snprintf(https_erreur, sizeof(https_erreur), _T("socket : %d"), errno); return -1; }
    setsockopt(c->fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)); setsockopt(c->fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    setsockopt(c->fd, IPPROTO_TCP, TCP_NODELAY, &un, sizeof(un));
    if(connect(c->fd, (struct sockaddr *)&a, sizeof(a)) != 0) { snprintf(https_erreur, sizeof(https_erreur), _T("%s ne repond pas (%d)"), hote, errno); raccrocher(c); return -1; }
#ifdef PUBLIC
    {
        int e; char t[100];
        if((c->ssl = tlsOuvrir(c->fd, hote, &e, t, sizeof(t))) == NULL) {
            snprintf(https_erreur, sizeof(https_erreur), _T("%s : connexion sure refusee (%d %.80s)"), hote, e, t);
            goto refus;
        }
    }
#else
    if((c->ssl = wolfSSL_new(ctx)) == NULL || wolfSSL_UseSNI(c->ssl, WOLFSSL_SNI_HOST_NAME, hote, strlen(hote)) != WOLFSSL_SUCCESS
            || wolfSSL_check_domain_name(c->ssl, hote) != WOLFSSL_SUCCESS || wolfSSL_set_fd(c->ssl, c->fd) != WOLFSSL_SUCCESS
            || wolfSSL_connect(c->ssl) != WOLFSSL_SUCCESS) {
        int e = c->ssl != NULL ? wolfSSL_get_error(c->ssl, 0) : 0; char t[80] = "";
        wolfSSL_ERR_error_string(e, t);
        snprintf(https_erreur, sizeof(https_erreur), _T("%s : connexion sure refusee (%d %.80s)"), hote, e, t);
        goto refus;
    }
#endif
    snprintf(c->hote, sizeof(c->hote), "%s", hote);
    return 0;
refus:
    raccrocher(c);
    if(!essai++ && heureAttendre != NULL) {       /* horloge fausse ? si l'heure juste arrive, on recommence une fois */
        heureRelancer(); heureAttendre(3000);
        if(serie() != heure) goto encore;
    }
    return -1;
}
static int remplir(Connexion *c) {
    if(c->p < c->n) return c->n - c->p;
#ifdef PUBLIC
    c->p = 0; c->n = tlsLire(c->ssl, c->buf, sizeof(c->buf));
#else
    c->p = 0; c->n = wolfSSL_read(c->ssl, c->buf, sizeof(c->buf));
#endif
    if(c->n < 0) c->n = 0;
    return c->n;
}
static int ligne(Connexion *c, char *out, int max) {
    int n = 0;
    for(;;) {
        if(remplir(c) <= 0) return -1;
        char x = c->buf[c->p++];
        if(x == '\n') break;
        if(x != '\r' && n < max - 1) out[n++] = x;
    }
    out[n] = 0;
    return n;
}
static int corpsRecu(Connexion *c, long n, Recevoir f, void *qui) {        /* n < 0 : jusqu'à la fin */
    while(n != 0) {
        int k = remplir(c);
        if(k <= 0) return n < 0 ? 0 : -1;
        if(n > 0 && k > n) k = n;
        if(f != NULL && f(qui, c->buf + c->p, k) != 0) return -2;
        c->p += k; if(n > 0) n -= k;
    }
    return 0;
}
static int unTour(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui, char *ailleurs, int max) {
    char hote[128], l[4096], *req, portee[64] = "";
    const char *plus, *accepte;
    const char *ch = url + 8;
    int n = strcspn(ch, "/"), code, neuve = c->ssl == NULL, morceaux = 0, garder = 1, rc;
    long taille = -1;
    if(strncmp(url, "https://", 8) != 0 || n >= (int)sizeof(hote)) { snprintf(https_erreur, sizeof(https_erreur), _T("adresse refusee")); return -1; }
    memcpy(hote, ch, n); hote[n] = 0; ch += n;
reprise:
    if(strcmp(c->hote, hote) != 0) neuve = 1;
    if(appeler(c, hote) != 0) return -1;
    plus = c->entete != NULL && strcmp(c->ehote, hote) == 0 ? c->entete : NULL;
    accepte = strstr(ch, "/releases/assets/") != NULL ? "application/octet-stream" : "*/*";     /* GitHub : le fichier, pas sa fiche */
    if(c->depuis > 0) snprintf(portee, sizeof(portee), "Range: bytes=%ld-\r\n", c->depuis);
    n = strlen(ch) + strlen(hote) + (corps ? strlen(corps) : 0) + (plus ? strlen(plus) : 0) + 500;
    if((req = malloc(n)) == NULL) return -1;
    if(corps) n = snprintf(req, n, "POST %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: lanceur-ps4/0.1\r\nAccept: application/json, */*;q=0.1\r\n%s%sContent-Type: %s\r\nContent-Length: %zu\r\n\r\n%s", *ch ? ch : "/", hote, plus ? plus : "", plus ? "\r\n" : "", type, strlen(corps), corps);
    else n = snprintf(req, n, "GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: lanceur-ps4/0.1\r\nAccept: %s\r\n%s%s%s\r\n", *ch ? ch : "/", hote, accepte, plus ? plus : "", plus ? "\r\n" : "", portee);
#ifdef PUBLIC
    rc = tlsEcrire(c->ssl, req, n); free(req);
#else
    rc = wolfSSL_write(c->ssl, req, n); free(req);
#endif
    if(rc != n || ligne(c, l, sizeof(l)) < 0) {
        raccrocher(c);
        if(!neuve) { neuve = 1; goto reprise; }     /* le serveur avait fermé la connexion gardée */
        snprintf(https_erreur, sizeof(https_erreur), _T("%s : reponse interrompue"), hote); return -1;
    }
    code = strncmp(l, "HTTP/1.", 7) == 0 ? atoi(l + 9) : -1;
    ailleurs[0] = 0; c->code = code;
    while((n = ligne(c, l, sizeof(l))) > 0) {
        char *v = strchr(l, ':');
        if(v == NULL) continue;
        *v++ = 0; while(*v == ' ') v++;
        if(strcasecmp(l, "content-length") == 0) taille = atol(v);
        else if(strcasecmp(l, "transfer-encoding") == 0) morceaux = strcasestr(v, "chunked") != NULL;
        else if(strcasecmp(l, "connection") == 0) garder = strcasecmp(v, "close") != 0;
        else if(strcasecmp(l, "location") == 0) snprintf(ailleurs, max, "%s", v);
    }
    if(n < 0) { raccrocher(c); return -1; }
    if(code >= 300 && code < 400 && ailleurs[0]) f = NULL; else ailleurs[0] = 0;
    if(code == 204 || code == 304) taille = 0;
    if(morceaux) {
        for(rc = 0; rc == 0; ) {
            if(ligne(c, l, sizeof(l)) < 0) { rc = -1; break; }
            taille = strtol(l, NULL, 16);
            if(taille <= 0) { while((n = ligne(c, l, sizeof(l))) > 0) ; break; }
            if((rc = corpsRecu(c, taille, f, qui)) == 0 && ligne(c, l, sizeof(l)) < 0) rc = -1;
        }
    } else { if(taille < 0) garder = 0; rc = corpsRecu(c, taille, f, qui); }
    if(rc != 0 || !garder) raccrocher(c);
    if(rc == -1) snprintf(https_erreur, sizeof(https_erreur), _T("%s : transfert coupe"), hote);
    return rc != 0 ? rc : code;
}
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui) {
    char ici[4096], la[4096];
    int i, code = -1;
    snprintf(ici, sizeof(ici), "%s", url);
    for(i = 0; i < 6; i++) {
        if(c->permis != NULL && !c->permis(ici)) { c->depuis = 0; snprintf(https_erreur, sizeof(https_erreur), _T("adresse refusee")); return -1; }
        code = unTour(c, ici, type, corps, f, qui, la, sizeof(la));
        if(code < 0 || la[0] == 0) break;
        if(la[0] == '/') { char *f2 = strchr(ici + 8, '/'); snprintf(f2 ? f2 : ici + strlen(ici), sizeof(ici) - (f2 ? f2 - ici : (long)strlen(ici)), "%s", la); }
        else snprintf(ici, sizeof(ici), "%s", la);
    }
    c->depuis = 0;
    return code;
}
typedef struct { char *p; size_t n, cap; } Texte;
static int ajouter(void *q, const void *d, int n) {
    Texte *t = q;
    if(t->n + n + 1 > t->cap) {
        char *p = realloc(t->p, t->cap = (t->n + n) * 2 + 4096);
        if(p == NULL || t->n > 64 << 20) return 1;
        t->p = p;
    }
    memcpy(t->p + t->n, d, n); t->n += n; t->p[t->n] = 0;
    return 0;
}
char *httpsTexte(Connexion *c, const char *url, int *code) {
    Texte t = { 0 };
    int rc = httpsDemander(c, url, NULL, NULL, ajouter, &t);
    if(code != NULL) *code = rc;
    if(rc != 200) { if(rc > 0) snprintf(https_erreur, sizeof(https_erreur), _T("reponse %d de %.120s"), rc, url); free(t.p); return NULL; }
    return t.p;
}
char *httpsPoster(Connexion *c, const char *url, const char *type, const char *corps, int *code) {
    Texte t = { 0 };
    *code = httpsDemander(c, url, type, corps, ajouter, &t);
    if(*code < 0) { free(t.p); return NULL; }
    return t.p != NULL ? t.p : strdup("");
}
