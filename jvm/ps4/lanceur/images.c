/* Voir images.h. */
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "decode.h"
#include "gfx.h"
#include "https.h"
#include "images.h"

#define CASES 160
#define MEMOIRE (24 << 20)          /* textures */
#define DISQUE (64L << 20)
#define FILS 2
enum { VIDE, ATTENTE, EN_COURS, DECODEE, PRETE, ECHEC };
typedef struct { char url[200]; int genre, etat, tex, l, h; unsigned long tour, ordre; unsigned char *pixels; size_t octets; } Case;
static const int boites[][2] = { { 128, 128 }, { 640, 360 }, { 760, 400 }, { 192, 120 } };
static Case cases[CASES];
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t arrivee = PTHREAD_COND_INITIALIZER;
static volatile unsigned long tour = 10;
static volatile int generation;     /* change quand les fils doivent finir */
static int lances, ecritures;
static size_t memoire;
static unsigned long ordre;
static char dossier[320];

static int permis(const char *u) { return strncmp(u, "https://cdn.modrinth.com/", 25) == 0 || strncmp(u, "https://cdn-raw.modrinth.com/", 29) == 0; }
static int voulue(const Case *c) { return tour - c->tour <= 2; }

/* ---- disque ---- */
static void nomDe(const char *url, char *o, int max) {
    unsigned long long a = 14695981039346656037ull, b = 0x84222325cbf29ce4ull;
    for(; *url; url++) { a = (a ^ (unsigned char)*url) * 1099511628211ull; b = (b + (unsigned char)*url) * 0x9E3779B97F4A7C15ull; b ^= b >> 29; }
    snprintf(o, max, "%s/%016llx%016llx", dossier, a, b);
}
typedef struct { char nom[64]; long taille, date; } Fichier;
static int parDate(const void *a, const void *b) { long x = ((const Fichier *)a)->date, y = ((const Fichier *)b)->date; return (x > y) - (x < y); }
static void purger(void) {                  /* les plus anciens d'abord, jusqu'aux trois quarts */
    static pthread_mutex_t v = PTHREAD_MUTEX_INITIALIZER;
    Fichier *f = NULL, *g;
    DIR *d;
    struct dirent *e;
    struct stat s;
    char p[640];
    long total = 0;
    int n = 0, cap = 0, i;
    pthread_mutex_lock(&v);
    if((d = opendir(dossier)) != NULL) {
        while((e = readdir(d)) != NULL) {
            if(e->d_name[0] == '.' || strlen(e->d_name) >= sizeof(f->nom)) continue;
            snprintf(p, sizeof(p), "%s/%s", dossier, e->d_name);
            if(stat(p, &s) != 0 || !S_ISREG(s.st_mode)) continue;
            if(n == cap) { if((g = realloc(f, (cap = cap * 2 + 256) * sizeof(*f))) == NULL) break; f = g; }
            snprintf(f[n].nom, sizeof(f[n].nom), "%s", e->d_name); f[n].taille = s.st_size; f[n].date = s.st_mtime; total += s.st_size; n++;
        }
        closedir(d);
    }
    if(total > DISQUE) {
        qsort(f, n, sizeof(*f), parDate);
        for(i = 0; i < n && total > DISQUE / 4 * 3; i++) { snprintf(p, sizeof(p), "%s/%s", dossier, f[i].nom); if(unlink(p) == 0) total -= f[i].taille; }
    }
    free(f);
    pthread_mutex_unlock(&v);
}
typedef struct { unsigned char *d; size_t n; Case *c; int generation, abandon; } Recu;
static int recevoir(void *q, const void *d, int n) {
    Recu *r = q;
    if(r->generation != generation || !voulue(r->c)) return r->abandon = 1;       /* page quittée */
    if(r->n + n > IMAGE_OCTETS) { r->n = IMAGE_OCTETS + 1; return 1; }
    memcpy(r->d + r->n, d, n); r->n += n;
    return 0;
}

/* ---- fils ---- */
static Case *suivante(void) {
    Case *m = NULL;
    int i;
    for(i = 0; i < CASES; i++) {
        Case *c = &cases[i];
        if(c->etat != ATTENTE || !voulue(c)) continue;
        if(m == NULL || c->tour > m->tour + 1 || (c->tour + 1 >= m->tour && c->ordre < m->ordre)) m = c;
    }
    return m;
}
static void *fil(void *a) {
    int gen = (int)(long)a;
    Connexion *web = httpsOuvrir();
    unsigned char *tampon = malloc(IMAGE_OCTETS);
    if(web != NULL) httpsFiltre(web, permis);
    purger();
    pthread_mutex_lock(&verrou);
    while(gen == generation && web != NULL && tampon != NULL) {
        Case *c = suivante();
        char f[400], tmp[420], url[200];
        unsigned char *p = NULL;
        Recu r = { tampon, 0, c, gen, 0 };
        FILE *d;
        int l = 0, h = 0, genre, code = 200, neuf = 0;
        if(c == NULL) { pthread_cond_wait(&arrivee, &verrou); continue; }
        c->etat = EN_COURS; genre = c->genre; snprintf(url, sizeof(url), "%s", c->url);      /* une case EN_COURS n'est jamais reprise */
        pthread_mutex_unlock(&verrou);
        nomDe(url, f, sizeof(f));
        if((d = fopen(f, "rb")) != NULL) { r.n = fread(tampon, 1, IMAGE_OCTETS, d); fclose(d); }
        else { code = httpsDemander(web, url, NULL, NULL, recevoir, &r); neuf = 1; }
        if(code == 200 && r.n <= IMAGE_OCTETS) p = imageDecoder(tampon, r.n, boites[genre][0], boites[genre][1], &l, &h);
        if(p != NULL && neuf) {
            snprintf(tmp, sizeof(tmp), "%s.%d.tmp", f, (int)(c - cases));
            if((d = fopen(tmp, "wb")) != NULL) {
                int ok = fwrite(tampon, 1, r.n, d) == r.n;
                ok &= fclose(d) == 0;
                if(!ok || rename(tmp, f) != 0) unlink(tmp);
                else if(__sync_add_and_fetch(&ecritures, 1) % 32 == 0) purger();
            }
        } else if(p == NULL && !neuf) unlink(f);
        pthread_mutex_lock(&verrou);
        if(gen != generation) { free(p); break; }
        if(p != NULL) { c->pixels = p; c->l = l; c->h = h; c->etat = DECODEE; }
        else c->etat = r.abandon ? ATTENTE : ECHEC;
    }
    pthread_mutex_unlock(&verrou);
    httpsFermer(web); free(tampon);
    return NULL;
}

/* ---- affichage ---- */
void imagesInit(const char *racine) {
    char p[320];
    snprintf(p, sizeof(p), "%s/meta", racine); mkdir(p, 0777);
    snprintf(dossier, sizeof(dossier), "%s/meta/images", racine); mkdir(dossier, 0777);
}
void imagesTour(void) { pthread_mutex_lock(&verrou); tour++; ordre = 0; pthread_mutex_unlock(&verrou); }
static void vider(Case *c) {
    if(c->tex > 0) { gfxTexFree(c->tex); memoire -= c->octets; }
    free(c->pixels);
    memset(c, 0, sizeof(*c));
}
/* La plus ancienne des cases qui ne servent pas à cette image (avec texture seulement, ou toutes). */
static Case *ancienne(int texture) {
    Case *m = NULL;
    int i;
    for(i = 0; i < CASES; i++) {
        Case *c = &cases[i];
        if(c->etat == EN_COURS || c->tour >= tour - 1 || (texture && c->tex <= 0)) continue;
        if(c->etat == VIDE) { if(!texture) return c; continue; }
        if(m == NULL || c->tour < m->tour) m = c;
    }
    return m;
}
static void televerser(Case *c) {
    uint32_t *p;
    Case *v;
    size_t n = (size_t)((c->l + 63) & ~63) * c->h * 4;
    int pas, y;
    while(memoire + n > MEMOIRE && (v = ancienne(1)) != NULL) vider(v);
    if(memoire + n > MEMOIRE || (c->tex = gfxTexCreate(c->l, c->h)) <= 0) { c->tex = 0; return; }      /* plus tard */
    p = gfxTexPixels(c->tex, &pas);
    for(y = 0; y < c->h; y++) memcpy(p + (size_t)y * pas, c->pixels + (size_t)y * c->l * 4, (size_t)c->l * 4);
    free(c->pixels); c->pixels = NULL; c->octets = n; memoire += n; c->etat = PRETE;
}
static Case *chercher(const char *url, int genre) {
    int i;
    for(i = 0; i < CASES; i++) if(cases[i].etat != VIDE && cases[i].genre == genre && strcmp(cases[i].url, url) == 0) return &cases[i];
    return NULL;
}
int imagesTex(const char *url, int genre, int *l, int *h) {
    Case *c;
    int t = 0;
    if(url == NULL || !permis(url) || strlen(url) >= sizeof(c->url) || !dossier[0]) return 0;
    pthread_mutex_lock(&verrou);
    if((c = chercher(url, genre)) == NULL && (c = ancienne(0)) != NULL) {
        vider(c);
        snprintf(c->url, sizeof(c->url), "%s", url); c->genre = genre; c->etat = ATTENTE;
    }
    if(c != NULL) {
        if(c->etat == ECHEC && tour - c->tour > 300) c->etat = ATTENTE;       /* quittée depuis un moment : le réseau a pu revenir */
        if(c->tour != tour) { c->tour = tour; c->ordre = ordre++; }
        if(c->etat == DECODEE) televerser(c);
        if(c->etat == PRETE) { t = c->tex; if(l) *l = c->l; if(h) *h = c->h; }
        if(c->etat == ATTENTE) {
            while(lances < FILS) {
                pthread_t f; pthread_attr_t a;
                int ok;
                pthread_attr_init(&a); pthread_attr_setstacksize(&a, 1 << 20); pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
                ok = pthread_create(&f, &a, fil, (void *)(long)generation) == 0;
                pthread_attr_destroy(&a);
                if(!ok) break;
                lances++;
            }
            pthread_cond_signal(&arrivee);
        }
    }
    pthread_mutex_unlock(&verrou);
    return t;
}
int imagesEchec(const char *url, int genre) {
    Case *c;
    int e;
    pthread_mutex_lock(&verrou);
    c = chercher(url, genre); e = c != NULL && c->etat == ECHEC;
    pthread_mutex_unlock(&verrou);
    return e;
}
int imagesEnCours(void) {
    int i, n = 0;
    pthread_mutex_lock(&verrou);
    for(i = 0; i < CASES; i++) if((cases[i].etat == ATTENTE || cases[i].etat == EN_COURS || cases[i].etat == DECODEE) && voulue(&cases[i])) n++;
    pthread_mutex_unlock(&verrou);
    return n;
}
void imagesFin(void) {
    int i;
    pthread_mutex_lock(&verrou);
    generation++; lances = 0;
    /* une case en cours appartient encore à un fil : il s'arrête de lui-même sans y toucher */
    for(i = 0; i < CASES; i++) vider(&cases[i]);
    pthread_cond_broadcast(&arrivee);
    pthread_mutex_unlock(&verrou);
}
