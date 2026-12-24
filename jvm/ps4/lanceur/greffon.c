/* Voir greffon.h. Format de plugins.ini : des sections « [default] » ou « [TITLE_ID] », une ligne par .prx, commentaires « ; » ou « # »
 * (vu dans le launcher de VCFG, licence MIT). On ne touche qu'à notre ligne : tous les autres octets sont gardés. */
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "greffon.h"
#include "langues.h"

#define INI_MAX (256 * 1024)

/* Le nom du premier fichier du dossier qui contient « motif » (sans casse) et finit par « fin ». */
static int trouver(const char *dossier, const char *motif, const char *fin, char *nom, int max) {
    DIR *d = opendir(dossier);
    struct dirent *e;
    size_t m = strlen(motif), f = strlen(fin);
    int r = 0;
    if(d == NULL) return 0;
    while(!r && (e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name), i;
        if(n < f || (int)n >= max || strcasecmp(e->d_name + n - f, fin) != 0) continue;
        if(strpbrk(e->d_name, "\r\n")) continue;
        for(i = 0; i + m <= n && !r; i++) if(strncasecmp(e->d_name + i, motif, m) == 0) r = 1;
        if(r && nom) snprintf(nom, max, "%s", e->d_name);
    }
    closedir(d);
    return r;
}
/* Le contenu à libérer ; « » si le fichier n'existe pas. NULL : illisible, trop gros ou pas du texte. */
static char *lireIni(const char *f, int *present) {
    FILE *d = fopen(f, "rb");
    char *t;
    size_t n;
    *present = d != NULL;
    if(d == NULL) return errno == ENOENT ? calloc(1, 1) : NULL;
    if((t = malloc(INI_MAX + 2)) != NULL) {
        n = fread(t, 1, INI_MAX + 1, d);
        if(ferror(d) || n > INI_MAX || memchr(t, 0, n) != NULL) { free(t); t = NULL; }
        else t[n] = 0;
    }
    fclose(d);
    return t;
}
/* Une ligne : [debut, debut + n[ avec sa fin de ligne ; texte sans les blancs autour. */
typedef struct { const char *debut, *texte; size_t n, long_texte; } Ligne1;
static int ligneSuivante(const char **p, Ligne1 *l) {
    const char *s = *p, *f, *e;
    if(!*s) return 0;
    f = strchr(s, '\n'); f = f ? f + 1 : s + strlen(s);
    l->debut = s; l->n = f - s;
    if((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) s += 3;
    while(*s == ' ' || *s == '\t') s++;
    for(e = f; e > s && strchr(" \t\r\n", e[-1]); e--) ;
    l->texte = s; l->long_texte = e > s ? e - s : 0;
    *p = f;
    return 1;
}
static int enTete(const Ligne1 *l) { return l->long_texte >= 3 && l->texte[0] == '[' && memchr(l->texte, ']', l->long_texte) != NULL; }
static int section(const Ligne1 *l, const char *nom) {
    size_t n = strlen(nom);
    return l->long_texte >= n + 2 && l->texte[0] == '[' && strncasecmp(l->texte + 1, nom, n) == 0 && l->texte[n + 1] == ']';
}
/* Une ligne active (pas un commentaire) qui charge un .prx de GnmScale. */
static int laNotre(const Ligne1 *l) {
    size_t i;
    int prx = 0, nom = 0;
    if(!l->long_texte || l->texte[0] == ';' || l->texte[0] == '#' || l->texte[0] == '[') return 0;
    for(i = 0; i < l->long_texte; i++) {
        if(i + 4 <= l->long_texte && strncasecmp(l->texte + i, ".prx", 4) == 0) prx = 1;
        if(i + 8 <= l->long_texte && strncasecmp(l->texte + i, "gnmscale", 8) == 0) nom = 1;
    }
    return prx && nom;
}
static void chercher(const char *t, int *chezNous, int *partout) {
    Ligne1 l;
    int nous = 0, defaut = 0;
    *chezNous = *partout = 0;
    while(ligneSuivante(&t, &l)) {
        if(enTete(&l)) { nous = section(&l, GREFFON_APPLI); defaut = section(&l, "default"); }
        else if(laNotre(&l)) { if(nous) *chezNous = 1; if(defaut) *partout = 1; }
    }
}
void greffonLire(const char *racine, Greffon *g) {
    char p[600], *t;
    struct stat s;
    int present, nous = 0;
    memset(g, 0, sizeof(*g));
    snprintf(p, sizeof(p), "%s/data/pkg", racine);
    g->pkg = trouver(p, "GNMSCALE", ".pkg", NULL, 256);
    snprintf(p, sizeof(p), "%s/data/GnmScale", racine);
    if(stat(p, &s) != 0 || !S_ISDIR(s.st_mode)) return;
    snprintf(p, sizeof(p), "%s/data/GoldHEN/plugins", racine);
    if(!trouver(p, "gnmscale", ".prx", g->fichier, sizeof(g->fichier))) return;
    g->etat = GREFFON_COUPE;
    snprintf(p, sizeof(p), "%s/data/GoldHEN/plugins.ini", racine);
    if((t = lireIni(p, &present)) == NULL) { g->illisible = 1; return; }
    chercher(t, &nous, &g->partout);
    if(nous || g->partout) g->etat = GREFFON_ACTIF;
    free(t);
}
/* Le nouveau contenu : activer ajoute notre ligne, couper l'ôte. NULL : plus de mémoire. */
static char *refaire(const char *t, const char *chemin, int actif) {
    const char *fin = strstr(t, "\r\n") ? "\r\n" : "\n", *p = t, *q;
    char *o = malloc(strlen(t) + strlen(chemin) + 64), *w = o;
    Ligne1 l, m;
    int chezNous = 0, partout = 0;
    if(o == NULL) return NULL;
    chercher(t, &chezNous, &partout);
    if(actif) {
        const char *ou = NULL;              /* après la dernière ligne non vide de la première section à notre nom */
        int dedans = 0;
        while(!chezNous && ligneSuivante(&p, &l)) {
            if(enTete(&l)) { if(dedans) break; dedans = section(&l, GREFFON_APPLI); if(dedans) ou = l.debut + l.n; }
            else if(dedans && l.long_texte) ou = l.debut + l.n;
        }
        if(chezNous) strcpy(o, t);
        else if(ou != NULL) sprintf(o, "%.*s%s%s%s%s", (int)(ou - t), t, ou[-1] == '\n' ? "" : fin, chemin, fin, ou);
        else {
            size_t n = strlen(t);
            const char *vide = "";          /* une ligne vide avant la section ajoutée, s'il n'y en a pas */
            if(n && t[n - 1] != '\n') w += sprintf(w, "%s%s%s", t, fin, fin);
            else { if(n && !(n >= 2 && t[n - 2] == '\n') && !(n >= 3 && t[n - 2] == '\r' && t[n - 3] == '\n')) vide = fin; w += sprintf(w, "%s%s", t, vide); }
            sprintf(w, "[%s]%s%s%s", GREFFON_APPLI, fin, chemin, fin);
        }
        return o;
    }
    while(ligneSuivante(&p, &l)) {
        if(enTete(&l) && section(&l, GREFFON_APPLI)) {
            int autres = 0, notres = 0;
            for(q = p; ligneSuivante(&q, &m) && !enTete(&m); ) if(laNotre(&m)) notres++; else if(m.long_texte) autres++;
            if(notres && !autres) {         /* une section qui ne servait qu'à nous : ôtée avec la ligne vide qui la précédait */
                int suite = 0;
                for(q = p; ligneSuivante(&q, &m); ) { if(enTete(&m)) { suite = 1; break; } p = q; }
                if(!suite && w - o >= 2 && w[-1] == '\n' && (w[-2] == '\n' || (w - o >= 3 && w[-2] == '\r' && w[-3] == '\n'))) w -= w[-2] == '\r' ? 2 : 1;
                chezNous = 0;
                continue;
            }
            chezNous = 1;
        } else if(enTete(&l)) chezNous = 0;
        else if(chezNous && laNotre(&l)) continue;
        memcpy(w, l.debut, l.n); w += l.n;
    }
    *w = 0;
    return o;
}
static int ecrire(const char *f, const char *t) {
    char p[640];
    FILE *d;
    size_t n = strlen(t);
    int ok;
    snprintf(p, sizeof(p), "%s.atelier.tmp", f);
    if((d = fopen(p, "wb")) == NULL) return -1;
    ok = fwrite(t, 1, n, d) == n;
    ok &= fflush(d) == 0;
    ok &= fsync(fileno(d)) == 0;
    ok &= fclose(d) == 0;
    if(!ok || rename(p, f) != 0) { unlink(p); return -1; }
    return 0;
}
int greffonActiver(const char *racine, int actif, char *erreur, int max) {
    char f[600], sauve[640], chemin[200], *t, *neuf = NULL;
    Greffon g;
    struct stat s;
    int present, rc = -1;
    greffonLire(racine, &g);
    if(g.etat == GREFFON_ABSENT) { snprintf(erreur, max, "%s", _T("GnmScale n'est pas installé.")); return -1; }
    snprintf(f, sizeof(f), "%s/data/GoldHEN/plugins.ini", racine);
    snprintf(chemin, sizeof(chemin), "/data/GoldHEN/plugins/%s", g.fichier);
    if((t = lireIni(f, &present)) == NULL) { snprintf(erreur, max, "%s", _T("plugins.ini est illisible ou inattendu : il n'a pas été touché.")); return -1; }
    if((neuf = refaire(t, chemin, actif)) == NULL) snprintf(erreur, max, "%s", _T("Plus de mémoire."));
    else if(strcmp(neuf, t) == 0) rc = 0;                       /* déjà ainsi : rien à écrire */
    else {
        snprintf(sauve, sizeof(sauve), "%s.atelier.bak", f);    /* l'original, avant notre première écriture */
        if(present && stat(sauve, &s) != 0 && ecrire(sauve, t) != 0) snprintf(erreur, max, "%s", _T("Copie de secours impossible : plugins.ini n'a pas été touché."));
        else if(ecrire(f, neuf) != 0) snprintf(erreur, max, "%s", _T("Écriture impossible (disque plein ?) : plugins.ini n'a pas été touché."));
        else rc = 0;
    }
    free(neuf); free(t);
    return rc;
}
