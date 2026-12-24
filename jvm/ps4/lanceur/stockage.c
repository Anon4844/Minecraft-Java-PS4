#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include "stockage.h"

typedef struct { long long octets; int fichiers, effacer; volatile int *arret; } Tour;
/* quels : 0 tout, 1 seulement les fichiers inachevés (.tmp, .part). */
static int inacheve(const char *n) { const char *p = strrchr(n, '.'); return p != NULL && (!strcmp(p, ".tmp") || !strcmp(p, ".part")); }
static void fichier(Tour *t, const char *chemin, const struct stat *s) {
    if(t->effacer && unlink(chemin) != 0) return;
    t->octets += s->st_size; t->fichiers++;
}
/* Parcourt un fichier ou un dossier. sauf : un nom à ignorer au premier niveau. Les dossiers vidés restent. */
static void parcourir(Tour *t, const char *chemin, int quels, const char *sauf, int fond) {
    struct stat s;
    struct dirent *e;
    char p[1024], (*noms)[256] = NULL, (*plus)[256];
    int n = 0, cap = 0, i;
    DIR *d;
    if((t->arret != NULL && *t->arret) || fond > 32 || lstat(chemin, &s) != 0) return;
    if(S_ISREG(s.st_mode)) { const char *nom = strrchr(chemin, '/'); if(!quels || inacheve(nom ? nom : chemin)) fichier(t, chemin, &s); return; }
    if(!S_ISDIR(s.st_mode) || (d = opendir(chemin)) == NULL) return;
    while((e = readdir(d)) != NULL) {       /* tout lire d'abord : effacer pendant la lecture fait sauter des entrées */
        if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || (sauf != NULL && !strcmp(e->d_name, sauf)) || strlen(e->d_name) > 255) continue;
        if(n == cap) { if((plus = realloc(noms, (cap = cap * 2 + 64) * sizeof(*noms))) == NULL) break; noms = plus; }
        strcpy(noms[n++], e->d_name);
    }
    closedir(d);
    for(i = 0; i < n; i++) if(snprintf(p, sizeof(p), "%s/%s", chemin, noms[i]) < (int)sizeof(p)) parcourir(t, p, quels, NULL, fond + 1);
    free(noms);
}
/* Chaque étage de racine/sous doit être un vrai dossier, pas un lien vers ailleurs. */
static int chemin(const char *racine, const char *sous, char *o, size_t max) {
    struct stat s;
    size_t r = strlen(racine), i;
    if(!*racine || racine[0] != '/' || snprintf(o, max, "%s%s%s", racine, *sous ? "/" : "", sous) >= (int)max) return 0;
    for(i = r; ; i++) if(o[i] == '/' || !o[i]) {
        char c = o[i]; int ok;
        o[i] = 0; ok = lstat(o, &s) == 0 && S_ISDIR(s.st_mode); o[i] = c;
        if(!ok) return 0;
        if(!c) return 1;
    }
}
static long long taille(const char *racine, const char *sous, const char *sauf, volatile int *arret) {
    Tour t = { 0, 0, 0, arret };
    char p[600];
    if(chemin(racine, sous, p, sizeof(p))) parcourir(&t, p, 0, sauf, 0);
    return t.octets;
}
/* Aucune instance : le dossier manque, ou ne contient rien. Au moindre doute, 0. */
static int sansInstance(const char *racine) {
    char p[600];
    struct stat s;
    struct dirent *e;
    DIR *d;
    int rien = 1;
    if(!chemin(racine, "launcher", p, sizeof(p))) return 0;
    strcat(p, "/instances");
    if(lstat(p, &s) != 0) return 1;
    if(!S_ISDIR(s.st_mode) || (d = opendir(p)) == NULL) return 0;
    while((e = readdir(d)) != NULL) if(strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) rien = 0;
    closedir(d);
    return rien;
}
static int menage(const char *racine, int quoi, Tour *t) {
    static const char *const journaux[] = { "journal.1.txt", "journal.2.txt", "shaders_refuses.txt" };      /* journal.txt est ouvert */
    char p[600], f[900];
    struct dirent *e;
    struct stat s;
    DIR *d;
    int i;
    if(!chemin(racine, "", p, sizeof(p))) return -1;
    if(quoi == MENAGE_JOURNAUX) {
        for(i = 0; i < 3; i++) { snprintf(f, sizeof(f), "%s/%s", racine, journaux[i]); parcourir(t, f, 0, NULL, 0); }
        if(chemin(racine, "rapports", p, sizeof(p))) parcourir(t, p, 0, NULL, 0);
    } else if(quoi == MENAGE_TEMPORAIRES) {
        /* les inachevés partout sauf dans les instances (et le cache d'images, repris en entier ensuite) */
        if((d = opendir(racine)) == NULL) return -1;
        while((e = readdir(d)) != NULL) {
            if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || !strcmp(e->d_name, "launcher")) continue;
            snprintf(f, sizeof(f), "%s/%s", racine, e->d_name); parcourir(t, f, 1, NULL, 1);
        }
        closedir(d);
        if(chemin(racine, "launcher", p, sizeof(p)) && (d = opendir(p)) != NULL) {
            while((e = readdir(d)) != NULL) {
                if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || !strcmp(e->d_name, "instances") || !strcmp(e->d_name, "meta")) continue;
                snprintf(f, sizeof(f), "%s/%s", p, e->d_name); parcourir(t, f, 1, NULL, 2);
            }
            closedir(d);
        }
        if(chemin(racine, "launcher/meta", p, sizeof(p))) {
            parcourir(t, p, 1, "images", 0);
            snprintf(f, sizeof(f), "%s/modpack.mrpack", p);
            if(lstat(f, &s) == 0 && S_ISREG(s.st_mode)) fichier(t, f, &s);
        }
        if(chemin(racine, "launcher/meta/images", p, sizeof(p))) parcourir(t, p, 0, NULL, 0);
    } else if(quoi == MENAGE_JEU && sansInstance(racine)) {
        if(chemin(racine, "launcher/libraries", p, sizeof(p))) parcourir(t, p, 0, NULL, 0);
        if(chemin(racine, "launcher/assets", p, sizeof(p))) parcourir(t, p, 0, NULL, 0);
    } else return -1;
    return 0;
}
static long long tour(const char *racine, int quoi, int *fichiers, int effacer, volatile int *arret) {
    Tour t = { 0, 0, effacer, arret };
    int rc = menage(racine, quoi, &t);
    if(fichiers != NULL) *fichiers = t.fichiers;
    return rc < 0 ? -1 : t.octets;
}
long long stockagePrevoir(const char *racine, int quoi, int *fichiers, volatile int *arret) { return tour(racine, quoi, fichiers, 0, arret); }
long long stockageVider(const char *racine, int quoi, int *fichiers, volatile int *arret) { return tour(racine, quoi, fichiers, 1, arret); }

static int plusGrosse(const void *a, const void *b) {
    long long x = ((const StockageInstance *)a)->total, y = ((const StockageInstance *)b)->total;
    return x < y ? 1 : x > y ? -1 : 0;
}
int stockageMesurer(const char *racine, StockageVue *v, volatile int *arret) {
    char p[600], f[900];
    struct statvfs d;
    struct dirent *e;
    struct stat s;
    long long tout, t;
    DIR *o;
    memset(v, 0, sizeof(*v));
    v->libre = v->total = -1;
    if(!chemin(racine, "", p, sizeof(p))) return -1;
    /* quand le système refuse de répondre, os_ps4.c annonce exactement 8 Go, tous libres : ce n'est pas une mesure */
    if(statvfs(racine, &d) == 0 && !(d.f_frsize == 16384 && d.f_blocks == 1 << 19 && d.f_bavail == 1 << 19)) {
        v->libre = (long long)d.f_bavail * d.f_frsize; v->total = (long long)d.f_blocks * d.f_frsize;
    }
    v->jeu = taille(racine, "launcher/libraries", NULL, arret);
    v->assets = taille(racine, "launcher/assets", NULL, arret);
    if(chemin(racine, "launcher/instances", p, sizeof(p)) && (o = opendir(p)) != NULL) {
        while((e = readdir(o)) != NULL) {
            StockageInstance i;
            Tour n = { 0, 0, 0, arret };
            if(!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || strlen(e->d_name) >= sizeof(i.id)) continue;
            snprintf(f, sizeof(f), "%s/%s", p, e->d_name);
            if(lstat(f, &s) != 0 || !S_ISDIR(s.st_mode)) { if(S_ISREG(s.st_mode)) v->instances += s.st_size; continue; }
            memset(&i, 0, sizeof(i)); strcpy(i.id, e->d_name);
            parcourir(&n, f, 0, NULL, 0); i.total = n.octets;
#define PART(champ, sous) do { char q[300]; snprintf(q, sizeof(q), "launcher/instances/%s/.minecraft/" sous, i.id); i.champ = taille(racine, q, NULL, arret); } while(0)
            PART(mondes, "saves"); PART(mods, "mods"); PART(shaders, "shaderpacks"); PART(packs, "resourcepacks");
#undef PART
            v->instances += i.total;
            if(v->ninstances < STOCKAGE_INSTANCES) v->inst[v->ninstances++] = i;
        }
        closedir(o);
    }
    qsort(v->inst, v->ninstances, sizeof(*v->inst), plusGrosse);
    tout = taille(racine, "", NULL, arret);
    t = stockagePrevoir(racine, MENAGE_TEMPORAIRES, NULL, arret); v->temporaires = t > 0 ? t : 0;
    t = stockagePrevoir(racine, MENAGE_JOURNAUX, NULL, arret);
    snprintf(f, sizeof(f), "%s/journal.txt", racine);
    v->journaux = (t > 0 ? t : 0) + (lstat(f, &s) == 0 && S_ISREG(s.st_mode) ? s.st_size : 0);
    v->autres = tout - v->jeu - v->assets - v->instances - v->temporaires - v->journaux;
    if(v->autres < 0) v->autres = 0;
    return arret != NULL && *arret ? -1 : 0;
}
