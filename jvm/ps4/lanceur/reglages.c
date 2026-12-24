/* Voir reglages.h. Le choix propre des plugins est la ligne « actifs=a.prx/b.prx/ » (« / » ne peut pas être dans un nom) ;
 * sans elle, l'instance suit les réglages généraux. Les clés que nous ne connaissons pas sont gardées. */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "greffon.h"
#include "langues.h"
#include "reglages.h"

#define PRX_MAX 64
static const char *const MOTEURS[MOTEUR_NB] = { "auto", "atelier", "mesa" };
static const int MEMOIRES[] = { 0, 768, 1024, 1536, 2048 };
#define NMEM ((int)(sizeof(MEMOIRES) / sizeof(*MEMOIRES)))

/* ---- atelier.cfg ---- */
static char *lireCfg(const char *racine, const char *instance) {
    char f[700];
    int present;
    snprintf(f, sizeof(f), "%s/instances/%s/atelier.cfg", racine, instance);
    return greffonFichierLire(f, &present);
}
/* La ligne en p est-elle celle de cette clé ? Renvoie le début de la valeur. */
static const char *apresCle(const char *p, const char *cle) {
    size_t n = strlen(cle);
    return strncmp(p, cle, n) == 0 && p[n] == '=' ? p + n + 1 : NULL;
}
/* La valeur à libérer, la dernière si la clé est répétée ; NULL si absente. */
static char *valeur(const char *t, const char *cle) {
    const char *p = t, *f, *v, *bon = NULL;
    size_t n = 0;
    for(; p != NULL && *p; p = f ? f + 1 : NULL) {
        f = strchr(p, '\n');
        if((v = apresCle(p, cle)) != NULL) { bon = v; n = strcspn(v, "\r\n"); }
    }
    return bon ? strndup(bon, n) : NULL;
}
/* Récrit le fichier : chaque clé donnée prend sa valeur (NULL : ôtée), les autres lignes restent. */
static int ecrireCfg(const char *racine, const char *instance, const char *const *cles, const char *const *valeurs, int nc) {
    char f[700], *t = lireCfg(racine, instance), *o, *w;
    const char *p, *fin;
    size_t taille;
    int i, rc;
    taille = (t ? strlen(t) : 0) + 2;
    for(i = 0; i < nc; i++) taille += strlen(cles[i]) + (valeurs[i] ? strlen(valeurs[i]) : 0) + 2;
    if((o = malloc(taille)) == NULL) { free(t); return -1; }
    w = o;
    for(p = t; p != NULL && *p; p = fin) {      /* un fichier abîmé (t NULL) est refait à neuf */
        fin = strchr(p, '\n'); fin = fin ? fin + 1 : p + strlen(p);
        for(i = 0; i < nc && !apresCle(p, cles[i]); i++) ;
        if(i < nc) continue;
        memcpy(w, p, fin - p); w += fin - p;
        if(w[-1] != '\n') *w++ = '\n';
    }
    for(i = 0; i < nc; i++) if(valeurs[i]) w += sprintf(w, "%s=%s\n", cles[i], valeurs[i]);
    *w = 0;
    snprintf(f, sizeof(f), "%s/instances/%s/atelier.cfg", racine, instance);
    rc = greffonFichierEcrire(f, o);
    free(o); free(t);
    return rc;
}
static int memoirePermise(long m) {
    int i;
    for(i = 0; i < NMEM; i++) if(MEMOIRES[i] == m) return 1;
    return 0;
}
void reglagesLire(const char *racine, const char *instance, Reglages *r) {
    char *t = lireCfg(racine, instance), *v;
    int i;
    memset(r, 0, sizeof(*r));
    if(t == NULL) return;
    if((v = valeur(t, "moteur")) != NULL) for(i = 0; i < MOTEUR_NB; i++) if(strcmp(v, MOTEURS[i]) == 0) r->moteur = i;
    free(v);
    if((v = valeur(t, "memoire")) != NULL && memoirePermise(atol(v))) r->memoire = atoi(v);
    free(v);
    if((v = valeur(t, "plugins")) != NULL) r->plugins = strcmp(v, "1") == 0;
    free(v); free(t);
}
int reglagesEcrire(const char *racine, const char *instance, const Reglages *r) {
    static const char *const cles[] = { "moteur", "memoire", "plugins", "actifs" };
    const char *v[4];
    char m[16];
    snprintf(m, sizeof(m), "%d", memoirePermise(r->memoire) ? r->memoire : 0);
    v[0] = MOTEURS[r->moteur >= 0 && r->moteur < MOTEUR_NB ? r->moteur : MOTEUR_AUTO];
    v[1] = m;
    v[2] = r->plugins ? "1" : "0";
    v[3] = NULL;            /* retour aux réglages généraux : l'ancien choix est oublié ; sinon sa ligne reste */
    return ecrireCfg(racine, instance, cles, v, r->plugins ? 3 : 4);
}

/* ---- moteur et mémoire ---- */
static int depuis(const char *mc, int a, int b, int c) {
    int x = 0, y = 0, z = 0;
    if(sscanf(mc, "%d.%d.%d", &x, &y, &z) < 2) return 0;
    return x != a ? x > a : y != b ? y > b : z >= c;
}
int reglagesMoteurPermis(const char *mc, int moteur) {
    if(moteur == MOTEUR_MESA) return depuis(mc, 1, 17, 0);     /* Mesa n'est construit que pour Java 17 et plus */
    return moteur == MOTEUR_AUTO || moteur == MOTEUR_ATELIER;
}
int reglagesMemoire(int actuelle, int sens) {
    int i;
    if(sens > 0) { for(i = 0; i < NMEM; i++) if(MEMOIRES[i] > actuelle) return MEMOIRES[i]; return MEMOIRES[NMEM - 1]; }
    if(sens < 0) { for(i = NMEM - 1; i >= 0; i--) if(MEMOIRES[i] < actuelle) return MEMOIRES[i]; return 0; }
    return memoirePermise(actuelle) ? actuelle : 0;
}
int reglagesLignes(const char *racine, const char *instance, const char *mc, int memoireAuto, char *o, size_t max) {
    Reglages r;
    const char *l = "";
    reglagesLire(racine, instance, &r);
    if(!reglagesMoteurPermis(mc, r.moteur)) r.moteur = MOTEUR_AUTO;
    /* depuis 1.21.2 la lumière est dessinée hors écran, ce que notre OpenGL ne fait pas encore : Mesa d'office */
    if(r.moteur == MOTEUR_MESA || (r.moteur == MOTEUR_AUTO && depuis(mc, 1, 21, 2))) l = "-Dps4.gl=mesa\n";
    else if(r.moteur == MOTEUR_ATELIER && depuis(mc, 1, 17, 0)) l = "-Dps4.gl=atelier\n";   /* avant, il n'y a que lui */
    if(max) snprintf(o, max, "%s", l);
    return r.memoire ? r.memoire : memoireAuto;
}

/* ---- plugins ---- */
typedef struct { char fichier[128]; } Prx;
static int parNom(const void *a, const void *b) { return strcasecmp(((const Prx *)a)->fichier, ((const Prx *)b)->fichier); }
static int lister(const char *data, Prx *p) {
    char d[600];
    DIR *r;
    struct dirent *e;
    int n = 0;
    snprintf(d, sizeof(d), "%s" GREFFON_DOSSIER, data);
    if((r = opendir(d)) == NULL) return 0;
    while(n < PRX_MAX && (e = readdir(r)) != NULL) {
        size_t l = strlen(e->d_name);
        if(e->d_name[0] == '.' || l < 5 || l >= sizeof(p->fichier) || strcasecmp(e->d_name + l - 4, ".prx") != 0 || strpbrk(e->d_name, "\r\n")) continue;
        memcpy(p[n++].fichier, e->d_name, l + 1);
    }
    closedir(r);
    qsort(p, n, sizeof(*p), parNom);
    return n;
}
/* Ce nom est-il dans la liste « a.prx/b.prx/ » ? */
static int dansListe(const char *liste, const char *fichier) {
    size_t n = strlen(fichier);
    const char *p, *f;
    for(p = liste; (f = strchr(p, '/')) != NULL; p = f + 1) if((size_t)(f - p) == n && memcmp(p, fichier, n) == 0) return 1;
    return 0;
}
/* Le choix propre de l'instance, à libérer ; NULL : elle suit les réglages généraux. */
static char *choixPropre(const char *racine, const char *instance) {
    char *t = lireCfg(racine, instance), *v, *liste = NULL;
    if(t != NULL && (v = valeur(t, "plugins")) != NULL) {
        if(strcmp(v, "1") == 0) liste = valeur(t, "actifs");
        free(v);
    }
    free(t);
    return liste;
}
/* Actif avec les réglages généraux (hors [default]) : la base s'il y en a une, sinon notre section. */
static int general(const char *ini, const char *base, const char *fichier) {
    int nous, partout;
    if(base != NULL) return greffonBaseContient(base, fichier);
    greffonChercher(ini, fichier, &nous, &partout);
    return nous;
}
int reglagesPlugins(const char *racine, const char *data, const char *instance, Plugin *p, int max) {
    Prx prx[PRX_MAX];
    int n = lister(data, prx), i, present, nous;
    char *ini, *base, *liste;
    if((ini = greffonIniLire(data, &present)) == NULL) return -1;
    base = greffonBaseLire(data, NULL);
    liste = choixPropre(racine, instance);
    if(n > max) n = max;
    for(i = 0; i < n; i++) {
        size_t l = strlen(prx[i].fichier) - 4;
        memset(&p[i], 0, sizeof(p[i]));
        memcpy(p[i].fichier, prx[i].fichier, sizeof(p[i].fichier));
        if(l >= sizeof(p[i].nom)) l = sizeof(p[i].nom) - 1;
        memcpy(p[i].nom, prx[i].fichier, l);
        greffonChercher(ini, prx[i].fichier, &nous, &p[i].partout);
        p[i].actif = p[i].partout || (liste ? dansListe(liste, prx[i].fichier) : general(ini, base, prx[i].fichier));
    }
    free(ini); free(base); free(liste);
    return n;
}
int reglagesPluginBasculer(const char *racine, const char *data, const char *instance, const char *fichier, char *erreur, int max) {
    static const char *const cles[] = { "plugins", "actifs" };
    Prx prx[PRX_MAX];
    const char *v[2];
    int n = lister(data, prx), i, k, present, nous, partout, rc = -1;
    char *ini, *base, *liste, *neuf = NULL, *w;
    for(k = 0; k < n && strcmp(prx[k].fichier, fichier) != 0; k++) ;
    if(k == n) { snprintf(erreur, max, "%s", _T("Ce plugin n'est pas installé.")); return -1; }
    if((ini = greffonIniLire(data, &present)) == NULL) { snprintf(erreur, max, "%s", _T("plugins.ini est illisible ou inattendu : il n'a pas été touché.")); return -1; }
    base = greffonBaseLire(data, NULL);
    liste = choixPropre(racine, instance);
    greffonChercher(ini, fichier, &nous, &partout);
    if(partout) snprintf(erreur, max, "%s", _T("Ce plugin est dans [default] : toutes les applications le chargent, le launcher n'y touche pas."));
    else if((neuf = malloc(PRX_MAX * sizeof(prx->fichier) + 1)) == NULL) snprintf(erreur, max, "%s", _T("Plus de mémoire."));
    else {      /* premier choix propre : on part de l'état général */
        for(w = neuf, *w = 0, i = 0; i < n; i++) {
            int a = liste ? dansListe(liste, prx[i].fichier) : general(ini, base, prx[i].fichier);
            if(i == k) a = !a;
            if(a) w += sprintf(w, "%s/", prx[i].fichier);
        }
        v[0] = "1"; v[1] = neuf;
        if((rc = ecrireCfg(racine, instance, cles, v, 2)) != 0) snprintf(erreur, max, "%s", _T("Impossible d'enregistrer les réglages de cette instance."));
    }
    free(ini); free(base); free(liste); free(neuf);
    return rc;
}
int reglagesPluginsAppliquer(const char *racine, const char *data, const char *instance, char *erreur, int max) {
    Prx prx[PRX_MAX];
    char *gen[PRX_MAX], *ini, *neuf, *base, *liste;
    int n, i, ng = 0, present, abimee, nous, partout, rc = -1;
    liste = choixPropre(racine, instance);
    base = greffonBaseLire(data, &abimee);
    if(abimee) {      /* on ne sait plus quel était l'état général : ne rien changer, le dire une fois */
        greffonBaseOter(data, 1);
        snprintf(erreur, max, "%s", _T("L'état général des plugins était abîmé : vérifiez vos plugins, puis relancez."));
        free(liste);
        return -1;
    }
    if(liste == NULL && base == NULL) return 0;      /* aucune instance n'a rien changé */
    if((ini = greffonIniLire(data, &present)) == NULL) {
        snprintf(erreur, max, "%s", _T("plugins.ini est illisible ou inattendu : il n'a pas été touché."));
        free(liste); free(base);
        return -1;
    }
    n = lister(data, prx);
    neuf = strdup(ini);
    for(i = 0; neuf != NULL && i < n; i++) {
        char *suite;
        int voulu;
        greffonChercher(neuf, prx[i].fichier, &nous, &partout);
        if(partout) continue;
        voulu = liste ? dansListe(liste, prx[i].fichier) : greffonBaseContient(base, prx[i].fichier);
        if(voulu == nous) continue;
        suite = greffonRefaire(neuf, prx[i].fichier, voulu);
        free(neuf); neuf = suite;
    }
    if(neuf == NULL) snprintf(erreur, max, "%s", _T("Plus de mémoire."));
    else if(strcmp(neuf, ini) == 0) rc = 0;
    else {
        if(liste != NULL && base == NULL) {     /* notre section est encore l'état général : le garder avant d'y toucher */
            for(i = 0; i < n; i++) { greffonChercher(ini, prx[i].fichier, &nous, &partout); if(nous) gen[ng++] = prx[i].fichier; }
            if(greffonBaseEcrire(data, gen, ng) != 0) {
                snprintf(erreur, max, "%s", _T("Impossible de garder l'état général des plugins : plugins.ini n'a pas été touché."));
                goto fin;
            }
        }
        if(greffonIniEcrire(data, ini, neuf, present, erreur, max) == 0) rc = 1;
        else if(liste != NULL && base == NULL) greffonBaseOter(data, 0);
    }
    if(rc >= 0 && liste == NULL) greffonBaseOter(data, 0);      /* revenu à l'état général */
fin:
    free(neuf); free(ini); free(base); free(liste);
    return rc;
}
