/* Essais des mises à jour sur PC : le vrai maj.c et le vrai bascule.h, avec un faux réseau (les fichiers d'un dossier),
 * une clé d'essai, et le code de démarrage repris de ssh/chargeur.c (voir lancer.sh). */
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "bascule.h"
#include "https.h"
#include "maj.h"
#include "version.h"

void coupure(void) {            /* COUPE=n : le courant s'arrête au n-ième point */
    static int reste = -1;
    if(reste < 0) reste = getenv("COUPE") ? atoi(getenv("COUPE")) : 0;
    if(reste > 0 && --reste == 0) _exit(99);
}
long long placeEssai(const char *d) { (void)d; return getenv("LIBRE") ? atoll(getenv("LIBRE")) : 1LL << 40; }
int ps4Seed(unsigned char *o, unsigned n) { memset(o, 1, n); return 0; }
void redemarrer(void) {}

/* ---- faux réseau : la dernière partie de l'adresse est le nom d'un fichier de SERVEUR ---- */
char https_erreur[320];
struct Connexion { int (*permis)(const char *); char hote[80], entete[300]; };
Connexion *httpsOuvrir(void) { return calloc(1, sizeof(Connexion)); }
void httpsFermer(Connexion *c) { free(c); }
void httpsFiltre(Connexion *c, int (*permis)(const char *)) { c->permis = permis; }
int httpsEntete(Connexion *c, const char *hote, const char *l) { snprintf(c->hote, sizeof(c->hote), "%s", hote ? hote : ""); snprintf(c->entete, sizeof(c->entete), "%s", l ? l : ""); return 0; }
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui) {
    char p[700], b[1000];
    const char *n = strrchr(url, '/') + 1;
    FILE *d;
    long reste = -1;
    int k;
    (void)type; (void)corps;
    if(c->permis != NULL && !c->permis(url)) { printf("adresse refusee %s\n", url); return -1; }
    if(getenv("HORSLIGNE")) return -1;
    printf("demande %s\n", n); if(getenv("ADRESSES")) printf("%s [%s] %d\n", url, c->hote, (int)strlen(c->entete));
    if(getenv("PRIVE")) {        /* dépôt privé : rien sans le bon jeton, et seulement par l'API */
        char t[340];
        snprintf(t, sizeof(t), "Authorization: Bearer %s", getenv("PRIVE"));
        if(strncmp(url, "https://api.github.com/", 23) != 0 || strcmp(c->hote, "api.github.com") != 0 || strcmp(c->entete, t) != 0) return 404;
    } else if(c->entete[0] && strncmp(url, "https://api.github.com/", 23) == 0) return 401;
    snprintf(p, sizeof(p), "%s/%s", getenv("SERVEUR"), strcmp(n, "latest") ? n : "latest.json");
    if((d = fopen(p, "rb")) == NULL) return 404;
    if(getenv("COUPE_RESEAU") && strcmp(getenv("COUPE_RESEAU"), n) == 0) { struct stat s; stat(p, &s); reste = s.st_size / 2; }
    while(reste != 0 && (k = fread(b, 1, reste > 0 && reste < (long)sizeof(b) ? (size_t)reste : sizeof(b), d)) > 0) {
        if(reste > 0) reste -= k;
        if(f(qui, b, k)) { fclose(d); return -2; }
    }
    fclose(d);
    return reste == 0 ? -1 : 200;
}

/* ---- démarrage : le code de chargeur.c, et un chargement feint ---- */
#define NOUVEAU ATELIER "/nouveau.elf"
#define DEBUG_ELF ATELIER "/debug/nouveau.elf"
static void *const debug_lien[2];
#define TEMOIN  ATELIER "/nouveau.essai"
#define SUITE ATELIER "/suite.txt"
static void dire(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); }
/* Un programme qui commence par « CASSE » ne se charge pas. */
static void chargerFichier(const char *nom, const char *options, void *at_exit) {
    char t[100];
    (void)options; (void)at_exit;
    if(majLireTexte(nom, t, sizeof(t)) < 0 || strncmp(t, "CASSE", 5) == 0) return;
    close(open(TEMOIN, O_WRONLY | O_CREAT, 0666));
    t[strcspn(t, "\n")] = 0;
    printf("charge %s\n", t);
    fflush(stdout);
    _exit(0);
}
#include "demarrage.h"

static void attendre(void) { int i; for(i = 0; i < 20000 && majOccupe(); i++) usleep(1000); }
static void dire_vue(void) { MajVue v; majVoir(&v); printf("etat %d version %s taille %ld ratee %d erreur %s\n", v.etat, v.version, v.taille, v.ratee, v.erreur); }
int main(int c, char **a) {
    const char *q = c > 1 ? a[1] : "";
    setvbuf(stdout, NULL, _IOLBF, 0);
    if(!strcmp(q, "chercher") || !strcmp(q, "installer")) {
        majInit(ATELIER, "app"); majVerifier(); attendre(); dire_vue();
        if(!strcmp(q, "installer")) { majInstaller(); attendre(); dire_vue(); }
    } else if(!strcmp(q, "auto")) {          /* installation d'office, puis avec un jeu lancé */
        int i; majInit(ATELIER, "app"); majVerifier(); attendre();
        majTour(0, 0); printf("occupe %d\n", majOccupe());
        majTour(1, 0); for(i = 0; i < 3; i++) { attendre(); majTour(1, 0); } dire_vue();
    } else if(!strcmp(q, "demarrer")) { chargerNouveau(NULL, NULL); puts("charge PKG"); }
    else if(!strcmp(q, "confirmer")) majConfirmer(ATELIER, c > 2 ? a[2] : "01.01");
    else if(!strcmp(q, "comparer")) printf("%d %d\n", majComparer(a[2], a[3]), majVersionValide(a[2]));
    else return 2;
    return 0;
}
