#include <math.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "empreinte.h"
#include <zlib.h>
#include "coeur.h"
#include "compte.h"
#include "https.h"
#include "langues.h"
#include "reglages.h"
#include "partage.h"
#include "texte.h"

#define FILS 6
Avance avance;
static char racine[256];
static Connexion *web;                  /* pour les petites demandes, sous verrou */
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

static int erreur(const char *f, ...) {
    va_list a;
    va_start(a, f); vsnprintf(avance.erreur, sizeof(avance.erreur), _T(f), a); va_end(a);
    printf("launcher: %s\n", avance.erreur);
    return -1;
}
static void etape(const char *t) { snprintf(avance.etape, sizeof(avance.etape), "%s", _T(t)); }

/* ---- fichiers ---- */
static void dossiers(const char *f) {           /* tous les dossiers au-dessus de f */
    char p[768], *s;
    snprintf(p, sizeof(p), "%s", f);
    for(s = p + 1; (s = strchr(s, '/')) != NULL; *s++ = '/') { *s = 0; mkdir(p, 0777); }
}
static long tailleDe(const char *f) { struct stat s; return stat(f, &s) == 0 ? (long)s.st_size : -1; }
static char *lire(const char *f) {
    FILE *d = fopen(f, "rb");
    long n = tailleDe(f);
    char *t = d != NULL && n >= 0 ? malloc(n + 1) : NULL;
    if(t != NULL) t[fread(t, 1, n, d)] = 0;
    if(d != NULL) fclose(d);
    return t;
}
static int ecrireFichier(const char *f, const char *t) {
    char p[800];
    FILE *d;
    int n = strlen(t), ok;
    dossiers(f); snprintf(p, sizeof(p), "%s.tmp", f);
    if((d = fopen(p, "wb")) == NULL) return erreur("ecriture impossible : %s", f);
    ok = (int)fwrite(t, 1, n, d) == n; ok &= fclose(d) == 0;
    if(!ok || rename(p, f) != 0) { unlink(p); return erreur("ecriture impossible : %s", f); }
    return 0;
}
static int copier(const char *de, const char *vers) {
    char b[16384], p[800];
    FILE *a = fopen(de, "rb"), *d;
    int n, ok = 1;
    if(a == NULL) return erreur("%s absent", de);
    dossiers(vers); snprintf(p, sizeof(p), "%s.tmp", vers);
    if((d = fopen(p, "wb")) == NULL) { fclose(a); return erreur("ecriture impossible : %s", vers); }
    while((n = fread(b, 1, sizeof(b), a)) > 0) ok &= (int)fwrite(b, 1, n, d) == n;
    fclose(a); ok &= fclose(d) == 0;
    return ok && rename(p, vers) == 0 ? 0 : erreur("ecriture impossible : %s", vers);
}
/* Un nom venu du réseau ne doit pas sortir de son dossier. Un « .. » n'est refusé que s'il remonte d'un dossier : « AllMobHeads_V10.19hf..zip » est un nom normal. */
static int nomSur(const char *n) {
    const char *p;
    if(!*n || *n == '/' || *n == '.' || strpbrk(n, "\\\r\n") != NULL) return 0;
    for(p = n; (p = strstr(p, "/..")) != NULL; p += 3) if(p[3] == 0 || p[3] == '/') return 0;
    return 1;
}

/* ---- téléchargements en parallèle ---- */
typedef struct { char *url, *vers; char sha1[41]; long taille; } Tache;
static Tache *taches; static int ntaches, captaches, suivante;

static int tache(const char *url, const char *vers, const char *sha1, long taille) {
    int i;
    for(i = 0; i < ntaches; i++) if(strcmp(taches[i].vers, vers) == 0) return 0;
    if(ntaches == captaches) {
        Tache *t = realloc(taches, sizeof(Tache) * (captaches = captaches * 2 + 256));
        if(t == NULL) return -1;
        taches = t;
    }
    taches[ntaches].url = strdup(url); taches[ntaches].vers = strdup(vers); taches[ntaches].taille = taille;
    snprintf(taches[ntaches].sha1, 41, "%s", sha1);
    ntaches++;
    return 0;
}
/* deja : octets d'un essai précédent, dont on demande la suite ; f n'est ouvert qu'à la première réponse utile. */
typedef struct { const char *nom; Connexion *c; FILE *f; Sha1 sha; long n, deja; int disque; } Ecoute;
static int preparerFichier(Ecoute *e) {
    if(httpsCode(e->c) == 206 && e->deja > 0) { e->f = fopen(e->nom, "ab"); __sync_fetch_and_add(&avance.octets, e->deja); e->n = e->deja; }
    else { e->f = fopen(e->nom, "wb"); sha1Debut(&e->sha); e->deja = 0; }       /* le serveur renvoie tout */
    return e->disque = e->f == NULL;
}
static int recevoirFichier(void *q, const void *d, int n) {
    Ecoute *e = q;
    if(avance.arret) return 1;
    if(httpsCode(e->c) != 200 && httpsCode(e->c) != 206) return 0;      /* page d'erreur : pas dans le fichier */
    if(e->f == NULL && preparerFichier(e) != 0) return 1;
    sha1Ajouter(&e->sha, d, n); e->n += n;
    __sync_fetch_and_add(&avance.octets, n);
    return e->disque = (int)fwrite(d, 1, n, e->f) != n;
}
static void enHexa(const unsigned char *h, char *out) { int i; for(i = 0; i < 20; i++) sprintf(out + 2 * i, "%02x", h[i]); }
static int telecharger(Connexion *c, const Tache *t) {
    char p[800], hex[41], attendu[41], u[1100];
    unsigned char h[20];
    int essai, code = 0, sur;
    long avant = 0;
    snprintf(attendu, sizeof(attendu), "%s", t->sha1);
    if(attendu[0] == 0) {                       /* dépôts Maven : la somme est à côté du fichier */
        char *s;
        snprintf(u, sizeof(u), "%s.sha1", t->url);
        if((s = httpsTexte(c, u, NULL)) != NULL && strspn(s, "0123456789abcdef") >= 40) snprintf(attendu, sizeof(attendu), "%.40s", s);
        free(s);
    }
    dossiers(t->vers); snprintf(p, sizeof(p), "%s.tmp", t->vers);
    /* la somme de contrôle prouve que les morceaux vont ensemble : sans elle, on repart toujours de zéro */
    sur = attendu[0] != 0;
    for(essai = 0; essai < 3 && !avance.arret; essai++) {
        Ecoute e = { p, c };
        char b[16384];
        long n = sur ? tailleDe(p) : 0;
        int ok;
        sha1Debut(&e.sha);
        if(n > 0 && t->taille > 0 && n > t->taille) n = 0;
        if(n > 0) {
            FILE *f = fopen(p, "rb");
            int k;
            while(f != NULL && (k = fread(b, 1, sizeof(b), f)) > 0) { sha1Ajouter(&e.sha, b, k); e.deja += k; }
            if(f != NULL) fclose(f);
        }
        if(e.deja > 0 && e.deja == t->taille) { code = 200; e.n = e.deja; __sync_fetch_and_add(&avance.octets, e.n); }       /* coupé juste avant la fin */
        else { httpsDepuis(c, e.deja); code = httpsDemander(c, t->url, NULL, NULL, recevoirFichier, &e); }
        if(code == 200 && e.f == NULL && e.n == 0) preparerFichier(&e);         /* fichier vide */
        sha1Fin(&e.sha, h); enHexa(h, hex);
        if(e.f != NULL && fclose(e.f) != 0) e.disque = 1;
        if(e.disque) { __sync_fetch_and_sub(&avance.octets, e.n); return erreur("ecriture impossible : %s", t->vers); }       /* le morceau reste */
        ok = !e.disque && (code == 200 || code == 206) && tailleDe(p) == e.n;
        if(ok && attendu[0] && strcmp(attendu, hex) != 0) { ok = 0; code = -10; }
        if(ok && rename(p, t->vers) == 0) return 0;
        __sync_fetch_and_sub(&avance.octets, e.n);
        if(!sur || code == -10 || code == 416) unlink(p);
        if(code == 404) break;
        if(e.n > avant + 65536) essai = -1;         /* la connexion coupe mais avance : on insiste */
        avant = e.n;
        usleep(300000 << (essai < 0 ? 0 : essai));
    }
    if(!sur || code == 404) unlink(p);              /* sinon le morceau attend la prochaine fois */
    if(code == -10) return erreur("fichier abime : %.140s", t->url);
    if(code > 0) return erreur("refuse (%d) : %.140s", code, t->url);
    return erreur("echec : %.80s : %.80s", t->url, https_erreur);
}
static void *ouvrier(void *a) {
    Connexion *c = httpsOuvrir();
    int i;
    while(!avance.arret && (i = __sync_fetch_and_add(&suivante, 1)) < ntaches) {
        if(telecharger(c, &taches[i]) != 0) __sync_fetch_and_add(&avance.echecs, 1);
        __sync_fetch_and_add(&avance.faits, 1);
    }
    httpsFermer(c);
    return NULL;
}
static int present(const Tache *t) {
    long n = tailleDe(t->vers);
    return n > 0 && (t->taille <= 0 || n == t->taille);
}
static int lancerTaches(const char *nom) {
    pthread_t f[FILS];
    int i, k;
    for(i = k = 0; i < ntaches; i++) {
        if(present(&taches[i])) { free(taches[i].url); free(taches[i].vers); } else taches[k++] = taches[i];
    }
    ntaches = k; suivante = 0;
    avance.octets = avance.faits = avance.echecs = 0; avance.attendus = 0; avance.total = ntaches;
    for(i = 0; i < ntaches; i++) if(taches[i].taille > 0) avance.attendus += taches[i].taille;
    etape(nom);
    printf("launcher: %s, %d fichiers, %ld Ko\n", nom, ntaches, avance.attendus / 1024);
    for(i = k = 0; i < FILS && i < ntaches; i++) if(pthread_create(&f[k], NULL, ouvrier, NULL) == 0) k++;
    while(k > 0) pthread_join(f[--k], NULL);
    for(i = 0; i < ntaches; i++) { free(taches[i].url); free(taches[i].vers); }
    ntaches = 0;
    return avance.arret ? erreur("annule") : avance.echecs ? -1 : 0;
}

/* ---- catalogue ---- */
static char *texteWeb(const char *url) {
    char *t;
    pthread_mutex_lock(&verrou);
    if(web == NULL) web = httpsOuvrir();
    if((t = httpsTexte(web, url, NULL)) == NULL) erreur("%s", https_erreur);
    pthread_mutex_unlock(&verrou);
    return t;
}
static int ajouterTexte(void *q, const void *d, int n) {
    char **t = q;
    size_t k = *t ? strlen(*t) : 0;
    char *p = k + n < 8 << 20 ? realloc(*t, k + n + 1) : NULL;
    if(p == NULL) return 1;
    memcpy(p + k, d, n); p[k + n] = 0; *t = p;
    return 0;
}
static char *envoyerWeb(const char *url, const char *corps) {
    char *t = NULL;
    pthread_mutex_lock(&verrou);
    if(web == NULL) web = httpsOuvrir();
    if(httpsDemander(web, url, "application/json", corps, ajouterTexte, &t) != 200) { erreur("%s", https_erreur); free(t); t = NULL; }
    pthread_mutex_unlock(&verrou);
    return t;
}
/* frais : à redemander à chaque fois (listes) ; la copie gardée sert si le réseau manque. */
static Json *meta(const char *quoi, int frais) {
    char f[512], u[512], *t = NULL;
    Json *j;
    snprintf(f, sizeof(f), "%s/meta/%s.json", racine, quoi); snprintf(u, sizeof(u), META "/%s.json", quoi);
    if(!frais) t = lire(f);
    if(t == NULL) { if((t = texteWeb(u)) != NULL) ecrireFichier(f, t); else t = lire(f); }
    if(t == NULL) return NULL;              /* la vraie cause est déjà notée */
    if((j = jsonLire(t)) == NULL) { unlink(f); erreur("catalogue illisible : %s", quoi); }
    return j;
}
static const char *exige(const Json *v, const char *uid, const char *quoi) {
    Json *r = jsonCle(v, "requires"), *i;
    for(i = r ? r->fils : NULL; i != NULL; i = i->suiv) if(strcmp(jsonTexte(i, "uid"), uid) == 0) return quoi ? jsonTexte(i, quoi) : "oui";
    return NULL;
}
static int comparer(const char *a, const char *b);
/* Versions jouées sur la console ; proposées en premier. */
static const char *const essayees[] = { "1.8.9", "1.21.11", "1.21.4", "1.21.1", "1.20.1", "1.20.6", "1.20.4", "1.19.4", "1.18.2", "1.17.1", "1.16.5", "1.12.2", "1.7.10", "26.1.2" };
#define NB_ESSAYEES 14
static int essayee(const char *mc) { int i; for(i = 0; i < NB_ESSAYEES; i++) if(strcmp(essayees[i], mc) == 0) return i + 1; return 0; }
int versionsMinecraft(Ligne *l, int max) {
    Json *j = meta("net.minecraft/index", 1), *v = jsonCle(j, "versions");
    int n = 0;
    for(v = v ? v->fils : NULL; v != NULL && n < max; v = v->suiv) {
        if(strcmp(jsonTexte(v, "type"), "release") != 0) continue;
        memset(&l[n], 0, sizeof(*l));
        snprintf(l[n].nom, sizeof(l[n].nom), "%s", jsonTexte(v, "version")); snprintf(l[n].id, sizeof(l[n].id), "%s", l[n].nom);
        l[n].extra = essayee(l[n].nom);
        snprintf(l[n].detail, sizeof(l[n].detail), "%.10s%s", jsonTexte(v, "releaseTime"), l[n].extra ? "" : ", pas encore essayee sur PS4");
        n++;
    }
    jsonLiberer(j);
    {   /* les versions essayées d'abord, dans leur ordre */
        int k, i;
        for(k = 0; k < NB_ESSAYEES; k++) for(i = k; i < n; i++) if(l[i].extra == k + 1) { Ligne t = l[i]; memmove(l + k + 1, l + k, (i - k) * sizeof(t)); l[k] = t; break; }
    }
    return n;
}
static int moderne(const char *mc) { return comparer(mc, "1.14") >= 0; }      /* Fabric d'origine et Quilt, par le catalogue de Prism */
/* Fabric d'origine commence à 1.14 ; Legacy Fabric couvre 1.3 à 1.13.2, avec le même chargeur. */
#define FABRIC "net.fabricmc.fabric-loader"
#define META_FABRIC "https://meta.legacyfabric.net/v2/versions"
static Json *metaFabric(const char *mc, const char *version) {       /* version NULL : liste des chargeurs, si ce Minecraft est pris en charge */
    char f[600], u[400], *t;
    Json *j, *v;
    if(version != NULL) {
        if(!nomSur(version) || strchr(version, '/')) return NULL;
        snprintf(f, sizeof(f), "%s/meta/net.legacyfabric/%s-%s.json", racine, mc, version);
        if((t = lire(f)) == NULL) { snprintf(u, sizeof(u), META_FABRIC "/loader/%s/%s/profile/json", mc, version); if((t = texteWeb(u)) == NULL) return NULL; ecrireFichier(f, t); }
        if((j = jsonLire(t)) == NULL || jsonCle(j, "libraries") == NULL) { jsonLiberer(j); unlink(f); erreur("Fabric %s introuvable pour Minecraft %s", version, mc); return NULL; }
        return j;
    }
    j = jsonLire(texteWeb(META_FABRIC "/game"));
    for(v = j ? j->fils : NULL; v != NULL && strcmp(jsonTexte(v, "version"), mc) != 0; v = v->suiv) ;
    jsonLiberer(j);
    return v != NULL ? jsonLire(texteWeb(META_FABRIC "/loader")) : NULL;
}
int versionsChargeur(const char *uid, const char *mc, Ligne *l, int max) {
    char q[128];
    Json *j, *v;
    int n = 0;
    if(strcmp(uid, "org.quiltmc.quilt-loader") == 0 && !moderne(mc)) return 0;
    if(strcmp(uid, FABRIC) == 0 && !moderne(mc)) {
        j = metaFabric(mc, NULL);
        for(v = j ? j->fils : NULL; v != NULL && n < max; v = v->suiv) {
            const char *x = jsonTexte(v, "version");
            if(strchr(x, '+') || strchr(x, '-')) continue;
            memset(&l[n], 0, sizeof(*l));
            snprintf(l[n].nom, sizeof(l[n].nom), "%s", x); snprintf(l[n].id, sizeof(l[n].id), "%s", x);
            l[n].extra = n == 0; n++;
        }
        jsonLiberer(j);
        return n;
    }
    snprintf(q, sizeof(q), "%s/index", uid);
    j = meta(q, 1); v = jsonCle(j, "versions");
    for(v = v ? v->fils : NULL; v != NULL && n < max; v = v->suiv) {
        const char *e = exige(v, "net.minecraft", "equals");
        if((e != NULL && strcmp(e, mc) != 0) || strstr(jsonTexte(v, "version"), "beta") != NULL) continue;
        memset(&l[n], 0, sizeof(*l));
        snprintf(l[n].nom, sizeof(l[n].nom), "%s", jsonTexte(v, "version")); snprintf(l[n].id, sizeof(l[n].id), "%s", l[n].nom);
        l[n].extra = jsonTexte(v, "recommended")[0] == 't';
        snprintf(l[n].detail, sizeof(l[n].detail), "%.10s%s", jsonTexte(v, "releaseTime"), l[n].extra ? ", recommandee" : "");
        n++;
    }
    jsonLiberer(j);
    return n;
}

/* ---- instances, au format de Prism (instance.cfg et mmc-pack.json) ---- */
static const char *nomCourt(const char *uid) {
    return strcmp(uid, "net.minecraftforge") == 0 ? "Forge" : strcmp(uid, "net.fabricmc.fabric-loader") == 0 ? "Fabric"
         : strcmp(uid, "net.neoforged") == 0 ? "NeoForge" : strcmp(uid, "org.quiltmc.quilt-loader") == 0 ? "Quilt"
         : strcmp(uid, "com.mumfrey.liteloader") == 0 ? "LiteLoader" : NULL;
}
static Json *paquet(const char *id) {
    char f[512];
    snprintf(f, sizeof(f), "%s/instances/%s/mmc-pack.json", racine, id);
    return jsonLire(lire(f));
}
static void decrire(Json *p, char *mc, char *uid, char *version) {
    Json *c = jsonCle(p, "components");
    mc[0] = uid[0] = version[0] = 0;
    for(c = c ? c->fils : NULL; c != NULL; c = c->suiv) {
        const char *u = jsonTexte(c, "uid");
        if(strcmp(u, "net.minecraft") == 0) snprintf(mc, 32, "%s", jsonTexte(c, "version"));
        else if(nomCourt(u)) { snprintf(uid, 64, "%s", u); snprintf(version, 64, "%s", jsonTexte(c, "version")); }
    }
}
/* Écran partagé, 1.8.9 seulement. Le choix est gardé dans l'instance, fichier « deux » (1 ou 0) ; sans choix, celui des
 * paramètres vaut pour toutes (fichier « deux_defaut »), non à l'installation. ch : chargeur, nom ou identifiant, vide sans mods. */
int duoPossible(const char *mc, const char *ch) { return strcmp(mc, "1.8.9") == 0 && (*ch == 0 || strncmp(ch, "Forge", 5) == 0 || strcmp(ch, "net.minecraftforge") == 0); }
int duoDefaut(void) {
    char f[400], v[4] = "";
    FILE *h;
    snprintf(f, sizeof(f), "%s/deux_defaut", racine);
    if((h = fopen(f, "r")) != NULL) { if(fgets(v, sizeof(v), h) == NULL) v[0] = 0; fclose(h); }
    return v[0] == '1';
}
void duoDefautRegler(int actif) {
    char f[400];
    snprintf(f, sizeof(f), "%s/deux_defaut", racine);
    ecrireFichier(f, actif ? "1\n" : "0\n");
}
int duoActif(const char *id, const char *ch) {
    char f[400], v[4] = "";
    FILE *h;
    snprintf(f, sizeof(f), "%s/instances/%s/deux", racine, id);
    if((h = fopen(f, "r")) != NULL) { if(fgets(v, sizeof(v), h) == NULL) v[0] = 0; fclose(h); }
    (void)ch;
    return v[0] ? v[0] == '1' : duoDefaut();
}
void duoRegler(const char *id, int actif) {
    char f[400];
    snprintf(f, sizeof(f), "%s/instances/%s/deux", racine, id);
    ecrireFichier(f, actif ? "1\n" : "0\n");
}
int instances(Ligne *l, int max) {
    char d[512], mc[32], uid[64], ver[64], *t, *s;
    struct dirent *e;
    DIR *o;
    int n = 0;
    snprintf(d, sizeof(d), "%s/instances", racine);
    if((o = opendir(d)) == NULL) return 0;
    while(n < max && (e = readdir(o)) != NULL) {
        Json *p;
        if(e->d_name[0] == '.' || strlen(e->d_name) >= sizeof(l->id) || (p = paquet(e->d_name)) == NULL) continue;
        memset(&l[n], 0, sizeof(*l));
        decrire(p, mc, uid, ver); jsonLiberer(p);
        snprintf(l[n].id, sizeof(l[n].id), "%s", e->d_name); snprintf(l[n].nom, sizeof(l[n].nom), "%s", e->d_name);
        snprintf(d, sizeof(d), "%s/instances/%s/instance.cfg", racine, e->d_name);
        if((t = lire(d)) != NULL && (s = strstr(t, "\nname=")) != NULL) snprintf(l[n].nom, sizeof(l[n].nom), "%.*s", (int)strcspn(s + 6, "\r\n"), s + 6);
        free(t);
        snprintf(l[n].detail, sizeof(l[n].detail), uid[0] ? "Minecraft %s, %s %s" : "Minecraft %s", mc, uid[0] ? nomCourt(uid) : "", ver);
        n++;
    }
    closedir(o);
    return n;
}
/* Le jeu suit la langue du launcher : posée au premier lancement, puis chaque fois que celle du launcher change (fichier
 * « langue_jeu », la dernière posée). Entre les deux, la langue choisie dans le jeu est gardée. */
static void langueJeu(const char *id, const char *mc) {
    char f[700], m[700], code[8], *t, *o, *p, *q;
    size_t n;
    langueMinecraft(mc, code, sizeof(code));
    snprintf(m, sizeof(m), "%s/instances/%s/langue_jeu", racine, id);
    if((t = lire(m)) != NULL) { int pareil = strncmp(t, code, strlen(code)) == 0; free(t); if(pareil) return; }
    snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/options.txt", racine, id);
    t = lire(f);
    n = t ? strlen(t) : 0;
    if((o = malloc(n + 32)) == NULL) { free(t); return; }
    p = t == NULL ? NULL : strncmp(t, "lang:", 5) == 0 ? t : (q = strstr(t, "\nlang:")) != NULL ? q + 1 : NULL;
    if(p != NULL) snprintf(o, n + 32, "%.*slang:%s%s", (int)(p - t), t, code, p + strcspn(p, "\r\n"));
    else snprintf(o, n + 32, "%s%slang:%s\n", t ? t : "", n && t[n - 1] != '\n' ? "\n" : "", code);
    ecrireFichier(f, o); ecrireFichier(m, code);
    free(o); free(t);
}
int instanceCreer(const char *nom, const char *mc, const char *uid, const char *version, char *id, int max) {
    char f[600], t[1200], b[48];
    int i, k;
    for(i = k = 0; nom[i] && k < 40; i++) if(isalnum((unsigned char)nom[i]) || strchr("-_ .", nom[i])) b[k++] = nom[i];
    while(k > 0 && (b[k - 1] == ' ' || b[k - 1] == '.')) k--;
    b[k] = 0;
    if(k == 0 || b[0] == '.') return erreur("nom d'instance vide");
    snprintf(id, max, "%s", b);
    for(i = 2; snprintf(f, sizeof(f), "%s/instances/%s", racine, id), tailleDe(f) >= 0; i++) snprintf(id, max, "%s %d", b, i);
    snprintf(f, sizeof(f), "%s/instances/%s/mmc-pack.json", racine, id);
    k = snprintf(t, sizeof(t), "{\n    \"components\": [\n        { \"uid\": \"net.minecraft\", \"version\": \"%s\", \"important\": true }", mc);
    if(uid != NULL && *uid) k += snprintf(t + k, sizeof(t) - k, ",\n        { \"uid\": \"%s\", \"version\": \"%s\" }", uid, version);
    snprintf(t + k, sizeof(t) - k, "\n    ],\n    \"formatVersion\": 1\n}\n");
    if(ecrireFichier(f, t) != 0) return -1;
    snprintf(f, sizeof(f), "%s/instances/%s/instance.cfg", racine, id);
    snprintf(t, sizeof(t), "[General]\nConfigVersion=1.2\nInstanceType=OneSix\nname=%s\n", nom);
    if(ecrireFichier(f, t) != 0) return -1;
    langueJeu(id, mc);
    return 0;
}

/* Effacer une instance. Un lien symbolique est enlevé, jamais suivi ; sur PS4 lstat suit les liens, on se fie donc au type rendu par readdir. */
static int effacerDedans(const char *d, const char *garder, int fond) {
    char p[1024];
    struct dirent *e;
    DIR *o;
    int faits, rc = 0;
    do {                                    /* relu tant qu'on enlève quelque chose : effacer peut décaler la lecture */
        if(fond > 32 || (o = opendir(d)) == NULL) return -1;
        faits = 0;
        while(rc == 0 && (e = readdir(o)) != NULL) {
            if(strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0 || (garder != NULL && strcmp(e->d_name, garder) == 0)) continue;
            if(snprintf(p, sizeof(p), "%s/%s", d, e->d_name) >= (int)sizeof(p)) { rc = -1; break; }
            if(e->d_type != DT_DIR) {       /* fichier ou lien */
                if(unlink(p) == 0) { faits++; continue; }
                if(e->d_type != DT_UNKNOWN || (errno != EPERM && errno != EISDIR)) { rc = -1; break; }
            }
            if(effacerDedans(p, NULL, fond + 1) != 0 || rmdir(p) != 0) rc = -1; else faits++;
        }
        closedir(o);
    } while(rc == 0 && faits > 0);
    return rc;
}
int instanceSupprimer(const char *id) {
    char d[600], f[700];
    struct dirent *e;
    struct stat s;
    DIR *o;
    int type = -1;
    if(!nomSur(id) || strchr(id, '/') != NULL || strlen(id) > 127) return erreur("instance refusée : %s", id);
    snprintf(d, sizeof(d), "%s/instances", racine);
    if((o = opendir(d)) == NULL) return erreur("instance introuvable : %s", id);
    while(type < 0 && (e = readdir(o)) != NULL) if(strcmp(e->d_name, id) == 0) type = e->d_type;
    closedir(o);
    snprintf(d, sizeof(d), "%s/instances/%s", racine, id);
    if(type == DT_UNKNOWN && lstat(d, &s) == 0 && S_ISDIR(s.st_mode)) type = DT_DIR;
    if(type != DT_DIR) return erreur("ce n'est pas un dossier d'instance : %s", id);
    snprintf(f, sizeof(f), "%s/mmc-pack.json", d);
    if(tailleDe(f) < 0) return erreur("ce n'est pas une instance : %s", id);
    /* la description part en dernier : interrompu, l'instance reste visible et peut être effacée à nouveau */
    if(effacerDedans(d, "mmc-pack.json", 0) != 0 || unlink(f) != 0 || rmdir(d) != 0) return erreur("suppression incomplète : %s", id);
    return 0;
}

/* ---- assemblage : les composants donnent bibliothèques, classe principale et options ---- */
#define MAXI_ANNEXES 320      /* NeoForge 1.20.4 en demande 187 */
typedef struct { char cle[160], version[80], chemin[360], url[600], sha1[41]; long taille; } Lib;
typedef struct { Lib lib[160]; int nlib; char classe[160], jeu[1200], tweak[8][160]; int ntweak; char jvm[8][160]; int njvm; Json *index; Lib client; int java;
                 char uid[12][64], ver[12][64]; int ncomp; Json *comp[12];
                 Lib annexe[MAXI_ANNEXES]; int nannexe; } Pack;       /* annexes : fichiers de l'installateur de Forge, hors du chemin des classes */

/* groupe:nom:version[:classe][@ext] */
static int maven(const char *nom, Lib *l) {
    char t[300], ext[16] = "jar", *p[4] = { 0 }, *s, *d;
    int n = 0;
    snprintf(t, sizeof(t), "%s", nom);
    if((s = strchr(t, '@')) != NULL) { *s = 0; snprintf(ext, sizeof(ext), "%s", s + 1); }
    for(s = t; s != NULL && n < 4; n++) { p[n] = s; if((s = strchr(s, ':')) != NULL) *s++ = 0; }
    if(n < 3) return -1;
    snprintf(l->cle, sizeof(l->cle), "%s:%s:%s", p[0], p[1], n > 3 ? p[3] : ""); snprintf(l->version, sizeof(l->version), "%s", p[2]);
    for(d = p[0]; *d; d++) if(*d == '.') *d = '/';
    snprintf(l->chemin, sizeof(l->chemin), "%s/%s/%s/%s-%s%s%s.%s", p[0], p[1], p[2], p[1], p[2], n > 3 ? "-" : "", n > 3 ? p[3] : "", ext);
    return nomSur(l->chemin) ? 0 : -1;
}
static int comparer(const char *a, const char *b) {
    while(*a || *b) {
        long x, y;
        if(isdigit((unsigned char)*a) && isdigit((unsigned char)*b)) { x = strtol(a, (char **)&a, 10); y = strtol(b, (char **)&b, 10); if(x != y) return x < y ? -1 : 1; continue; }
        if(*a != *b) return (unsigned char)*a < (unsigned char)*b ? -1 : 1;
        a++; b++;
    }
    return 0;
}
static int permise(const Json *l) {         /* règles : nous sommes « linux » */
    Json *r = jsonCle(l, "rules");
    int ok = r == NULL;
    for(r = r ? r->fils : NULL; r != NULL; r = r->suiv) {
        Json *os = jsonCle(r, "os");
        if(os == NULL || strcmp(jsonTexte(os, "name"), "linux") == 0) ok = strcmp(jsonTexte(r, "action"), "allow") == 0;
    }
    return ok;
}
static int bibliotheque(Json *j, Lib *l) {
    Json *a = jsonCle(jsonCle(j, "downloads"), "artifact");
    const char *base = jsonTexte(j, "url"), *abs = jsonTexte(j, "MMC-absoluteUrl");
    memset(l, 0, sizeof(*l));
    if(maven(jsonTexte(j, "name"), l) != 0) return -1;
    if(a != NULL) { snprintf(l->url, sizeof(l->url), "%s", jsonTexte(a, "url")); snprintf(l->sha1, 41, "%s", jsonTexte(a, "sha1")); l->taille = atol(jsonTexte(a, "size")); }
    else { snprintf(l->sha1, 41, "%s", jsonTexte(j, "sha1")); l->taille = atol(jsonTexte(j, "size")); }      /* Fabric : à côté du nom */
    if(a != NULL) ;
    else if(*abs) snprintf(l->url, sizeof(l->url), "%s", abs);
    else snprintf(l->url, sizeof(l->url), "%s%s%s", *base ? base : "https://libraries.minecraft.net/", *base && base[strlen(base) - 1] != '/' ? "/" : "", l->chemin);
    return 0;
}
/* LWJGL, la manette et Twitch sont remplacés ou absents sur PS4 ; oshi a besoin de code natif. JNA aussi : voir sansJna. */
static int inutile(const char *cle) {
    static const char *const non[] = { "org.lwjgl.lwjgl:lwjgl:", "org.lwjgl.lwjgl:lwjgl-platform:", "net.java.jinput:", "net.java.jutils:", "tv.twitch:", "oshi-project:", "jline:", NULL };
    int i;
    if(strstr(cle, ":natives-") != NULL) return 1;
    for(i = 0; non[i]; i++) if(strncmp(cle, non[i], strlen(non[i])) == 0) return 1;
    return 0;
}
/* Avec Java 8, les classes de JNA restent : des mods les emploient sans appel natif (com.sun.jna.Platform), et un appel
 * natif échoue proprement (UnsatisfiedLinkError). Avec les autres Java, elles sont retirées, comme avant. */
static void sansJna(Pack *p) {
    int i, n = 0;
    for(i = 0; i < p->nlib; i++) if(strncmp(p->lib[i].cle, "net.java.dev.jna:", 17) != 0) p->lib[n++] = p->lib[i];
    p->nlib = n;
}
static int composant(Pack *p, const char *uid, const char *version) {
    char q[200], v2[64];
    Json *j, *r, *i;
    int k;
    for(k = 0; k < p->ncomp; k++) if(strcmp(p->uid[k], uid) == 0) return 0;
    if(strcmp(uid, "org.lwjgl3") == 0 && (strncmp(version, "3.1.", 4) == 0 || strncmp(version, "3.3.", 4) == 0 || strncmp(version, "3.4.", 4) == 0)) version = "3.2.2";      /* la seule pour laquelle nos liens natifs sont construits (3.1, Minecraft 1.13 : autres signatures) ; complétée par lwjgl3-glfw.jar */
    if(p->ncomp == 12) return erreur("trop de composants");
    if(!nomSur(uid) || !nomSur(version) || strchr(version, '/')) return erreur("composant refuse : %s", uid);
    for(k = 0; k < p->ncomp && strcmp(p->uid[k], "net.minecraft") != 0; k++) ;
    if(strcmp(uid, FABRIC) == 0 && k < p->ncomp && !moderne(p->ver[k])) {
        j = k < p->ncomp ? metaFabric(p->ver[k], version) : NULL;
    } else { snprintf(q, sizeof(q), "%s/%s", uid, version); j = meta(q, 0); }
    if(j == NULL) return -1;
    if((r = jsonCle(j, "requires")) != NULL) for(i = r->fils; i != NULL; i = i->suiv) {      /* ce qu'il demande passe avant lui */
        const char *u = jsonTexte(i, "uid"), *v = jsonTexte(i, "equals");
        if(*v == 0) v = jsonTexte(i, "suggests");
        for(k = 0; k < p->ncomp && strcmp(p->uid[k], "net.minecraft") != 0; k++) ;
        if(*v == 0 && strcmp(u, "net.fabricmc.intermediary") == 0 && k < p->ncomp) v = p->ver[k];       /* noms communs de Fabric : une version par Minecraft */
        if(*v == 0) continue;
        snprintf(v2, sizeof(v2), "%s", v);
        if(strcmp(u, "net.minecraft") == 0) { for(k = 0; k < p->ncomp; k++) if(strcmp(p->uid[k], u) == 0 && strcmp(p->ver[k], v2) != 0) { jsonLiberer(j); return erreur("%s %s demande Minecraft %s", uid, version, v2); } }
        if(composant(p, u, v2) != 0) { jsonLiberer(j); return -1; }
    }
    k = p->ncomp++;
    snprintf(p->uid[k], 64, "%s", uid); snprintf(p->ver[k], 64, "%s", version); p->comp[k] = j;
    return 0;
}
static void fondre(Pack *p, Json *j) {
    Json *a, *l;
    Lib b;
    int i;
    if(*jsonTexte(j, "mainClass")) snprintf(p->classe, sizeof(p->classe), "%s", jsonTexte(j, "mainClass"));
    if(*jsonTexte(j, "minecraftArguments")) snprintf(p->jeu, sizeof(p->jeu), "%s", jsonTexte(j, "minecraftArguments"));
    if((a = jsonCle(j, "assetIndex")) != NULL) p->index = a;
    if((a = jsonCle(j, "mainJar")) != NULL) bibliotheque(a, &p->client);
    if((a = jsonCle(j, "compatibleJavaMajors")) != NULL) for(p->java = 0, a = a->fils; a != NULL; a = a->suiv) if(a->txt) {
        if(strcmp(a->txt, "8") == 0) p->java = 8;               /* nos moteurs : 8, 17 à partir de Minecraft 1.17, 21 à partir de 1.20.5, 25 à partir de 26.1 */
        else if(p->java != 8 && strcmp(a->txt, "17") == 0) p->java = 17;
        else if(p->java == 0 && strcmp(a->txt, "21") == 0) p->java = 21;
        else if(p->java == 0 && strcmp(a->txt, "25") == 0) p->java = 25;
    }
    if((a = jsonCle(j, "+tweakers")) != NULL) for(a = a->fils; a != NULL && p->ntweak < 8; a = a->suiv) if(a->txt) snprintf(p->tweak[p->ntweak++], 160, "%s", a->txt);
    if((a = jsonCle(j, "+jvmArgs")) != NULL) for(a = a->fils; a != NULL && p->njvm < 8; a = a->suiv) if(a->txt) snprintf(p->jvm[p->njvm++], 160, "%s", a->txt);
    if((l = jsonCle(j, "mavenFiles")) != NULL) for(l = l->fils; l != NULL && p->nannexe < MAXI_ANNEXES; l = l->suiv) if(permise(l) && bibliotheque(l, &p->annexe[p->nannexe]) == 0) p->nannexe++;
    if((l = jsonCle(j, "libraries")) != NULL) for(l = l->fils; l != NULL; l = l->suiv) {
        if(!permise(l) || (jsonCle(l, "natives") != NULL && jsonCle(jsonCle(l, "downloads"), "artifact") == NULL) || bibliotheque(l, &b) != 0 || inutile(b.cle)) continue;
        for(i = 0; i < p->nlib; i++) if(strcmp(p->lib[i].cle, b.cle) == 0) break;
        if(i == p->nlib) { if(p->nlib < 160) p->lib[p->nlib++] = b; } else if(comparer(p->lib[i].version, b.version) <= 0) p->lib[i] = b;
    }
}
static int assets(Pack *p) {
    char f[600], v[700], u[200], *t;
    const char *id = jsonTexte(p->index, "id");
    Json *j, *o;
    if(!nomSur(id)) return erreur("index des ressources absent");
    snprintf(f, sizeof(f), "%s/assets/indexes/%s.json", racine, id);
    tache(jsonTexte(p->index, "url"), f, jsonTexte(p->index, "sha1"), atol(jsonTexte(p->index, "size")));
    if(lancerTaches("Liste des ressources") != 0) return -1;
    if((t = lire(f)) == NULL || (j = jsonLire(t)) == NULL) return erreur("liste des ressources illisible");
    for(o = jsonCle(j, "objects"), o = o ? o->fils : NULL; o != NULL; o = o->suiv) {
        const char *h = jsonTexte(o, "hash");
        if(strlen(h) != 40 || strspn(h, "0123456789abcdef") != 40) continue;
        snprintf(v, sizeof(v), "%s/assets/objects/%.2s/%s", racine, h, h); snprintf(u, sizeof(u), "https://resources.download.minecraft.net/%.2s/%s", h, h);
        tache(u, v, h, atol(jsonTexte(o, "size")));
    }
    jsonLiberer(j);
    return 0;
}
static void remplacer(char *t, int max, const char *de, const char *par) {
    char *s = strstr(t, de);
    int a = strlen(de), b = strlen(par);
    if(s == NULL || (int)strlen(t) + b - a >= max) return;
    memmove(s + b, s + a, strlen(s + a) + 1); memcpy(s, par, b);
}
/* Réglages du jeu adaptés à la console, posés une seule fois par instance : ensuite, les choix du joueur sont gardés.
 * D'origine : 120 images/s visées, graphismes détaillés, nuages et ombres. L'écran en montre 60. */
static void reglages(const char *jeu) {
    static const char *const r[][2] = { { "maxFps", "60" }, { "enableVsync", "true" }, { "renderDistance", "8" }, { "fancyGraphics", "false" }, { "ao", "1" },
        { "particles", "1" }, { "renderClouds", "false" }, { "entityShadows", "false" }, { "snooperEnabled", "false" }, { "pauseOnLostFocus", "false" } };
    enum { NB = sizeof(r) / sizeof(r[0]) };
    char f[760], marque[760], *t, *o, *l;
    int i, n = 0;
    snprintf(marque, sizeof(marque), "%s/.reglages_ps4", jeu); snprintf(f, sizeof(f), "%s/options.txt", jeu);
    if(tailleDe(marque) >= 0) return;
    t = lire(f);
    if((o = malloc((t ? strlen(t) : 0) + 1024)) == NULL) { free(t); return; }
    for(l = t ? strtok(t, "\r\n") : NULL; l != NULL; l = strtok(NULL, "\r\n")) {
        for(i = 0; i < NB; i++) if(strncmp(l, r[i][0], strlen(r[i][0])) == 0 && l[strlen(r[i][0])] == ':') break;
        if(i == NB) n += sprintf(o + n, "%s\n", l);
    }
    for(i = 0; i < NB; i++) n += sprintf(o + n, "%s:%s\n", r[i][0], r[i][1]);
    if(ecrireFichier(f, o) == 0) ecrireFichier(marque, "1\n");
    free(o); free(t);
}
/* Identifiant d'un joueur sans compte, le même que calcule le jeu : MD5 de « OfflinePlayer:NOM », marqué version 3. */
static void identifiant(const char *joueur, char o[33]) {
    static const unsigned char d[4][4] = { { 7, 12, 17, 22 }, { 5, 9, 14, 20 }, { 4, 11, 16, 23 }, { 6, 10, 15, 21 } };
    unsigned char m[64] = { 0 }, *r;
    unsigned h[4] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476 }, a = h[0], b = h[1], c = h[2], e = h[3], w[16], f, t;
    int i, g, n = snprintf((char *)m, 56, "OfflinePlayer:%.40s", joueur);
    m[n] = 0x80; m[56] = n * 8 & 255; m[57] = n * 8 >> 8; memcpy(w, m, 64);
    for(i = 0; i < 64; i++) {
        if(i < 16) { f = (b & c) | (~b & e); g = i; } else if(i < 32) { f = (e & b) | (~e & c); g = (5 * i + 1) % 16; }
        else if(i < 48) { f = b ^ c ^ e; g = (3 * i + 5) % 16; } else { f = c ^ (b | ~e); g = 7 * i % 16; }
        f += a + (unsigned)(long long)(fabs(sin(i + 1)) * 4294967296.) + w[g]; t = d[i / 16][i % 4];
        a = e; e = c; c = b; b += f << t | f >> (32 - t);
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += e; r = (unsigned char *)h;
    r[6] = (r[6] & 15) | 0x30; r[8] = (r[8] & 63) | 0x80;
    for(i = 0; i < 16; i++) sprintf(o + 2 * i, "%02x", r[i]);
}
int instancePreparer(const char *id, const char *joueur, char *args, int max) {
    static char o[24000];
    static char jeton[6000];                 /* « 0 » : en solo */
    char joueurId[33], compte[32];
    int enligne;
    char f[700], g[700], mc[32], uid[64], ver[64], *s;
    Pack *p = calloc(1, sizeof(Pack));
    Json *j = paquet(id), *c;
    int rc = -1, i, n, trois, forge13 = 0, coeur3, deux = 0;                        /* trois : LWJGL 3, Minecraft 1.13 et plus */
    if(p == NULL || j == NULL || !nomSur(id)) { free(p); jsonLiberer(j); return erreur("instance illisible : %s", id); }
    avance.arret = 0; avance.erreur[0] = 0; avance.faits = avance.total = 0; etape("Catalogue");
    if(compteManque()) { erreur("Connectez une fois un compte Microsoft qui possède Minecraft Java pour jouer."); goto fin; }
    decrire(j, mc, uid, ver);
    if(mcImpossible(mc)) { erreur("Minecraft %s demande des bibliothèques que ce launcher n'a pas encore : elle ne peut pas démarrer.", mc); goto fin; }
    p->java = 8;
    for(c = jsonCle(j, "components"), c = c ? c->fils : NULL; c != NULL; c = c->suiv)
        if(composant(p, jsonTexte(c, "uid"), jsonTexte(c, "version")) != 0) goto fin;
    for(i = 0; i < p->ncomp; i++) fondre(p, p->comp[i]);
    if(p->java != 8) sansJna(p);
    if(!p->java) { erreur("Minecraft %s demande un Java plus recent que celui de la console", mc); goto fin; }
    if(p->client.url[0] == 0 || p->classe[0] == 0) { erreur("composants incomplets"); goto fin; }
    for(i = 0; i < p->nlib; i++) { snprintf(f, sizeof(f), "%s/libraries/%s", racine, p->lib[i].chemin); tache(p->lib[i].url, f, p->lib[i].sha1, p->lib[i].taille); }
    for(i = 0; i < p->nannexe; i++) { snprintf(f, sizeof(f), "%s/libraries/%s", racine, p->annexe[i].chemin); tache(p->annexe[i].url, f, p->annexe[i].sha1, p->annexe[i].taille); }
    snprintf(f, sizeof(f), "%s/libraries/%s", racine, p->client.chemin); tache(p->client.url, f, p->client.sha1, p->client.taille);
    if(lancerTaches("Minecraft et ses bibliotheques") != 0 || assets(p) != 0 || lancerTaches("Sons, langues et textures") != 0) goto fin;

    etape("Reglages PS4");
    snprintf(g, sizeof(g), "%s/instances/%s/.minecraft", racine, id);
    snprintf(f, sizeof(f), "%s/mods/x", g); dossiers(f);
    reglages(g);
    if((strcmp(uid, "net.minecraftforge") == 0 && comparer(mc, "1.17") >= 0) || strcmp(uid, "net.neoforged") == 0) {       /* sa fenêtre de chargement dessine depuis un autre fil */
        snprintf(f, sizeof(f), "%s/config/fml.toml", g);
        if(tailleDe(f) < 0) ecrireFichier(f, "earlyWindowControl = false\n");
    }
    if(strcmp(uid, "net.minecraftforge") == 0) {
        snprintf(f, sizeof(f), "%s/config/splash.properties", g);
        if(tailleDe(f) < 0) ecrireFichier(f, "enabled=false\n");          /* un second fil d'affichage, impossible ici */
        if(strcmp(mc, "1.12.2") == 0) {      /* même correction que ps4-allegement, prévue par ce Forge */
            snprintf(f, sizeof(f), "%s/config/forge.cfg", g);
            if(tailleDe(f) < 0) ecrireFichier(f, "client {\n    B:alwaysSetupTerrainOffThread=true\n}\n");
        }
        if(strcmp(mc, "1.8.9") == 0) {
            char de[400];
            snprintf(de, sizeof(de), "%s/ps4/ps4-allegement.jar", racine); snprintf(f, sizeof(f), "%s/mods/ps4-allegement.jar", g);
            if(tailleDe(de) > 0 && tailleDe(de) != tailleDe(f)) copier(de, f);
        }
    }
    if(strcmp(uid, FABRIC) == 0 && strcmp(mc, "1.8.9") == 0) {
        char de[400];
        snprintf(de, sizeof(de), "%s/ps4/ps4-allegement-fabric.jar", racine); snprintf(f, sizeof(f), "%s/mods/ps4-allegement-fabric.jar", g);
        if(tailleDe(de) > 0 && tailleDe(de) != tailleDe(f)) copier(de, f);
    }
    for(i = 0; i < p->ncomp && strcmp(p->uid[i], "org.lwjgl3") != 0; i++) ;
    trois = i < p->ncomp;
    deux = duoPossible(mc, uid) && duoActif(id, uid);
    langueJeu(id, mc);
    char moteur[40];
    int memoire = reglagesLignes(racine, id, mc, (p->java >= 17 && uid[0]) || deux ? 1536 : 1024, moteur, sizeof(moteur));      /* les choix du joueur, voir reglages.h */
    n = snprintf(o, sizeof(o), "-Dps4.java=%d\n%s-Duser.dir=%s\n-Xms64m\n-Xmx%dm\n-Dsun.nio.MaxDirectMemorySize=268435456\n", p->java, moteur, g, memoire);
    { char code[8]; langueMinecraft("1.20", code, sizeof(code)); n += snprintf(o + n, sizeof(o) - n, "-Dps4.langue=%s\n", code); }    /* les annonces du côté Java (écran partagé) */
    for(i = 0; i < p->njvm; i++) n += snprintf(o + n, sizeof(o) - n, "%s\n", p->jvm[i]);
    for(i = 0; i < p->nannexe; i++) if(strcmp(p->annexe[i].cle, "net.minecraftforge:forge:installer") == 0 || strcmp(p->annexe[i].cle, "net.neoforged:forge:installer") == 0
            || strcmp(p->annexe[i].cle, "net.neoforged:neoforge:installer") == 0)      /* Forge moderne se construit au premier lancement */
        forge13 = 1,
        n += snprintf(o + n, sizeof(o) - n, "-Dfml.earlyprogresswindow=false\n-Dforgewrapper.librariesDir=%s/libraries\n-Dforgewrapper.installer=%s/libraries/%s\n-Dforgewrapper.minecraft=%s/libraries/%s\n", racine, racine, p->annexe[i].chemin, racine, p->client.chemin);
    n += snprintf(o + n, sizeof(o) - n, "%s-Djava.class.path=%s/ps4/ps4.jar%s%s%s%s%s%s", trois ? "-Dorg.lwjgl.system.allocator=system\n" : "", racine, trois ? "" : ":", trois ? "" : racine, trois ? "" : "/ps4/lwjgl-ps4.jar", p->java == 8 ? ":" : "", p->java == 8 ? racine : "", p->java == 8 ? "/ps4/zipfs.jar" : "");       /* zipfs : Fabric et 1.12 ouvrent les jars comme des dossiers */
    if(trois && p->java >= 25) n += snprintf(o + n, sizeof(o) - n, ":%s/ps4/lwjgl3-recent.jar", racine);
    if(trois) n += snprintf(o + n, sizeof(o) - n, ":%s/ps4/lwjgl3-glfw.jar", racine);
    if(forge13 && p->java == 8) n += snprintf(o + n, sizeof(o) - n, ":%s/ps4/nashorn.jar", racine);      /* les mods de Forge 1.13+ se modifient en JavaScript */
    snprintf(f, sizeof(f), "%s/ps4/lwjgl-3.2.2.jar", racine); coeur3 = tailleDe(f) > 0;      /* corrigé, voir ps4/java_lwjgl3/Retenir.java */
    for(i = 0; i < p->nlib && n < (int)sizeof(o) - 1500; i++)      /* deux jars pour un même paquet : refusé par les modules de Forge */
        if(coeur3 && strcmp(p->lib[i].chemin, "org/lwjgl/lwjgl/3.2.2/lwjgl-3.2.2.jar") == 0) n += snprintf(o + n, sizeof(o) - n, ":%s", f);
        else if(!(trois && p->java >= 17 && strncmp(p->lib[i].cle, "org.lwjgl:lwjgl-glfw", 20) == 0)) n += snprintf(o + n, sizeof(o) - n, ":%s/libraries/%s", racine, p->lib[i].chemin);
    n += snprintf(o + n, sizeof(o) - n, ":%s/libraries/%s\n%s%s\n", racine, p->client.chemin,
                  deux ? "ps4.Duo\n" : strcmp(mc, "1.8.9") == 0 && uid[0] == 0 ? "ps4.Depart\n" : "", p->classe);
    identifiant(joueur, joueurId); snprintf(jeton, sizeof(jeton), "0");
    if(profilActif(compte)) { joueur = compte; identifiant(joueur, joueurId); enligne = -1; }      /* profil hors ligne : aucun réseau */
    else if((enligne = comptePourJeu(compte, joueurId, jeton, sizeof(jeton))) >= 0) joueur = compte; else identifiant(joueur, joueurId);
    remplacer(p->jeu, sizeof(p->jeu), "${auth_player_name}", joueur); remplacer(p->jeu, sizeof(p->jeu), "${version_name}", mc);
    remplacer(p->jeu, sizeof(p->jeu), "${assets_index_name}", jsonTexte(p->index, "id"));
    remplacer(p->jeu, sizeof(p->jeu), "${auth_uuid}", joueurId);
    remplacer(p->jeu, sizeof(p->jeu), "${user_properties}", "{}"); remplacer(p->jeu, sizeof(p->jeu), "${user_type}", enligne > 0 ? "msa" : "legacy");
    remplacer(p->jeu, sizeof(p->jeu), "${version_type}", "release");
    for(s = strtok(p->jeu, " "); s != NULL; s = strtok(NULL, " ")) {     /* les chemins peuvent contenir des espaces : un argument par ligne */
        const char *v = strcmp(s, "${game_directory}") == 0 ? g : strcmp(s, "${auth_access_token}") == 0 ? jeton : s;
        if(strcmp(s, "${assets_root}") == 0 || strcmp(s, "${game_assets}") == 0) { snprintf(f, sizeof(f), "%s/assets", racine); v = f; }
        n += snprintf(o + n, sizeof(o) - n, "%s\n", v);
    }
    n += snprintf(o + n, sizeof(o) - n, "--width\n1280\n--height\n720\n");
    for(i = 0; i < p->ntweak; i++) n += snprintf(o + n, sizeof(o) - n, "--tweakClass\n%s\n", p->tweak[i]);
    if(n >= (int)sizeof(o) - 1) { erreur("trop de bibliotheques"); goto fin; }
    snprintf(args, max, "%s/lancement.args", racine);
    rc = ecrireFichier(args, o);
    etape(rc == 0 ? "Pret" : "Echec");
fin:
    for(i = 0; i < p->ncomp; i++) jsonLiberer(p->comp[i]);
    free(p); jsonLiberer(j);
    return rc;
}

/* ---- Modrinth : aucune clé à demander ---- */
static char *envoyerWeb(const char *url, const char *corps);
static void encoder(const char *t, char *o, int max);
static void encoder(const char *t, char *o, int max) {
    int n = 0;
    for(; *t && n < max - 4; t++) if(isalnum((unsigned char)*t) || strchr("-_.", *t)) o[n++] = *t; else n += sprintf(o + n, "%%%02X", (unsigned char)*t);
    o[n] = 0;
}
static const char *chargeurModrinth(const char *uid, const char *mc) {
    return strcmp(uid, "net.minecraftforge") == 0 ? "forge" : strcmp(uid, FABRIC) == 0 ? (moderne(mc) ? "fabric" : "legacy-fabric") : strcmp(uid, "net.neoforged") == 0 ? (strcmp(mc, "1.20.1") == 0 ? "forge" : "neoforge")      /* en 1.20.1, NeoForge joue les mods de Forge */
        
         : strcmp(uid, "org.quiltmc.quilt-loader") == 0 ? "quilt" : strcmp(uid, "com.mumfrey.liteloader") == 0 ? "liteloader" : NULL;
}
/* Sur une ligne, sans signe de commande. */
static void propre(char *t) { for(; *t; t++) if((unsigned char)*t < 32) *t = ' '; }
static const char *cadre(const char *id, char *mc) {
    char uid[64], ver[64];
    Json *p = paquet(id);
    const char *c;
    decrire(p, mc, uid, ver); jsonLiberer(p);
    if((c = chargeurModrinth(uid, mc)) == NULL) erreur("cette instance n'a pas de chargeur de mods");
    return c;
}
static const char *const tris[] = { "downloads", "relevance", "updated" };
static int resultats(const char *texte, const char *facettes, int tri, int debut, Ligne *l, int max) {
    char q[200], f[2400], u[3000];
    Json *j, *h;
    int n = 0;
    encoder(texte, q, sizeof(q)); encoder(facettes, f, sizeof(f));
    snprintf(u, sizeof(u), "https://api.modrinth.com/v2/search?query=%s&limit=%d&offset=%d&facets=%s&index=%s", q, max, debut, f, tris[tri >= 0 && tri < TRI_NB ? tri : 0]);
    if((j = jsonLire(texteWeb(u))) == NULL) return -1;
    for(h = jsonCle(j, "hits"), h = h ? h->fils : NULL; h != NULL && n < max; h = h->suiv, n++) {
        memset(&l[n], 0, sizeof(*l));
        snprintf(l[n].id, sizeof(l[n].id), "%s", jsonTexte(h, "project_id")); snprintf(l[n].projet, sizeof(l[n].projet), "%s", jsonTexte(h, "project_id"));
        snprintf(l[n].nom, sizeof(l[n].nom), "%s", jsonTexte(h, "title")); snprintf(l[n].auteur, sizeof(l[n].auteur), "%s", jsonTexte(h, "author"));
        snprintf(l[n].detail, sizeof(l[n].detail), "%s", jsonTexte(h, "description")); snprintf(l[n].icone, sizeof(l[n].icone), "%s", jsonTexte(h, "icon_url"));
        l[n].extra = atoi(jsonTexte(h, "downloads")); texteNettoyer(l[n].nom); texteNettoyer(l[n].auteur); texteNettoyer(l[n].detail);
    }
    jsonLiberer(j);
    return n;
}
/* La catégorie, comme une facette de plus. */
static void facetteCategorie(char *o, int max, const char *categorie) {
    o[0] = 0;
    if(categorie && *categorie && strspn(categorie, "abcdefghijklmnopqrstuvwxyz0123456789-") == strlen(categorie)) snprintf(o, max, ",[\"categories:%s\"]", categorie);
}
int modsChercher(const char *id, const char *texte, int tri, const char *categorie, int debut, Ligne *l, int max) {
    return contenuChercher(id, CONTENU_MODS, texte, tri, categorie, debut, l, max);
}
static int installeDans(const char *id, int quoi, const char *projet, char *fichier, int max);
static const char *contenuCadre(const char *id, int quoi, char *mc);
static int hotePermis(const char *u);
/* Les dossiers de chaque sorte de contenu, dans .minecraft. */
static const char *const dossierDe[] = { "mods", "shaderpacks", "resourcepacks" };
static const char *const typeDe[] = { "mod", "shader", "resourcepack" };
/* Les chargeurs demandés à Modrinth, en liste JSON sans crochets. Quilt et Legacy Fabric jouent aussi les mods de Fabric. */
static const char *chargeursDe(int quoi, const char *c) {
    static char o[64];
    if(quoi == CONTENU_SHADERS) return "\"iris\",\"optifine\"";
    if(quoi == CONTENU_RESSOURCES) return "\"minecraft\"";
    snprintf(o, sizeof(o), "\"%s\"%s", c, strcmp(c, "legacy-fabric") == 0 || strcmp(c, "quilt") == 0 ? ",\"fabric\"" : "");
    return o;
}
static int prendreMod(const char *id, const char *projet, const char *mc, const char *c, char vus[][32], int *nvus) {
    char u[400], f[700];
    Json *j, *v, *d, *k;
    int i, rc = 0;
    for(i = 0; i < *nvus; i++) if(strcmp(vus[i], projet) == 0) return 0;
    if(*nvus == 32 || strlen(projet) > 31 || strspn(projet, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") != strlen(projet)) return erreur("mod refuse");
    if(*nvus > 0) {          /* dépendance déjà là : pas de second jar ; éteinte : rallumée */
        char la[128];
        int etat = installeDans(id, CONTENU_MODS, projet, la, sizeof(la));
        if(etat == 1) return 0;
        if(etat == 2 && contenuBasculer(id, CONTENU_MODS, la) == 0) return 0;
    }
    strcpy(vus[(*nvus)++], projet);
    { char a[80], e[240];
      snprintf(a, sizeof(a), "[%s]", chargeursDe(CONTENU_MODS, c)); encoder(a, e, sizeof(e));
      snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/version?game_versions=%%5B%%22%s%%22%%5D&loaders=%s", projet, mc, e); }
    if((j = jsonLire(texteWeb(u))) == NULL) return -1;
    for(v = j->fils; v != NULL && v->suiv != NULL && strcmp(jsonTexte(v, "version_type"), "release") != 0; v = v->suiv) ;
    if(v == NULL || strcmp(jsonTexte(v, "version_type"), "release") != 0) v = j->fils;       /* la plus récente, stable si possible */
    if(v == NULL) { jsonLiberer(j); return erreur("pas de version pour Minecraft %s et %s", mc, c); }
    for(k = jsonCle(v, "files"), k = k ? k->fils : NULL, d = k; k != NULL; k = k->suiv) if(jsonTexte(k, "primary")[0] == 't') { d = k; break; }
    if(d == NULL || !nomSur(jsonTexte(d, "filename")) || strchr(jsonTexte(d, "filename"), '/') || strlen(jsonTexte(d, "filename")) >= 112 || !hotePermis(jsonTexte(d, "url"))) { jsonLiberer(j); return erreur("fichier de mod refuse"); }
    snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/mods/%s", racine, id, jsonTexte(d, "filename"));
    tache(jsonTexte(d, "url"), f, jsonTexte(jsonCle(d, "hashes"), "sha1"), atol(jsonTexte(d, "size")));
    for(d = jsonCle(v, "dependencies"), d = d ? d->fils : NULL; d != NULL && rc == 0; d = d->suiv)
        if(strcmp(jsonTexte(d, "dependency_type"), "required") == 0 && *jsonTexte(d, "project_id")) rc = prendreMod(id, jsonTexte(d, "project_id"), mc, c, vus, nvus);
    jsonLiberer(j);
    return rc;
}
int modInstaller(const char *id, const char *projet) {
    char vus[32][32], mc[32];
    const char *c = cadre(id, mc);
    int n = 0;
    if(c == NULL || !nomSur(id)) return -1;
    avance.arret = 0; avance.erreur[0] = 0; etape("Recherche du mod");
    modsIdentifier(id); avance.erreur[0] = 0;
    if(prendreMod(id, projet, mc, c, vus, &n) != 0) { while(ntaches > 0) { ntaches--; free(taches[ntaches].url); free(taches[ntaches].vers); } return -1; }
    return lancerTaches("Mods");
}
/* ---- quels projets sont ces jars : empreinte du fichier, puis Modrinth ---- */
#define CONNUS 600
typedef struct { char sha1[41], projet[24]; } Empreinte;
typedef struct { char projet[24], titre[100], icone[200], slug[64]; } Projet;

typedef struct { char nom[200]; long taille, date; char sha1[41]; } Jar;
static Empreinte empreintes[CONNUS]; static int nempreintes, empreintesLues;
static Projet projets[CONNUS]; static int nprojets;
static Jar jars[CONNUS]; static int njars;
static const char *empreinteProjet(const char *sha1) {
    int i;
    for(i = 0; i < nempreintes; i++) if(strcmp(empreintes[i].sha1, sha1) == 0) return empreintes[i].projet;
    return NULL;
}
static Projet *projetConnu(const char *p) {
    int i;
    for(i = 0; i < nprojets; i++) if(strcmp(projets[i].projet, p) == 0) return &projets[i];
    return NULL;
}
static int identifiantSur(const char *p) { return *p && strlen(p) < 24 && strspn(p, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") == strlen(p); }
static void empreinteNoter(const char *sha1, const char *projet) {
    if(nempreintes == CONNUS) nempreintes = 0;
    snprintf(empreintes[nempreintes].sha1, 41, "%s", sha1); snprintf(empreintes[nempreintes++].projet, 24, "%s", projet);
}
static void memoireLire(void) {             /* meta/identites.txt : « empreinte projet », gardé pour les essais sans réseau */
    char f[300], *t, *s, sha1[41], p[24];
    if(empreintesLues) return;
    empreintesLues = 1;
    snprintf(f, sizeof(f), "%s/meta/identites.txt", racine);
    if((t = lire(f)) == NULL) return;
    for(s = t; s != NULL; s = strchr(s, '\n'), s = s ? s + 1 : NULL) if(sscanf(s, "%40s %23s", sha1, p) == 2 && strlen(sha1) == 40 && identifiantSur(p)) empreinteNoter(sha1, p);
    free(t);
}
static void memoireEcrire(void) {
    char f[300], *t = malloc(CONNUS * 66 + 1);
    int i, n = 0;
    if(t == NULL) return;
    t[0] = 0;
    for(i = 0; i < nempreintes; i++) n += snprintf(t + n, CONNUS * 66 + 1 - n, "%s %s\n", empreintes[i].sha1, empreintes[i].projet);
    snprintf(f, sizeof(f), "%s/meta/identites.txt", racine);
    ecrireFichier(f, t); free(t);
}
/* Empreinte du fichier : celle gardée s'il n'a pas changé, sinon calculée si « lireTout ». */
static const char *empreinteJar(const char *f, int lireTout) {
    struct stat s;
    unsigned char h[20], b[16384];
    Sha1 sha;
    FILE *d;
    int i, n;
    char cle[200];
    if(stat(f, &s) != 0) return NULL;
    /* « .disabled » mis à part : éteindre ou rallumer ne change pas le contenu */
    snprintf(cle, sizeof(cle), "%s", f + (strlen(f) > 199 ? strlen(f) - 199 : 0));
    if((n = strlen(cle)) > 9 && strcmp(cle + n - 9, ".disabled") == 0) cle[n - 9] = 0;
    for(i = 0; i < njars; i++) if(jars[i].taille == (long)s.st_size && jars[i].date == (long)s.st_mtime && strcmp(jars[i].nom, cle) == 0) return jars[i].sha1;
    if(!lireTout || (d = fopen(f, "rb")) == NULL) return NULL;
    sha1Debut(&sha);
    while((n = fread(b, 1, sizeof(b), d)) > 0) sha1Ajouter(&sha, b, n);
    fclose(d);
    sha1Fin(&sha, h);
    if(njars == CONNUS) njars = 0;
    snprintf(jars[njars].nom, sizeof(jars[njars].nom), "%s", cle);
    jars[njars].taille = s.st_size; jars[njars].date = s.st_mtime; enHexa(h, jars[njars].sha1);
    return jars[njars++].sha1;
}
static int finit(const char *n, const char *fin) { size_t a = strlen(n), b = strlen(fin); return a > b && strcasecmp(n + a - b, fin) == 0; }
/* mods : des .jar ; shaders et packs de ressources : des .zip. Éteint : « .disabled » au bout. */
static int estContenu(int quoi, const char *n) {
    const char *e = quoi == CONTENU_MODS ? ".jar" : ".zip";
    char x[16];
    snprintf(x, sizeof(x), "%s.disabled", e);
    return (finit(n, e) || finit(n, x)) && strncmp(n, "ps4-allegement", 14) != 0 && strlen(n) < sizeof(((Ligne *)0)->id);
}

/* Demande les titres et les icônes qui manquent, cent à la fois. */
static void projetsDemander(char ids[][24], int n) {
    char u[3200], l[2900], e[2900];
    int i = 0;
    while(i < n) {
        Json *j, *p;
        int k = 0, pris = 0;
        for(; i < n && pris < 90; i++) if(projetConnu(ids[i]) == NULL) { k += snprintf(l + k, sizeof(l) - k, "%s\"%s\"", pris ? "," : "[", ids[i]); pris++; }
        if(!pris) break;
        snprintf(l + k, sizeof(l) - k, "]"); encoder(l, e, sizeof(e));
        snprintf(u, sizeof(u), "https://api.modrinth.com/v2/projects?ids=%s", e);
        if((j = jsonLire(texteWeb(u))) == NULL) break;
        for(p = j->type == '[' ? j->fils : NULL; p != NULL; p = p->suiv) {
            Projet *q;
            if(!identifiantSur(jsonTexte(p, "id")) || projetConnu(jsonTexte(p, "id")) != NULL) continue;
            if(nprojets == CONNUS) nprojets = 0;
            q = &projets[nprojets++];
            snprintf(q->projet, sizeof(q->projet), "%s", jsonTexte(p, "id")); snprintf(q->titre, sizeof(q->titre), "%s", jsonTexte(p, "title"));
            snprintf(q->icone, sizeof(q->icone), "%s", jsonTexte(p, "icon_url")); texteNettoyer(q->titre);
            snprintf(q->slug, sizeof(q->slug), "%s", jsonTexte(p, "slug"));
        }
        jsonLiberer(j);
    }
}
void contenuIdentifier(const char *id, int quoi) {
    static char ids[CONNUS][24], inconnus[CONNUS][41];
    char d[600], f[900];
    struct dirent *e;
    DIR *o;
    int n = 0, ni = 0, i;
    if(!nomSur(id) || quoi < 0 || quoi >= CONTENU_NB) return;
    memoireLire();
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/%s", racine, id, dossierDe[quoi]);
    if((o = opendir(d)) == NULL) return;
    while(n < CONNUS && ni < CONNUS && (e = readdir(o)) != NULL) {
        const char *s, *p;
        if(!estContenu(quoi, e->d_name)) continue;
        snprintf(f, sizeof(f), "%s/%s", d, e->d_name);
        if((s = empreinteJar(f, 1)) == NULL) continue;
        if((p = empreinteProjet(s)) != NULL) snprintf(ids[n++], 24, "%s", p); else snprintf(inconnus[ni++], 41, "%s", s);
    }
    closedir(o);
    for(i = 0; i < ni; i += 100) {
        char *corps = malloc(100 * 45 + 64), *t;
        Json *j, *v;
        int k, x, neuf = 0;
        if(corps == NULL) break;
        k = sprintf(corps, "{\"algorithm\":\"sha1\",\"hashes\":[");
        for(x = i; x < ni && x < i + 100; x++) k += sprintf(corps + k, "%s\"%s\"", x > i ? "," : "", inconnus[x]);
        sprintf(corps + k, "]}");
        t = envoyerWeb("https://api.modrinth.com/v2/version_files", corps);
        free(corps);
        if((j = jsonLire(t)) == NULL) break;
        for(v = j->type == '{' ? j->fils : NULL; v != NULL; v = v->suiv) {
            const char *p = jsonTexte(v, "project_id");
            if(strlen(v->cle) != 40 || !identifiantSur(p)) continue;
            empreinteNoter(v->cle, p); neuf = 1;
            if(n < CONNUS) snprintf(ids[n++], 24, "%s", p);
        }
        jsonLiberer(j);
        if(neuf) memoireEcrire();
    }
    projetsDemander(ids, n);
}
void modsIdentifier(const char *id) { contenuIdentifier(id, CONTENU_MODS); }
int contenuPresents(const char *id, int quoi, Ligne *l, int max) {
    char d[600], f[900];
    struct dirent *e;
    DIR *o;
    int n = 0;
    if(!nomSur(id) || quoi < 0 || quoi >= CONTENU_NB) return 0;
    memoireLire();
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/%s", racine, id, dossierDe[quoi]);
    if((o = opendir(d)) == NULL) return 0;
    while(n < max && (e = readdir(o)) != NULL) {
        const char *s, *p = NULL;
        Projet *q = NULL;
        if(!estContenu(quoi, e->d_name)) continue;
        memset(&l[n], 0, sizeof(*l)); l[n].extra = !finit(e->d_name, ".disabled"); l[n].installe = l[n].extra ? 1 : 2;
        snprintf(l[n].nom, sizeof(l[n].nom), "%s", e->d_name); snprintf(l[n].id, sizeof(l[n].id), "%s", e->d_name);
        snprintf(f, sizeof(f), "%s/%s", d, e->d_name);
        if((s = empreinteJar(f, 0)) != NULL && (p = empreinteProjet(s)) != NULL) { snprintf(l[n].projet, sizeof(l[n].projet), "%s", p); q = projetConnu(p); }
        if(q != NULL) { snprintf(l[n].nom, sizeof(l[n].nom), "%s", q->titre); snprintf(l[n].icone, sizeof(l[n].icone), "%s", q->icone); }
        snprintf(l[n].detail, sizeof(l[n].detail), "%s  ·  %.130s", l[n].extra ? _T("Actif") : _T("Éteint : le jeu l'ignore"), e->d_name); n++;
    }
    closedir(o);
    return n;
}
int modsPresents(const char *id, Ligne *l, int max) { return contenuPresents(id, CONTENU_MODS, l, max); }
/* Le fichier de l'instance qui est ce projet : 0 aucun, 1 actif, 2 éteint. */
static int installeDans(const char *id, int quoi, const char *projet, char *fichier, int max) {
    static Ligne l[CONNUS];
    int i, n, r = 0;
    n = contenuPresents(id, quoi, l, CONNUS);
    for(i = 0; i < n; i++) if(strcmp(l[i].projet, projet) == 0 && r != 1) { r = l[i].installe; if(fichier) snprintf(fichier, max, "%s", l[i].id); }
    return r;
}
static void contenuMarquer(const char *id, int quoi, Ligne *l, int n) {
    static Ligne p[CONNUS];
    int i, k, m = contenuPresents(id, quoi, p, CONNUS);
    for(i = 0; i < n; i++) {
        l[i].installe = 0;
        for(k = 0; k < m; k++) if(p[k].projet[0] && strcmp(p[k].projet, l[i].projet) == 0 && l[i].installe != 1) l[i].installe = p[k].installe;
    }
}
void modsMarquer(const char *id, Ligne *l, int n) { contenuMarquer(id, CONTENU_MODS, l, n); }
static int cheminContenu(const char *id, int quoi, const char *fichier, char *o, int max) {
    if(quoi < 0 || quoi >= CONTENU_NB || !nomSur(id) || !nomSur(fichier) || strchr(fichier, '/') || !estContenu(quoi, fichier)) return erreur("fichier de mod refuse");
    snprintf(o, max, "%s/instances/%s/.minecraft/%s/%s", racine, id, dossierDe[quoi], fichier);
    return 0;
}
int contenuRetirer(const char *id, int quoi, const char *fichier) {
    char a[900];
    if(cheminContenu(id, quoi, fichier, a, sizeof(a)) != 0) return -1;
    return unlink(a) == 0 ? 0 : erreur("impossible de retirer %s", fichier);
}
/* N'écrase jamais : si l'autre nom existe déjà, rien n'est changé. */
int contenuBasculer(const char *id, int quoi, const char *fichier) {
    char a[900], b[920];
    if(cheminContenu(id, quoi, fichier, a, sizeof(a)) != 0) return -1;
    snprintf(b, sizeof(b), "%s", a);
    if(finit(b, ".disabled")) b[strlen(b) - 9] = 0; else strcat(b, ".disabled");
    if(tailleDe(b) >= 0) return erreur("impossible de changer %s", fichier);
    return rename(a, b) == 0 ? 0 : erreur("impossible de changer %s", fichier);
}
int modRetirer(const char *id, const char *fichier) { return contenuRetirer(id, CONTENU_MODS, fichier); }
int modBasculer(const char *id, const char *fichier) { return contenuBasculer(id, CONTENU_MODS, fichier); }

/* ---- modpacks .mrpack : une archive zip avec la liste des fichiers et des réglages ---- */
#define L2(p) ((p)[0] | (p)[1] << 8)
#define L4(p) ((unsigned long)(p)[0] | (unsigned long)(p)[1] << 8 | (unsigned long)(p)[2] << 16 | (unsigned long)(p)[3] << 24)
typedef struct { unsigned char *d; long n, entree; int reste; } Zip;
static int zipOuvrir(Zip *z, char *t, long n) {
    long i;
    z->d = (unsigned char *)t; z->n = n;
    for(i = n - 22; i >= 0 && i > n - 65600; i--) if(L4(z->d + i) == 0x06054b50) { z->reste = L2(z->d + i + 10); z->entree = L4(z->d + i + 16); return 0; }
    return -1;
}
/* Entrée suivante : son nom, et son contenu décompressé (à libérer). 0 : plus rien ; -1 : archive abîmée. */
static int zipSuivante(Zip *z, char *nom, int max, char **contenu, long *taille, const char *voulu) {
    unsigned char *e = z->d + z->entree, *l;
    long c, t, ln, debut;
    int m;
    if(z->reste-- <= 0) return 0;
    if(z->entree < 0 || z->entree + 46 > z->n || L4(e) != 0x02014b50) return -1;
    m = L2(e + 10); c = L4(e + 20); t = L4(e + 24); ln = L2(e + 28); debut = L4(e + 42);
    if(z->entree + 46 + ln > z->n || t > 256L << 20) return -1;
    snprintf(nom, max, "%.*s", (int)ln, e + 46);
    z->entree += 46 + ln + L2(e + 30) + L2(e + 32);
    *contenu = NULL; *taille = t;
    if(nom[strlen(nom) - (ln > 0)] == '/' || (voulu != NULL && strcmp(voulu, nom) != 0)) return 1;
    l = z->d + debut;
    if(debut + 30 > z->n || L4(l) != 0x04034b50 || (debut += 30 + L2(l + 26) + L2(l + 28)) + c > z->n || (*contenu = malloc(t + 1)) == NULL) return -1;
    if(m == 0 && c == t) memcpy(*contenu, z->d + debut, t);
    else {
        z_stream s;
        int rc;
        memset(&s, 0, sizeof(s)); s.next_in = z->d + debut; s.avail_in = c; s.next_out = (unsigned char *)*contenu; s.avail_out = t;
        rc = m == 8 && inflateInit2(&s, -15) == Z_OK ? inflate(&s, Z_FINISH) : Z_DATA_ERROR;
        inflateEnd(&s);
        if(rc != Z_STREAM_END || (long)s.total_out != t) { free(*contenu); *contenu = NULL; return -1; }
    }
    (*contenu)[t] = 0;
    return 1;
}
static int ecrireBrut(const char *f, const char *t, long n) {
    FILE *d;
    int ok;
    dossiers(f);
    if((d = fopen(f, "wb")) == NULL) return erreur("ecriture impossible : %s", f);
    ok = (long)fwrite(t, 1, n, d) == n; ok &= fclose(d) == 0;
    return ok ? 0 : erreur("ecriture impossible : %s", f);
}
static int hotePermis(const char *u) {      /* liste du format mrpack */
    static const char *const h[] = { "https://cdn.modrinth.com/", "https://github.com/", "https://raw.githubusercontent.com/", "https://gitlab.com/" };
    int i;
    for(i = 0; i < 4; i++) if(strncmp(u, h[i], strlen(h[i])) == 0) return 1;
    return 0;
}
/* Versions préférées quand un modpack en a plusieurs, les plus proches de celles jouées sur console ; sinon la dernière qu'il propose,
 * jamais testée peut-être : rien n'est refusé d'avance (packPermis). */
static const char *const versionsPacks[] = { "1.7.10", "1.8.9", "1.12.2", "1.16.5", "1.17.1", "1.18.2", "1.19.2", "1.19.4", "1.20.1", "1.20.4", "1.20.6", "1.21.1", "1.21.4", "1.21.5", "1.21.8", "1.21.10", "1.21.11" };
#define NB_PACKS ((int)(sizeof(versionsPacks) / sizeof(*versionsPacks)))
static int packPermis(const char *mc) { return *mc >= '1' && *mc <= '9' && strspn(mc, "0123456789.") == strlen(mc) && comparer(mc, "1.7") >= 0; }      /* pas les préversions */
static Json *choisirPack(Json *j);
/* Les versions d'un modpack chez Modrinth : d'abord parmi les préférées, sinon toutes. */
static Json *packVersions(const char *projet) {
    char l[400] = "[", e[1200], u[1500];
    int i, n = 1;
    Json *j;
    for(i = 0; i < NB_PACKS; i++) n += snprintf(l + n, sizeof(l) - n, "%s\"%s\"", i ? "," : "", versionsPacks[i]);
    snprintf(l + n, sizeof(l) - n, "]"); encoder(l, e, sizeof(e));
    snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/version?include_changelog=false&game_versions=%s", projet, e);
    if((j = jsonLire(texteWeb(u))) == NULL || j->type != '[' || j->fils != NULL) return j;
    jsonLiberer(j); snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/version?include_changelog=false", projet);
    return jsonLire(texteWeb(u));
}
int packsChercher(const char *texte, int tri, const char *categorie, int debut, Ligne *l, int max) {
    char k[80], facettes[500];
    facetteCategorie(k, sizeof(k), categorie);
    snprintf(facettes, sizeof(facettes), "[[\"project_type:modpack\"],[\"categories:forge\",\"categories:legacy-fabric\",\"categories:fabric\",\"categories:neoforge\",\"categories:quilt\"]%s]", k);
    return resultats(texte, facettes, tri, debut, l, max);
}
int packInstaller(const char *projet, const char *titre, char *id, int max) {
    char f[1600], nom[400], mc[32], uid[64] = "", ver[64] = "", vid[24], *t = NULL, *c;
    Json *j = NULL, *k, *v, *x = NULL;
    Zip z;
    long n;
    int rc = -1, r, creee = 0;
    avance.arret = 0; avance.erreur[0] = 0; etape("Recherche du modpack");
    if(strlen(projet) > 31 || !nomSur(projet) || strchr(projet, '/')) return erreur("modpack refuse");
    if((j = packVersions(projet)) == NULL) return -1;
    v = choisirPack(j);
    snprintf(vid, sizeof(vid), "%s", jsonTexte(v, "id"));
    for(k = jsonCle(v, "files"), k = k ? k->fils : NULL; k != NULL && strstr(jsonTexte(k, "filename"), ".mrpack") == NULL; k = k->suiv) ;
    if(k == NULL) { erreur("ce modpack n'a pas de fichier pour nos versions"); goto fin; }
    snprintf(f, sizeof(f), "%s/meta/modpack.mrpack", racine); unlink(f);
    tache(jsonTexte(k, "url"), f, jsonTexte(jsonCle(k, "hashes"), "sha1"), atol(jsonTexte(k, "size")));
    if(lancerTaches("Modpack") != 0) goto fin;
    n = tailleDe(f); t = lire(f); unlink(f);
    if(t == NULL || zipOuvrir(&z, t, n) != 0) { erreur("modpack illisible"); goto fin; }
    while((r = zipSuivante(&z, nom, sizeof(nom), &c, &n, "modrinth.index.json")) > 0 && c == NULL) ;
    if(r <= 0 || (x = jsonLire(c)) == NULL) { erreur("modpack sans liste"); goto fin; }
    k = jsonCle(x, "dependencies"); snprintf(mc, sizeof(mc), "%s", jsonTexte(k, "minecraft"));
    if(*jsonTexte(k, "forge")) { snprintf(uid, sizeof(uid), "net.minecraftforge"); snprintf(ver, sizeof(ver), "%s", jsonTexte(k, "forge")); ver[strcspn(ver, "-")] = 0; }
    else if(*jsonTexte(k, "neoforge")) { snprintf(uid, sizeof(uid), "net.neoforged"); snprintf(ver, sizeof(ver), "%s", jsonTexte(k, "neoforge")); }
    else if(*jsonTexte(k, "fabric-loader") || *jsonTexte(k, "legacy-fabric-loader")) { snprintf(uid, sizeof(uid), FABRIC); snprintf(ver, sizeof(ver), "%s", *jsonTexte(k, "fabric-loader") ? jsonTexte(k, "fabric-loader") : jsonTexte(k, "legacy-fabric-loader")); }
    else if(*jsonTexte(k, "quilt-loader")) { snprintf(uid, sizeof(uid), "org.quiltmc.quilt-loader"); snprintf(ver, sizeof(ver), "%s", jsonTexte(k, "quilt-loader")); }
    else if(k != NULL) for(v = k->fils; v != NULL; v = v->suiv) if(v->cle && strcmp(v->cle, "minecraft") != 0) { erreur("chargeur non pris en charge : %s", v->cle); goto fin; }
    if(!packPermis(mc)) { erreur("ce modpack demande Minecraft %s", mc); goto fin; }
    if(instanceCreer(titre, mc, uid, ver, id, max) != 0) goto fin;
    creee = 1;
    for(k = jsonCle(x, "files"), k = k ? k->fils : NULL; k != NULL; k = k->suiv) {
        const char *chemin = jsonTexte(k, "path");
        Json *d = jsonCle(k, "downloads");
        if(strcmp(jsonTexte(jsonCle(k, "env"), "client"), "unsupported") == 0) continue;
        for(d = d ? d->fils : NULL; d != NULL && (d->txt == NULL || !hotePermis(d->txt)); d = d->suiv) ;
        if(!nomSur(chemin) || d == NULL) { erreur("fichier refuse dans le modpack : %s", chemin); goto fin; }
        snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/%s", racine, id, chemin);
        tache(d->txt, f, jsonTexte(jsonCle(k, "hashes"), "sha1"), atol(jsonTexte(k, "fileSize")));
    }
    if(lancerTaches("Mods du modpack") != 0) goto fin;
    etape("Reglages du modpack"); zipOuvrir(&z, t, z.n);
    while((r = zipSuivante(&z, nom, sizeof(nom), &c, &n, NULL)) > 0) {
        const char *p = strncmp(nom, "overrides/", 10) == 0 ? nom + 10 : strncmp(nom, "client-overrides/", 17) == 0 ? nom + 17 : NULL;
        if(c != NULL && p != NULL && (nomSur(p) || (*p == '.' && p[1] != '.' && nomSur(p + 1)))) { snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/%s", racine, id, p); if(ecrireBrut(f, c, n) != 0) r = -2; }
        free(c);
        if(r < 0) break;
    }
    if(r == -1) erreur("modpack abime");
    else if(r == 0) { snprintf(f, sizeof(f), "%s/instances/%s/langue_jeu", racine, id); unlink(f); langueJeu(id, mc);      /* le pack a posé son options.txt */ partageNoterPack(racine, id, projet, vid); }
    rc = r;
fin:
    while(ntaches > 0) { ntaches--; free(taches[ntaches].url); free(taches[ntaches].vers); }
    if(rc != 0 && creee) {      /* sans tous ses mods elle ne marcherait pas, et un nouvel essai en crée une autre */
        char e[sizeof(avance.erreur)];
        memcpy(e, avance.erreur, sizeof(e)); instanceSupprimer(id); memcpy(avance.erreur, e, sizeof(e)); id[0] = 0;
    }
    free(t); jsonLiberer(j); jsonLiberer(x);
    return rc;
}
/* ---- la fiche d'un mod ou d'un modpack ---- */
static void ajouterMot(char *o, int max, const char *sep, const char *mot) {
    size_t n = strlen(o);
    if(n + strlen(mot) + strlen(sep) < (size_t)max) snprintf(o + n, max - n, "%s%s", n ? sep : "", mot);
}
static void dateDe(char *o, const char *iso) {          /* 2026-12-08T... -> 08/12/2026 */
    o[0] = 0;
    if(strlen(iso) >= 10 && iso[4] == '-' && iso[7] == '-') snprintf(o, 11, "%.2s/%.2s/%.4s", iso + 8, iso + 5, iso);
}
/* Les versions finales seulement, regroupées : « 1.16, 1.17, 1.18, 26.1 ». */
static void versionsGroupees(Json *t, char *o, int max) {
    char vus[64][12], m[12];
    Json *v;
    int n = 0, i, k;
    for(v = t ? t->fils : NULL; v != NULL; v = v->suiv) {
        const char *s = v->txt ? v->txt : "";
        if(!*s || strspn(s, "0123456789.") != strlen(s)) continue;
        k = strcspn(s, "."); if(s[k]) k += 1 + strcspn(s + k + 1, ".");
        snprintf(m, sizeof(m), "%.*s", k, s);
        for(i = 0; i < n && strcmp(vus[i], m) != 0; i++) ;
        if(i == n && n < 64) strcpy(vus[n++], m);
    }
    o[0] = 0;
    for(i = 0; i < n; i++) {
        if((int)(strlen(o) + strlen(vus[i]) + strlen(vus[n - 1]) + 12) >= max && i < n - 1) { ajouterMot(o, max, " ... ", vus[n - 1]); break; }
        ajouterMot(o, max, ", ", vus[i]);
    }
}
static const char *nomChargeur(const char *c) {
    static const char *const t[][2] = { { "forge", "Forge" }, { "neoforge", "NeoForge" }, { "fabric", "Fabric" }, { "quilt", "Quilt" }, { "legacy-fabric", "Legacy Fabric" }, { "liteloader", "LiteLoader" } };
    int i;
    for(i = 0; i < 6; i++) if(strcmp(t[i][0], c) == 0) return t[i][1];
    return NULL;
}
static const char *coteDe(const char *client, const char *serveur) {
    int c = strcmp(client, "unsupported") != 0, s = strcmp(serveur, "unsupported") != 0;
    if(strcmp(client, "required") == 0 && strcmp(serveur, "required") == 0) return _T("Client et serveur");
    if(c && (!s || (strcmp(client, "required") == 0 && strcmp(serveur, "optional") == 0))) return !s ? _T("Client seulement") : _T("Client (serveur facultatif)");
    if(s && (!c || strcmp(serveur, "required") == 0)) return !c ? _T("Serveur seulement") : _T("Serveur (client facultatif)");
    return _T("Client ou serveur");
}
/* Ce qu'on sait poser problème, et seulement cela : Sodium et Embeddium demandent OpenGL 4.5 (docs/recherche_ps4/moteurs_graphiques.md). */
#define SODIUM "AANobbMI"
#define EMBEDDIUM "sk9rgfiA"
static void alerte(Fiche *f, Json *deps) {
    const char *qui = strcmp(f->projet, SODIUM) == 0 ? "Sodium" : strcmp(f->projet, EMBEDDIUM) == 0 ? "Embeddium" : NULL;
    int lui = qui != NULL;
    Json *d;
    for(d = deps ? deps->fils : NULL; d != NULL && qui == NULL; d = d->suiv) {
        const char *p = jsonTexte(d, "project_id"), *t = jsonTexte(d, "dependency_type"), *n = jsonTexte(d, "file_name");
        if(strcmp(t, "required") != 0 && !(f->pack && strcmp(t, "embedded") == 0)) continue;
        if(strcmp(p, SODIUM) == 0 || strncmp(n, "sodium-", 7) == 0) qui = "Sodium"; else if(strcmp(p, EMBEDDIUM) == 0 || strncmp(n, "embeddium-", 10) == 0) qui = "Embeddium";
    }
    if(qui == NULL) return;
    if(lui) snprintf(f->alerte, sizeof(f->alerte), _T("%s demande OpenGL 4.5 : problème connu sur PS4."), qui);
    else snprintf(f->alerte, sizeof(f->alerte), _T("%s %s, qui demande OpenGL 4.5 : problème connu sur PS4."), f->pack ? _T("Contient") : _T("Demande"), qui);
}
/* La version la plus récente, stable si possible. */
/* Modpack : la dernière version stable dont un Minecraft peut démarrer ici ; à défaut, la dernière tout court. */
static Json *choisirPack(Json *j) {
    Json *v, *g, *repli = NULL;
    for(v = j && j->type == '[' ? j->fils : NULL; v != NULL; v = v->suiv) {
        for(g = jsonCle(v, "game_versions"), g = g ? g->fils : NULL; g != NULL && (g->txt == NULL || mcImpossible(g->txt)); g = g->suiv) ;
        if(g == NULL) continue;
        if(strcmp(jsonTexte(v, "version_type"), "release") == 0) return v;
        if(repli == NULL) repli = v;
    }
    return repli != NULL ? repli : j && j->type == '[' ? j->fils : NULL;
}
static Json *choisirVersion(Json *j) {
    Json *v;
    for(v = j && j->type == '[' ? j->fils : NULL; v != NULL && strcmp(jsonTexte(v, "version_type"), "release") != 0; v = v->suiv) ;
    return v != NULL ? v : j && j->type == '[' ? j->fils : NULL;
}
void ficheLiberer(Fiche *f) { free(f->texte); f->texte = NULL; }
static int ficheDe(const char *instance, int quoi, const char *projet, const char *auteur, Fiche *f) {
    char u[1400], a[600], e[900], mc[32] = "", ids[DEPS_MAX][24];
    const char *c = NULL, *corps;
    Json *j, *t, *v = NULL, *vs, *k, *d;
    int i;
    memset(f, 0, sizeof(*f));
    avance.erreur[0] = 0;
    if(!identifiantSur(projet)) return erreur("projet refuse");
    f->pack = instance == NULL;
    if(instance != NULL && (c = contenuCadre(instance, quoi, mc)) == NULL) return -1;
    snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s", projet);
    if((j = jsonLire(texteWeb(u))) == NULL) return -1;
    snprintf(f->projet, sizeof(f->projet), "%s", identifiantSur(jsonTexte(j, "id")) ? jsonTexte(j, "id") : projet);
    snprintf(f->titre, sizeof(f->titre), "%s", jsonTexte(j, "title")); snprintf(f->resume, sizeof(f->resume), "%s", jsonTexte(j, "description"));
    snprintf(f->icone, sizeof(f->icone), "%s", jsonTexte(j, "icon_url")); snprintf(f->auteur, sizeof(f->auteur), "%s", auteur ? auteur : "");
    f->telechargements = atol(jsonTexte(j, "downloads")); f->abonnes = atol(jsonTexte(j, "followers"));
    dateDe(f->creee, jsonTexte(j, "published")); dateDe(f->maj, jsonTexte(j, "updated"));
    for(t = jsonCle(j, "categories"), t = t ? t->fils : NULL; t != NULL; t = t->suiv) if(t->txt && !nomChargeur(t->txt)) ajouterMot(f->categories, sizeof(f->categories), ", ", t->txt);
    for(t = jsonCle(j, "loaders"), t = t ? t->fils : NULL; t != NULL; t = t->suiv) if(t->txt && nomChargeur(t->txt)) ajouterMot(f->chargeurs, sizeof(f->chargeurs), ", ", nomChargeur(t->txt));
    versionsGroupees(jsonCle(j, "game_versions"), f->minecraft, sizeof(f->minecraft));
    t = jsonCle(j, "license");
    snprintf(f->licence, sizeof(f->licence), "%s", strncmp(jsonTexte(t, "id"), "LicenseRef-", 11) == 0 ? jsonTexte(t, "id") + 11 : jsonTexte(t, "id"));
    if(strcmp(f->licence, "All-Rights-Reserved") == 0) snprintf(f->licence, sizeof(f->licence), "%s", _T("Tous droits réservés"));
    snprintf(f->cote, sizeof(f->cote), "%s", coteDe(jsonTexte(j, "client_side"), jsonTexte(j, "server_side")));
    for(t = jsonCle(j, "gallery"), t = t ? t->fils : NULL; t != NULL; t = t->suiv) {
        Vue w;
        int mise = jsonTexte(t, "featured")[0] == 't';
        memset(&w, 0, sizeof(w));
        snprintf(w.url, sizeof(w.url), "%s", jsonTexte(t, "url")); snprintf(w.brute, sizeof(w.brute), "%s", jsonTexte(t, "raw_url"));
        snprintf(w.titre, sizeof(w.titre), "%s", jsonTexte(t, "title")); texteNettoyer(w.titre);
        if(!w.url[0]) continue;
        if(mise) snprintf(f->entete, sizeof(f->entete), "%s", w.url);
        if(f->nvues < VUES_MAX) f->vues[f->nvues++] = w;
    }
    if(!f->entete[0] && f->nvues) snprintf(f->entete, sizeof(f->entete), "%s", f->vues[0].url);
    corps = jsonTexte(j, "body");
    f->texte = texteReduire(corps, 24000);
    texteNettoyer(f->titre); texteNettoyer(f->resume);
    jsonLiberer(j);
    if(!f->auteur[0]) {
        snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/members", f->projet);
        if((j = jsonLire(texteWeb(u))) != NULL) {
            for(t = j->type == '[' ? j->fils : NULL; t != NULL && strcmp(jsonTexte(t, "role"), "Owner") != 0; t = t->suiv) ;
            if(t != NULL) snprintf(f->auteur, sizeof(f->auteur), "%s", jsonTexte(jsonCle(t, "user"), "username"));
            texteNettoyer(f->auteur); jsonLiberer(j);
        }
    }
    /* la version qui irait dans l'instance (ou, pour un modpack, celle que l'installation prendrait) */
    if(instance != NULL) {
        snprintf(a, sizeof(a), "[%s]", chargeursDe(quoi, c)); encoder(a, e, sizeof(e));
        snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/version?include_changelog=false&game_versions=%%5B%%22%s%%22%%5D&loaders=%s", f->projet, mc, e);
    }
    if((vs = instance != NULL ? jsonLire(texteWeb(u)) : packVersions(f->projet)) == NULL) f->compatible = -1;
    if((v = f->pack ? choisirPack(vs) : choisirVersion(vs)) != NULL) {
        f->compatible = 1;
        snprintf(f->version, sizeof(f->version), "%s", jsonTexte(v, "version_number")); dateDe(f->date, jsonTexte(v, "date_published"));
        for(k = jsonCle(v, "files"), k = k ? k->fils : NULL, d = k; k != NULL; k = k->suiv) if(jsonTexte(k, "primary")[0] == 't') { d = k; break; }
        if(d != NULL) { snprintf(f->fichier, sizeof(f->fichier), "%s", jsonTexte(d, "filename")); f->taille = atol(jsonTexte(d, "size")); }
        texteNettoyer(f->version); texteNettoyer(f->fichier);
        snprintf(f->vid, sizeof(f->vid), "%s", jsonTexte(v, "id"));
        for(k = jsonCle(v, "game_versions"), k = k ? k->fils : NULL; k != NULL && (k->txt == NULL || (f->pack && mcImpossible(k->txt))); k = k->suiv) ;
        if(k != NULL) snprintf(f->vmc, sizeof(f->vmc), "%s", k->txt);
        for(k = jsonCle(v, "loaders"), k = k ? k->fils : NULL; k != NULL && (k->txt == NULL || !nomChargeur(k->txt)); k = k->suiv) ;
        if(k != NULL) snprintf(f->vch, sizeof(f->vch), "%s", k->txt);
        if(!f->pack && quoi == CONTENU_MODS) for(d = jsonCle(v, "dependencies"), d = d ? d->fils : NULL; d != NULL && f->ndeps < DEPS_MAX; d = d->suiv)
            if(strcmp(jsonTexte(d, "dependency_type"), "required") == 0 && identifiantSur(jsonTexte(d, "project_id"))) snprintf(ids[f->ndeps++], 24, "%s", jsonTexte(d, "project_id"));
        if(quoi == CONTENU_MODS) alerte(f, jsonCle(v, "dependencies"));
    } else if(quoi == CONTENU_MODS) alerte(f, NULL);
    jsonLiberer(vs);
    projetsDemander(ids, f->ndeps);
    if(instance != NULL) { contenuIdentifier(instance, quoi); f->installe = installeDans(instance, quoi, f->projet, f->installeFichier, sizeof(f->installeFichier)); }
    for(i = 0; i < f->ndeps; i++) {
        Projet *p = projetConnu(ids[i]);
        snprintf(f->depsProjet[i], 24, "%.23s", ids[i]);
        snprintf(f->deps[i], sizeof(f->deps[i]), "%s", p != NULL ? p->titre : f->depsProjet[i]);
        if(instance != NULL) f->depsInstalle[i] = installeDans(instance, CONTENU_MODS, ids[i], NULL, 0);
    }
    avance.erreur[0] = 0;
    return 0;
}
int ficheChercher(const char *instance, const char *projet, const char *auteur, Fiche *f) { return ficheDe(instance, CONTENU_MODS, projet, auteur, f); }
int ficheContenu(const char *id, int quoi, const char *projet, const char *auteur, Fiche *f) {
    return quoi >= 0 && quoi < CONTENU_NB ? ficheDe(id, quoi, projet, auteur, f) : -1;
}
#include "contenu.c"
int coeurInit(const char *dossier) {
    char f[300];
    snprintf(racine, sizeof(racine), "%s", dossier); compteInit(racine);
    snprintf(f, sizeof(f), "%s/instances/x", racine); dossiers(f);
    return httpsInit() == 0 ? 0 : erreur("chiffrement indisponible");
}
