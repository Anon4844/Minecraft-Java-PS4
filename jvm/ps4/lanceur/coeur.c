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
#include <sys/statvfs.h>
#include <unistd.h>
#include "empreinte.h"
#include <zlib.h>
#include "coeur.h"
#include "compte.h"
#include "fils_java.h"
#include "https.h"
#include "langues.h"
#include "reglages.h"
#include "partage.h"
#include "github.h"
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
typedef struct { char *url, *vers; char sha1[41]; long taille; int borne; } Tache;      /* borne : pas un octet de plus que taille */
static volatile int coupures, fautes;       /* échecs du réseau (on pourra reprendre) ; les autres */
static Tache *taches; static int ntaches, captaches, suivante;

static int tache(const char *url, const char *vers, const char *sha1, long taille) {
    int i;
    for(i = 0; i < ntaches; i++) if(strcmp(taches[i].vers, vers) == 0) return 0;
    if(ntaches == captaches) {
        Tache *t = realloc(taches, sizeof(Tache) * (captaches = captaches * 2 + 256));
        if(t == NULL) return -1;
        taches = t;
    }
    taches[ntaches].url = strdup(url); taches[ntaches].vers = strdup(vers); taches[ntaches].taille = taille; taches[ntaches].borne = 0;
    snprintf(taches[ntaches].sha1, 41, "%s", sha1);
    ntaches++;
    return 0;
}
/* deja : octets d'un essai précédent, dont on demande la suite ; f n'est ouvert qu'à la première réponse utile. */
typedef struct { const char *nom; Connexion *c; FILE *f; Sha1 sha; long n, deja; int disque; long borne; int trop; } Ecoute;
static int preparerFichier(Ecoute *e) {
    if(httpsCode(e->c) == 206 && e->deja > 0) { e->f = fopen(e->nom, "ab"); __sync_fetch_and_add(&avance.octets, e->deja); e->n = e->deja; }
    else { e->f = fopen(e->nom, "wb"); sha1Debut(&e->sha); e->deja = 0; }       /* le serveur renvoie tout */
    return e->disque = e->f == NULL;
}
long long coupureEssai = -1;
static int recevoirFichier(void *q, const void *d, int n) {
    static long long recus;
    Ecoute *e = q;
    if(avance.arret) return 1;
    if(coupureEssai >= 0 && __sync_add_and_fetch(&recus, n) > coupureEssai) return 1;      /* essais sur PC : le réseau tombe après tant d'octets */
    if(httpsCode(e->c) != 200 && httpsCode(e->c) != 206) return 0;      /* page d'erreur : pas dans le fichier */
    if(e->f == NULL && preparerFichier(e) != 0) return 1;
    if(e->borne > 0 && n > e->borne - e->n) return e->trop = 1;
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
        /* La somme fait foi : des modpacks annoncent une taille fausse. La taille annoncée reste la limite de ce qu'on écrit,
         * large quand il y a une somme, stricte sans. */
        if(t->borne) e.borne = attendu[0] && t->taille > 0 ? t->taille * 2 + (16 << 20) : t->taille;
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
        if(e.disque) { __sync_fetch_and_sub(&avance.octets, e.n); __sync_fetch_and_add(&fautes, 1); return erreur("ecriture impossible : %s", t->vers); }       /* le morceau reste */
        if(e.trop) { __sync_fetch_and_sub(&avance.octets, e.n); unlink(p); code = -10; break; }
        ok = !e.disque && (code == 200 || code == 206) && tailleDe(p) == e.n;
        if(ok && ((attendu[0] && strcmp(attendu, hex) != 0) || (!attendu[0] && t->borne && t->taille > 0 && e.n != t->taille))) { ok = 0; code = -10; }
        if(ok && rename(p, t->vers) == 0) return 0;
        __sync_fetch_and_sub(&avance.octets, e.n);
        if(!sur || code == -10 || code == 416) unlink(p);
        if(code == 404) break;
        if(e.n > avant + 65536) essai = -1;         /* la connexion coupe mais avance : on insiste */
        avant = e.n;
        usleep(300000 << (essai < 0 ? 0 : essai));
    }
    if(!sur || code == 404) unlink(p);              /* sinon le morceau attend la prochaine fois */
    __sync_fetch_and_add(code == -10 || (code >= 300 && code < 500 && code != 408 && code != 416 && code != 429) ? &fautes : &coupures, 1);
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
/* Écran partagé : les versions dont Partage.java connaît les noms. Le choix est gardé dans l'instance, fichier « deux » (1 ou 0) ; sans choix, celui des
 * paramètres vaut pour toutes (fichier « deux_defaut »), non à l'installation. ch : chargeur, nom ou identifiant, vide sans mods. */
int duoPossible(const char *mc, const char *ch) {
    static const char *const v[] = { "1.7.10", "1.8.9", "1.9.4", "1.10.2", "1.12.2" };
    int i;
    for(i = 0; i < 5 && strcmp(mc, v[i]); i++) ;
    /* 1.13 à 1.21.1 : ps4.Duo3 reconnaît le jeu à sa forme, avec notre OpenGL seulement (Mesa n'a qu'une image). Quilt n'accepte pas deux jeux dans la
     * même machine Java ; Forge et NeoForge sont éprouvés depuis la 1.14.4. */
    if(comparer(mc, "1.13") >= 0 && comparer(mc, "1.21.2") < 0) {
        if(*ch == 0) return 1;
        if(comparer(mc, "1.14") < 0) return 0;
        return strncmp(ch, "Fabric", 6) == 0 || strcmp(ch, FABRIC) == 0 || strncmp(ch, "Forge", 5) == 0 || strcmp(ch, "net.minecraftforge") == 0 || strncmp(ch, "NeoForge", 8) == 0 || strcmp(ch, "net.neoforged") == 0;
    }
    return i < 5 && (*ch == 0 || strncmp(ch, "Forge", 5) == 0 || strcmp(ch, "net.minecraftforge") == 0);
}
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
#define INACHEVEE "installation.txt"      /* tant qu'il est là, il manque des fichiers : l'instance ne démarre pas */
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
        snprintf(d, sizeof(d), "%s/instances/%s/" INACHEVEE, racine, e->d_name);
        if(tailleDe(d) >= 0) l[n].installe = 2;
        n++;
    }
    closedir(o);
    return n;
}
/* Le jeu suit la langue du launcher : posée au premier lancement, puis chaque fois que celle du launcher change (fichier
 * « langue_jeu », la dernière posée). Entre les deux, la langue choisie dans le jeu est gardée. */
/* Réglages d'origine d'un modpack (touches, packs de textures) : YOSBR, Configured Defaults et Default Options ne les posent que si options.txt n'existe pas,
 * or nous l'écrivons avant le premier lancement. On part donc du leur, une seule fois, et jamais si le jeu a déjà tourné (il écrit alors toutes ses touches). */
static void reglagesDuPack(const char *id) {
    static const char *const sources[] = { "config/yosbr/options.txt", "configureddefaults/options.txt", "config/defaultoptions/options.txt" };
    char d[600], f[760], marque[760], *la, *t = NULL, *k, *o; const char *l; size_t n = 0, i;
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft", racine, id);
    snprintf(marque, sizeof(marque), "%s/.reglages_pack", d);
    if(tailleDe(marque) >= 0) return;
    for(i = 0; i < 3 && t == NULL; i++) { snprintf(f, sizeof(f), "%s/%s", d, sources[i]); if((t = lire(f)) != NULL && strlen(t) < 40) { free(t); t = NULL; } }
    snprintf(f, sizeof(f), "%s/config/defaultoptions/keybindings.txt", d); k = lire(f);
    if(t == NULL && k == NULL) return;        /* rien, ou pas encore installé */
    snprintf(f, sizeof(f), "%s/options.txt", d); la = lire(f);
    if((la != NULL && strstr(la, "key_key.attack:") != NULL) || (o = malloc((t ? strlen(t) : 0) + (k ? strlen(k) : 0) + 8)) == NULL) { ecrireFichier(marque, "0\n"); goto fin; }
    if(t) { char *c; for(c = t; *c; c++) if(*c != '\r') o[n++] = *c; if(n && o[n - 1] != '\n') o[n++] = '\n'; }
    o[n] = 0;
    for(l = k; l && *l; l += strcspn(l, "\r\n"), l += strspn(l, "\r\n")) {       /* « key_x:key.keyboard.y: » : la fin vide ou NONE veut dire sans Ctrl ni Maj */
        size_t m = strcspn(l, "\r\n"), c; char ligne[300];
        if(m >= sizeof(ligne) || strncmp(l, "key_", 4) != 0) continue;
        memcpy(ligne, l, m); ligne[m] = 0;
        if(m > 5 && strcmp(ligne + m - 5, ":NONE") == 0) ligne[m -= 5] = 0; else if(ligne[m - 1] == ':') ligne[--m] = 0;
        { char *q = strstr(ligne, ":key."); c = q ? (size_t)(q - ligne) + 1 : m; }
        { char cle[300]; char *q; snprintf(cle, sizeof(cle), "\n%.*s", (int)c, ligne); if((q = strstr(o, cle)) != NULL) { size_t j = strcspn(q + 1, "\n") + 1; memmove(q, q + j, strlen(q + j) + 1); n = strlen(o); } }      /* ce fichier l'emporte */
        memcpy(o + n, ligne, m); n += m; o[n++] = '\n'; o[n] = 0;
    }
    if(ecrireFichier(f, o) == 0) {
        ecrireFichier(marque, "1\n"); printf("launcher: reglages d'origine du modpack repris\n");
        snprintf(f, sizeof(f), "%s/.reglages_ps4", d); unlink(f); snprintf(f, sizeof(f), "%s/instances/%s/langue_jeu", racine, id); unlink(f);      /* langue et réglages de la console : à reposer dessus */
    }
    free(o);
fin:
    free(t); free(k); free(la);
}
static void langueJeu(const char *id, const char *mc) {
    reglagesDuPack(id);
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
static const char *inacheve;      /* à écrire avant tout le reste dans l'instance d'un modpack */
int instanceCreer(const char *nom, const char *mc, const char *uid, const char *version, char *id, int max) {
    char f[600], t[1200], b[48];
    int i, k;
    for(i = k = 0; nom[i] && k < 40; i++) if(isalnum((unsigned char)nom[i]) || strchr("-_ .", nom[i])) b[k++] = nom[i];
    while(k > 0 && (b[k - 1] == ' ' || b[k - 1] == '.')) k--;
    b[k] = 0;
    if(k == 0 || b[0] == '.') return erreur("nom d'instance vide");
    snprintf(id, max, "%s", b);
    for(i = 2; snprintf(f, sizeof(f), "%s/instances/%s", racine, id), tailleDe(f) >= 0; i++) snprintf(id, max, "%s %d", b, i);
    if(inacheve != NULL) { snprintf(f, sizeof(f), "%s/instances/%s/" INACHEVEE, racine, id); if(ecrireFichier(f, inacheve) != 0) return -1; }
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
typedef struct { Lib lib[160]; int nlib; char classe[160], jeu[1200], tweak[8][160]; int ntweak; char jvm[8][160]; int njvm; Json *index; Lib client; int java, ancien;       /* ancien : 1.0 à 1.5.2, sans classe principale au catalogue */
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
/* LWJGL, la manette et Twitch sont remplacés ou absents sur PS4 ; oshi a besoin de code natif. Les classes de JNA restent : des mods les emploient sans appel
 * natif (com.sun.jna.Platform), et un appel natif échoue proprement (UnsatisfiedLinkError, ps4/jna_ps4.c). Sodium exige un numéro
 * exact de LWJGL : le contrôle est retiré par l'option qu'il prévoit (issue2561), la nôtre a ce qu'il emploie (Completer33).
 * Veil ouvre ses outils de développeur (ImGui, natif) sauf si on les refuse. */
static int inutile(const char *cle) {
    static const char *const non[] = { "org.lwjgl.lwjgl:lwjgl:", "org.lwjgl.lwjgl:lwjgl-platform:", "net.java.jinput:", "net.java.jutils:", "tv.twitch:", "oshi-project:", "jline:", NULL };
    int i;
    if(strstr(cle, ":natives-") != NULL) return 1;
    for(i = 0; non[i]; i++) if(strncmp(cle, non[i], strlen(non[i])) == 0) return 1;
    return 0;
}
static int composant(Pack *p, const char *uid, const char *version) {
    char q[200], v2[64];
    Json *j, *r, *i;
    int k;
    for(k = 0; k < p->ncomp; k++) if(strcmp(p->uid[k], uid) == 0) return 0;
    if(strcmp(uid, "org.lwjgl3") == 0 && (strncmp(version, "3.1.", 4) == 0 || strcmp(version, "3.2.0") == 0 || strcmp(version, "3.2.1") == 0 || strncmp(version, "3.3.", 4) == 0 || strncmp(version, "3.4.", 4) == 0)) version = "3.2.2";      /* la seule pour laquelle nos liens natifs sont construits (3.1, Minecraft 1.13 : autres signatures) ; complétée par lwjgl3-glfw.jar */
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
    if((a = jsonCle(j, "+traits")) != NULL) for(a = a->fils; a != NULL; a = a->suiv) if(a->txt && strcmp(a->txt, "legacyLaunch") == 0) p->ancien = 1;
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
/* Jusqu'à 1.7.2, le jeu lit ses sons sous leurs vrais noms : dans son dossier resources/ (avant 1.6), ou dans
 * assets/virtual/ (1.6 à 1.7.2), qui devient alors le dossier rendu dans vrais. */
static int assetsNommes(Pack *p, const char *jeu, char *vrais, int max) {
    const char *id = jsonTexte(p->index, "id");
    char f[600], de[700], vers[900], *t;
    Json *j, *o;
    int versJeu, virtuel, rc = 0;
    snprintf(vrais, max, "%s/assets", racine);
    snprintf(f, sizeof(f), "%s/assets/indexes/%s.json", racine, id);
    if((t = lire(f)) == NULL || (j = jsonLire(t)) == NULL) return erreur("liste des ressources illisible");
    versJeu = jsonTexte(j, "map_to_resources")[0] == 't'; virtuel = jsonTexte(j, "virtual")[0] == 't';
    if(virtuel && !versJeu) snprintf(vrais, max, "%s/assets/virtual/%s", racine, id);
    for(o = versJeu || virtuel ? jsonCle(j, "objects") : NULL, o = o ? o->fils : NULL; o != NULL && rc == 0; o = o->suiv) {
        const char *h = jsonTexte(o, "hash");
        if(o->cle == NULL || !nomSur(o->cle) || strlen(h) != 40 || strspn(h, "0123456789abcdef") != 40) continue;
        snprintf(de, sizeof(de), "%s/assets/objects/%.2s/%s", racine, h, h);
        if(versJeu) snprintf(vers, sizeof(vers), "%s/resources/%s", jeu, o->cle); else snprintf(vers, sizeof(vers), "%s/%s", vrais, o->cle);
        if(tailleDe(vers) != tailleDe(de)) rc = copier(de, vers);
    }
    if(versJeu) snprintf(vrais, max, "%s/resources", jeu);
    jsonLiberer(j);
    return rc;
}
static void remplacer(char *t, int max, const char *de, const char *par) {
    char *s = strstr(t, de);
    int a = strlen(de), b = strlen(par);
    if(s == NULL || (int)strlen(t) + b - a >= max) return;
    memmove(s + b, s + a, strlen(s + a) + 1); memcpy(s, par, b);
}
/* Réglages du jeu adaptés à la console, posés une seule fois par instance : ensuite, les choix du joueur sont gardés.
 * D'origine : 120 images/s visées, graphismes détaillés, nuages et ombres. L'écran en montre 60. */
static void reglages(const char *jeu, const char *mc) {
    static const char *const r[][2] = { { "maxFps", "60" }, { "enableVsync", "true" }, { "renderDistance", "8" }, { "fancyGraphics", "false" }, { "ao", "1" },
        { "particles", "1" }, { "renderClouds", "false" }, { "entityShadows", "false" }, { "snooperEnabled", "false" }, { "pauseOnLostFocus", "false" } };
    enum { NB = sizeof(r) / sizeof(r[0]) };
    char f[760], marque[760], *t, *o, *l;
    int i, n = 0, simulation, grande = 0;
    snprintf(marque, sizeof(marque), "%s/.reglages_ps4", jeu); snprintf(f, sizeof(f), "%s/options.txt", jeu);
    t = lire(f);
    /* à partir de 1.18, le jeu prend 12 en distance de simulation et la partie solo n'y suit pas : 6, si rien n'est choisi */
    simulation = comparer(mc, "1.18") >= 0 && (t == NULL || (strncmp(t, "simulationDistance:", 19) != 0 && strstr(t, "\nsimulationDistance:") == NULL));
    /* des auteurs de modpacks livrent 16 : le jeu garde alors plus de mille morceaux de monde pour en montrer 8 de rayon. Ramené à 6, une seule fois. */
    if(comparer(mc, "1.18") >= 0 && !simulation) {
        char *q = strncmp(t, "simulationDistance:", 19) == 0 ? t : strstr(t, "\nsimulationDistance:") + 1, *m = lire(marque);
        grande = atoi(q + 19) > 8 && (m == NULL || m[0] == '1'); free(m);
        if(grande) { char *fin = q + strcspn(q, "\r\n"); memmove(q + 19 + 1, fin, strlen(fin) + 1); q[19] = '6'; printf("launcher: distance de simulation ramenée à 6\n"); }
    }
    if((tailleDe(marque) >= 0 && !simulation && !grande) || (o = malloc((t ? strlen(t) : 0) + 1024)) == NULL) { free(t); return; }
    if(tailleDe(marque) >= 0) {      /* le reste est déjà posé, et au joueur */
        if(grande) strcpy(o, t); else sprintf(o, "%s%ssimulationDistance:6\n", t ? t : "", t && *t && t[strlen(t) - 1] != '\n' ? "\n" : "");
        if(ecrireFichier(f, o) == 0) ecrireFichier(marque, "2\n");
        free(o); free(t);
        return;
    }
    for(l = t ? strtok(t, "\r\n") : NULL; l != NULL; l = strtok(NULL, "\r\n")) {
        for(i = 0; i < NB; i++) if(strncmp(l, r[i][0], strlen(r[i][0])) == 0 && l[strlen(r[i][0])] == ':') break;
        if(i == NB) n += sprintf(o + n, "%s\n", l);
    }
    for(i = 0; i < NB; i++) n += sprintf(o + n, "%s:%s\n", r[i][0], r[i][1]);
    if(simulation) n += sprintf(o + n, "simulationDistance:6\n");
    if(ecrireFichier(f, o) == 0) ecrireFichier(marque, "2\n");
    free(o); free(t);
}
/* De 1.20.5 à 1.21.1, le flou derrière les menus sort tout noir avec HalfBaked : éteint, le monde (ou le titre) se voit derrière, assombri. */
static void flouDesMenus(const char *jeu) {
    static const char cle[] = "menuBackgroundBlurriness:";
    char f[760], *t, *q, *fin, *o;
    snprintf(f, sizeof(f), "%s/options.txt", jeu);
    if((t = lire(f)) == NULL) return;
    for(q = t; q != NULL && strncmp(q, cle, sizeof(cle) - 1) != 0; q = (q = strchr(q, '\n')) ? q + 1 : NULL) ;
    if(q == NULL) { q = t + strlen(t); fin = q; } else { fin = q + strcspn(q, "\r\n"); if(strncmp(q + sizeof(cle) - 1, "0", 1) == 0) { free(t); return; } fin += strspn(fin, "\r\n"); }
    if((o = malloc(strlen(t) + 64)) != NULL) {
        sprintf(o, "%.*s%s%s0\n%s", (int)(q - t), t, q > t && q[-1] != '\n' ? "\n" : "", cle, fin);
        if(ecrireFichier(f, o) == 0) printf("launcher: flou des menus éteint\n");
        free(o);
    }
    free(t);
}
/* Des auteurs de modpacks livrent leurs shaders déjà allumés, prévus pour une carte graphique de PC : Zombie Invade tombait à 12 images/s et
 * Cobbleverse remplissait la mémoire. Éteints une seule fois par instance : le joueur les rallume dans le jeu s'il le veut. */
static void shadersEteints(const char *jeu) {
    static const char *const noms[] = { "iris", "oculus" };
    static const char cle[] = "enableShaders=";
    char f[760], marque[760], *t, *q, *fin, *o; int i, rate = 0;
    snprintf(marque, sizeof(marque), "%s/.shaders_ps4", jeu);
    if(tailleDe(marque) >= 0) return;
    for(i = 0; i < 2; i++) {
        snprintf(f, sizeof(f), "%s/config/%s.properties", jeu, noms[i]);
        if((t = lire(f)) == NULL) continue;
        for(q = t; q != NULL && strncmp(q, cle, sizeof(cle) - 1) != 0; q = (q = strchr(q, '\n')) ? q + 1 : NULL) ;
        if(q == NULL) q = fin = t + strlen(t); else { fin = q + strcspn(q, "\r\n"); fin += strspn(fin, "\r\n"); if(strncmp(q + sizeof(cle) - 1, "false", 5) == 0) { free(t); continue; } }
        if((o = malloc(strlen(t) + 64)) == NULL) { free(t); rate = 1; continue; }
        sprintf(o, "%.*s%s%sfalse\n%s", (int)(q - t), t, q > t && q[-1] != '\n' ? "\n" : "", cle, fin);
        if(ecrireFichier(f, o) == 0) printf("launcher: shaders éteints (%s)\n", noms[i]); else rate = 1;
        free(o); free(t);
    }
    if(!rate) ecrireFichier(marque, "1\n");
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
/* Ces mods appellent sans vérifier des fonctions d'OpenGL 3.3 à 4.x (échantillonneurs, calcul, dessin indirect), et notre OpenGL s'arrête
 * à la 3.2 : le jeu s'arrêtait au menu. Avec eux, Mesa (4.5) est pris d'office ; le choix du joueur, s'il en a fait un, l'emporte. */
static int modsPourMesa(const char *jeu) {
    static const char *const noms[] = { "iris", "oculus", "distanthorizons", "distant-horizons", "voxy", "veil", "flywheel", "create-1", "create-fabric", "create-forge", "create-neoforge", "vivecraft",
        "physicsmod", "physics-mod", "axiom-", "acceleratedrendering", "nvidium", "canvas-", "asyncparticles", "simpleclouds", "lodestone", NULL };
    char p[400], n[256]; DIR *d; struct dirent *e; int i, k, oui = 0;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return 0;
    while(!oui && (e = readdir(d)) != NULL) {
        size_t t = strlen(e->d_name);
        if(t < 5 || t >= sizeof(n) || strcmp(e->d_name + t - 4, ".jar") != 0) continue;
        for(i = 0; i <= (int)t; i++) n[i] = tolower((unsigned char)e->d_name[i]);
        for(k = 0; noms[k] && !oui; k++) if(strncmp(n, noms[k], strlen(noms[k])) == 0) { oui = 1; printf("launcher: %s, Mesa d'office\n", e->d_name); }
    }
    closedir(d);
    return oui;
}

/* Mods qui arrêtent le jeu sur PS4 : écartés, leurs fichiers restent en place. Plus aucun depuis que leurs bibliothèques Linux se chargent (ps4/linux) ;
 * la table reste pour le prochain : { début du fichier, identifiant, nom montré }. */
static const char *const sansPs4[][3] = { { "?", "?", "?" } };
#define INCOMPATIBLES ((int)(sizeof(sansPs4) / sizeof(sansPs4[0])))
/* Les mods de l'instance qui ne serviront pas sur PS4, éteints par nous ou par le joueur : leur nombre, et leurs noms séparés par des virgules.
 * Un modpack qui en perd un n'est pas « compatible » : le joueur est prévenu avant de jouer et le niveau s'arrête à Argent. */
int modsEteints(const char *id, char *noms, size_t max) {
    char p[700]; DIR *d; struct dirent *e; int k, n = 0, vu[16] = { 0 };
    if(max) noms[0] = 0;
    snprintf(p, sizeof(p), "%s/instances/%s/.minecraft/mods", racine, id);
    if((d = opendir(p)) == NULL) return 0;
    while((e = readdir(d)) != NULL) for(k = 0; k < INCOMPATIBLES; k++) {
        size_t t = strlen(e->d_name), l = strlen(noms);
        if(strncasecmp(e->d_name, sansPs4[k][0], strlen(sansPs4[k][0])) != 0) continue;
        if(!(t > 4 && strcmp(e->d_name + t - 4, ".jar") == 0) && !(t > 13 && strcmp(e->d_name + t - 13, ".jar.disabled") == 0)) continue;
        if(vu[k]++) break;
        snprintf(noms + l, max - l, "%s%s", l ? ", " : "", sansPs4[k][2]); n++;
        break;
    }
    closedir(d);
    return n;
}
/* Le joueur a vu la liste ; un mod de plus et on la lui remontre. */
static void eteintsFichier(const char *id, char *f, size_t n) { snprintf(f, n, "%s/instances/%s/mods_eteints_vus.txt", racine, id); }
int eteintsVus(const char *id, const char *noms) {
    char f[700], *t; int oui;
    eteintsFichier(id, f, sizeof(f)); t = lire(f); oui = t != NULL && strcmp(t, noms) == 0; free(t);
    return oui;
}
void eteintsMarquer(const char *id, const char *noms) { char f[700]; eteintsFichier(id, f, sizeof(f)); ecrireFichier(f, noms); }
static int modsEcartes(const char *jeu, int fabric, char *ids, size_t max) {
    char p[400]; DIR *d; struct dirent *e; int k, n = 0;
    ids[0] = 0; snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return 0;
    while((e = readdir(d)) != NULL) for(k = 0; k < INCOMPATIBLES; k++) {
        size_t t = strlen(e->d_name), l = strlen(ids);
        if(t < 5 || strcmp(e->d_name + t - 4, ".jar") != 0 || strncasecmp(e->d_name, sansPs4[k][0], strlen(sansPs4[k][0])) != 0) continue;
        if(!fabric) {       /* Forge n'a pas cette option : le mod est éteint, comme depuis la liste des mods */
            char a[800], b[820]; snprintf(a, sizeof(a), "%s/%s", p, e->d_name); snprintf(b, sizeof(b), "%s.disabled", a);
            if(tailleDe(b) < 0 && rename(a, b) == 0) printf("launcher: %s, mod éteint (bibliothèque Linux)\n", e->d_name);
            break;
        }
        snprintf(ids + l, max - l, "%s%s", l ? "," : "", sansPs4[k][1]); n++;
        printf("launcher: %s, mod écarté (bibliothèque Linux)\n", e->d_name);
    }
    closedir(d);
    return n;
}

/* ---- correctifs : les bibliothèques libres dont les mods faits pour Linux ont besoin (C++, et pour certains le dessin de texte et les agents de Java).
 * Le PKG complet les contient ; le léger les prend sur notre page GitHub, une fois, quand une instance en a besoin. La liste et leurs sommes sont dans
 * le programme : un fichier changé en route est refusé. */
#include "../linux/correctifs_liste.h"
#define CORRECTIFS "https://github.com/Anon4844/Minecraft-Java-PS4/releases/download/correctifs-1/"
char correctifsPaquet[200] = "/app0/linux";
static int modsCommencent(const char *jeu, const char *const *noms) {
    char p[600]; DIR *d; struct dirent *e; int k, n = 0;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return 0;
    while((e = readdir(d)) != NULL) { size_t t = strlen(e->d_name); if(t > 4 && strcmp(e->d_name + t - 4, ".jar") == 0) for(k = 0; noms[k] != NULL; k++) if(strncasecmp(e->d_name, noms[k], strlen(noms[k])) == 0) n++; }
    closedir(d);
    return n;
}
/* sous : dossier où tout est prêt. 0 : rien à faire ou tout est là ; -1 : téléchargement manqué. */
static int correctifsPoser(int java, int dessin, char *sous, size_t max) {
    char f[700], u[400], plat[80]; int i, n = 0, vus = 0;
    for(i = 0; i < (int)(sizeof(correctifs) / sizeof(*correctifs)); i++) {
        if(correctifs[i].java != 0 && !(dessin && (correctifs[i].java == 1 || correctifs[i].java == java))) continue;
        snprintf(f, sizeof(f), "%s/%s", correctifsPaquet, correctifs[i].nom); vus++;
        if(tailleDe(f) == correctifs[i].taille) n++;
    }
    snprintf(sous, max, "%s", correctifsPaquet);
    if(n == vus) return 0;
    snprintf(sous, max, "%s/linux", racine);
    for(i = 0; i < (int)(sizeof(correctifs) / sizeof(*correctifs)); i++) {
        char *q;
        if(correctifs[i].java != 0 && !(dessin && (correctifs[i].java == 1 || correctifs[i].java == java))) continue;
        snprintf(plat, sizeof(plat), "%s", correctifs[i].nom); if((q = strchr(plat, '/')) != NULL) *q = '-';
        snprintf(f, sizeof(f), "%s/%s", sous, correctifs[i].nom); snprintf(u, sizeof(u), CORRECTIFS "%s", plat);
        tache(u, f, correctifs[i].sha1, correctifs[i].taille);
    }
    return lancerTaches("Correctifs pour les mods");
}
/* L'ordre des polices de Java : une seule, pour tous les styles. */
static void policesDecrire(const char *sous, char *f, size_t max) {
    static const char *const fam[] = { "dialog", "sansserif", "serif", "monospaced", "dialoginput" }, *const sty[] = { "plain", "bold", "italic", "bolditalic" };
    char t[1800]; int i, k, n = snprintf(t, sizeof(t), "version=1\nsequence.allfonts=latin-1\n");
    for(i = 0; i < 5; i++) for(k = 0; k < 4; k++) n += snprintf(t + n, sizeof(t) - n, "%s.%s.latin-1=DejaVu Sans\n", fam[i], sty[k]);
    snprintf(t + n, sizeof(t) - n, "filename.DejaVu_Sans=%s/DejaVuSans.ttf\n", sous);
    snprintf(f, max, "%s/linux/fontconfig.properties", racine); dossiers(f); ecrireFichier(f, t);
}

/* Avec Forge, ces mods avaient été éteints par l'Atelier faute de savoir charger leur bibliothèque : rallumés une fois. Le joueur peut les éteindre ensuite. */
static void modsRallumes(const char *jeu) {
    static const char *const noms[] = { "axiom-", "flashback-", "caxton-", "rsls-", "physics-mod-", "physicsmod-", "distanthorizons-", "modernui-", "mod-loading-screen-" };
    char p[600], marque[600]; DIR *d; struct dirent *e; unsigned k;
    snprintf(marque, sizeof(marque), "%s/.mods_linux_ps4", jeu);
    if(tailleDe(marque) >= 0) return;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return;
    while((e = readdir(d)) != NULL) for(k = 0; k < sizeof(noms) / sizeof(*noms); k++) {
        size_t t = strlen(e->d_name); char a[900], b[900];
        if(t < 14 || strcmp(e->d_name + t - 13, ".jar.disabled") != 0 || strncasecmp(e->d_name, noms[k], strlen(noms[k])) != 0) continue;
        snprintf(a, sizeof(a), "%s/%s", p, e->d_name); snprintf(b, sizeof(b), "%.*s", (int)strlen(a) - 9, a);
        if(tailleDe(b) < 0 && rename(a, b) == 0) printf("launcher: %s, mod rallumé\n", e->d_name);
        break;
    }
    closedir(d);
    ecrireFichier(marque, "1\n");
}

/* Language Reload pour NeoForge : sa recherche d'objets en plusieurs langues lit une table jamais remplie, et le monde se ferme à l'entrée
 * (« separateTranslations is null », Cobblemon NeoForge). On éteint cette recherche dans son réglage, le reste du mod sert toujours. */
static void languageReload(const char *jeu) {
    char p[600], t[4096]; DIR *d; struct dirent *e; FILE *f; char *q; size_t n = 0; int oui = 0;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return;
    while((e = readdir(d)) != NULL) { size_t l = strlen(e->d_name); if(strncmp(e->d_name, "languagereload-neoforge-", 24) == 0 && strcmp(e->d_name + l - 4, ".jar") == 0) oui = 1; }
    closedir(d);
    if(!oui) return;
    snprintf(p, sizeof(p), "%s/config", jeu); mkdir(p, 0777);
    snprintf(p, sizeof(p), "%s/config/languagereload-client.toml", jeu);
    if((f = fopen(p, "r")) != NULL) { n = fread(t, 1, sizeof(t) - 1, f); fclose(f); if(n == sizeof(t) - 1) return; }
    t[n] = 0;
    if((q = strstr(t, "multilingualItemSearch = true")) != NULL) { memmove(q + 30, q + 29, strlen(q + 29) + 1); memcpy(q + 25, "false", 5); }
    else if(strstr(t, "multilingualItemSearch") == NULL) snprintf(t + n, sizeof(t) - n, "%smultilingualItemSearch = false\n", n && t[n - 1] != '\n' ? "\n" : "");
    else return;
    if((f = fopen(p, "w")) != NULL) { fputs(t, f); fclose(f); printf("launcher: Language Reload, recherche en plusieurs langues éteinte\n"); }
}

/* Soft Imprints (traces de pas) recalcule la forme exacte de chaque créature à chaque pas : 42 % du temps du fil qui dessine, mesuré sur PS4
 * avec Cobblemon NeoForge. Son propre réglage fait la même chose avec un simple rectangle : les traces restent. */
static void touchesDesMods(const char *g, const char *langue);
static void tracesDePas(const char *jeu) {
    static const char *const ou[] = { "config/softimprints", "config/defaultoptions/extra/config/softimprints" };
    static const char avant[] = "imprint_model_contact = true";
    char p[600], *t, *q; DIR *d; struct dirent *e; FILE *f; long n; int i, oui = 0;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return;
    while((e = readdir(d)) != NULL) { size_t l = strlen(e->d_name); if(strncmp(e->d_name, "softimprints-", 13) == 0 && strcmp(e->d_name + l - 4, ".jar") == 0) oui = 1; }
    closedir(d);
    for(i = 0; oui && i < 2; i++) {
        snprintf(p, sizeof(p), "%s/%s/softimprints-client.toml", jeu, ou[i]);
        if((n = tailleDe(p)) <= 0 || n > 200000 || (t = malloc(n + 2)) == NULL) continue;
        if((f = fopen(p, "r")) == NULL) { free(t); continue; }
        n = fread(t, 1, n, f); fclose(f); t[n] = 0;
        if((q = strstr(t, avant)) != NULL && (f = fopen(p, "w")) != NULL) {
            fprintf(f, "%.*simprint_model_contact = false%s", (int)(q - t), t, q + strlen(avant)); fclose(f);
            printf("launcher: Soft Imprints, traces simplifiées\n");
        }
        free(t);
    }
}

/* Smooth Boot : des modpacks lui font ouvrir jusqu'à 15 fils de travail, pour un processeur de PC. La console en refuse un de plus vers 86 en tout. */
static void filsDeTravail(const char *jeu) {
    char p[600], t[4097], *q, *r; FILE *f; size_t n;
    snprintf(p, sizeof(p), "%s/config/smoothboot.json", jeu);
    if((f = fopen(p, "r")) == NULL) return;
    n = fread(t, 1, sizeof(t) - 1, f); fclose(f); t[n] = 0;
    if(n == sizeof(t) - 1 || (q = strstr(t, "\"threadCount\"")) == NULL || (q = strstr(q, "\"main\"")) == NULL || (q = strchr(q, ':')) == NULL) return;
    if(strtol(q + 1, &r, 10) <= 4 || r == q + 1 || (f = fopen(p, "w")) == NULL) return;
    fprintf(f, "%.*s: 3%s", (int)(q - t), t, r); fclose(f);
    printf("launcher: Smooth Boot, trois fils de travail\n");
}

/* Un gros modpack n'ouvre pas sa première partie avec 1536 Mo ; à 2048, il reste environ 700 Mo à la console pour les images. */
static int modsNombreux(const char *jeu) {
    char p[400], f[700]; DIR *d; struct dirent *e; int n = 0; long o = 0;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return 0;
    while((e = readdir(d)) != NULL) {
        size_t t = strlen(e->d_name);
        if(t < 5 || strcmp(e->d_name + t - 4, ".jar") != 0) continue;
        snprintf(f, sizeof(f), "%s/%s", p, e->d_name); n++; o += tailleDe(f);
    }
    closedir(d);
    return n >= 100 || o >= 150000000;
}
/* ModernFix sait ne charger les modèles des blocs qu'au moment de les montrer, mais le laisse éteint. Slimes Adventure (256 mods) gardait 1,9 Go
 * d'objets dans son monde, 1,3 Go ainsi. Allumé une seule fois par instance, et seulement si l'auteur ou le joueur n'a rien choisi. */
static void modelesAuBesoin(const char *jeu) {
    static const char cle[] = "mixin.perf.dynamic_resources=";
    char f[760], marque[760], *t, *q, *o;
    snprintf(marque, sizeof(marque), "%s/.modernfix_ps4", jeu);
    if(tailleDe(marque) >= 0) return;
    snprintf(f, sizeof(f), "%s/config", jeu); mkdir(f, 0777);
    snprintf(f, sizeof(f), "%s/config/modernfix-mixins.properties", jeu);
    t = lire(f);
    for(q = t; q != NULL && strncmp(q, cle, sizeof(cle) - 1) != 0; q = (q = strchr(q, '\n')) ? q + 1 : NULL) ;
    if(q == NULL) {
        if((o = malloc((t ? strlen(t) : 0) + 64)) == NULL) { free(t); return; }
        sprintf(o, "%s%s%strue\n", t ? t : "", t && *t && t[strlen(t) - 1] != '\n' ? "\n" : "", cle);
        if(ecrireFichier(f, o) != 0) { free(o); free(t); return; }
        free(o); printf("launcher: ModernFix, modèles chargés au besoin\n");
    }
    free(t); ecrireFichier(marque, "1\n");
}
/* C2ME ouvre un fil par dossier du monde (douze, gardés tant que le monde est ouvert) : avec 180 mods, la console refusait le suivant et le monde
 * d'Aged se fermait à l'entrée. Le jeu sait lire son monde avec ses propres fils, qui se partagent et s'arrêtent. Une seule fois par instance,
 * et seulement si rien n'a été choisi. */
static void c2meFils(const char *jeu) {
    char f[760], marque[760], *t, *q, *v, *o; DIR *d; struct dirent *e; int oui = 0;
    snprintf(marque, sizeof(marque), "%s/.c2me_ps4", jeu);
    if(tailleDe(marque) >= 0) return;
    snprintf(f, sizeof(f), "%s/mods", jeu);
    if((d = opendir(f)) == NULL) return;
    while((e = readdir(d)) != NULL) if(strncasecmp(e->d_name, "c2me-", 5) == 0 && strstr(e->d_name, ".jar") != NULL) oui = 1;
    closedir(d);
    if(!oui) return;
    snprintf(f, sizeof(f), "%s/config", jeu); mkdir(f, 0777); snprintf(f, sizeof(f), "%s/config/c2me.toml", jeu);
    t = lire(f);
    if(t == NULL || *t == 0) oui = ecrireFichier(f, "version = 3\n[ioSystem]\n\treplaceImpl = false\n") == 0;
    else if((q = strstr(t, "\n[ioSystem]")) != NULL && (v = strstr(q, "replaceImpl = \"default\"")) != NULL && (o = malloc(strlen(t) + 16)) != NULL) {
        q = strstr(q + 1, "\n["); oui = 0;
        if(q == NULL || v < q) { sprintf(o, "%.*sreplaceImpl = false%s", (int)(v - t), t, v + 23); oui = ecrireFichier(f, o) == 0; }
        free(o);
    } else oui = 0;
    free(t); if(oui) printf("launcher: C2ME, fils du monde partagés\n");
    ecrireFichier(marque, "1\n");
}
/* Un mod dont le fichier commence par ce nom est-il allumé ? */
/* Nombre de mods allumés. Au-delà de 200, les fils qui guettent les fichiers de réglages ne partent pas (point 10 de fils_java/construire.sh) :
   Homestead en ouvrait treize, et 85 fils avant même d'entrer dans un monde, la limite de la console. */
static int modsAllumes(const char *jeu) {
    char p[760]; DIR *d; struct dirent *e; int nb = 0; size_t t;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return 0;
    while((e = readdir(d)) != NULL) nb += (t = strlen(e->d_name)) > 4 && strcasecmp(e->d_name + t - 4, ".jar") == 0;
    closedir(d);
    return nb;
}
static int modAllume(const char *jeu, const char *debutNom) {
    char p[760]; DIR *d; struct dirent *e; int oui = 0; size_t t;
    snprintf(p, sizeof(p), "%s/mods", jeu);
    if((d = opendir(p)) == NULL) return 0;
    while(!oui && (e = readdir(d)) != NULL) oui = strncasecmp(e->d_name, debutNom, strlen(debutNom)) == 0 && (t = strlen(e->d_name)) > 4 && strcasecmp(e->d_name + t - 4, ".jar") == 0;
    closedir(d);
    return oui;
}
/* Distant Horizons : une trentaine de fils à lui seul, et les modpacks PC lui en donnent six de calcul. Ramené à deux (un seul : le lointain ne se fabrique plus ; trois : 85 fils ouverts, la console refuse le suivant), une fois par instance. */
/* Cozy Studios Core (Homestead) relit tous les jars du pack toutes les 5 s pour y chercher les mods FTB que le joueur aurait mis dans
   « Téléchargements ». Sur le disque de la console une relecture dure des minutes : les fils s'empilaient (19 au menu) jusqu'à la limite. */
static void rangementFtb(const char *jeu) {
    static const char cle[] = "\"enableAutoFtbMods\": true";
    char f[760], *t, *q;
    snprintf(f, sizeof(f), "%s/config/cozystudioscore/auto_ftb_mods.json", jeu);
    if((t = lire(f)) == NULL) return;
    if((q = strstr(t, cle)) != NULL) { size_t l = sizeof(cle) - 1; char *o = malloc(strlen(t) + 4); if(o != NULL) { sprintf(o, "%.*s\"enableAutoFtbMods\": false%s", (int)(q - t), t, q + l); ecrireFichier(f, o); free(o); } }
    free(t);
}
static void horizonsFils(const char *jeu) {
    static const char cle[] = "numberOfThreads = ";
    char f[760], marque[760], *t, *q, *o; int n;
    snprintf(marque, sizeof(marque), "%s/.horizons_ps4", jeu);
    if(tailleDe(marque) >= 0) return;
    snprintf(f, sizeof(f), "%s/config/DistantHorizons.toml", jeu);
    if((t = lire(f)) == NULL) return;             /* écrit par le mod à sa première ouverture : revu au lancement suivant */
    if((q = strstr(t, cle)) != NULL && (n = atoi(q + sizeof(cle) - 1)) > 2 && (o = malloc(strlen(t) + 4)) != NULL) {
        char *fin = q + sizeof(cle) - 1; while(*fin >= '0' && *fin <= '9') fin++;
        sprintf(o, "%.*s%s2%s", (int)(q - t), t, cle, fin);
        if(ecrireFichier(f, o) == 0) printf("launcher: Distant Horizons, %d fils de calcul ramenés à 2\n", n);
        free(o);
    }
    free(t); ecrireFichier(marque, "1\n");
}
static void forgeSommes(const char *installateur);
/* Le jeu reconstruit par ForgeWrapper est posé à côté de l'installateur. */
static int forgeConstruit(const char *installateur) {
    char f[900];
    const char *s = strstr(installateur, "-installer.jar");
    if(s == NULL) return 1;
    snprintf(f, sizeof(f), "%s/libraries/%.*s-client.jar", racine, (int)(s - installateur), installateur);
    return tailleDe(f) >= 0;
}
int instancePreparer(const char *id, const char *joueur, char *args, int max) {
    static char o[24000];
    static char jeton[6000];                 /* « 0 » : en solo */
    static char session[6100];
    char joueurId[33], compte[32];
    int enligne;
    char f[700], g[700], vrais[700], mc[32], uid[64], ver[64], *s;
    Pack *p = calloc(1, sizeof(Pack));
    Json *j = paquet(id), *c;
    int rc = -1, i, n, trois, forge13 = 0, coeur3, deux = 0;                        /* trois : LWJGL 3, Minecraft 1.13 et plus */
    if(p == NULL || j == NULL || !nomSur(id)) { free(p); jsonLiberer(j); return erreur("instance illisible : %s", id); }
    avance.arret = 0; avance.erreur[0] = 0; avance.faits = avance.total = 0; avance.premier = 0; etape("Catalogue");
    snprintf(f, sizeof(f), "%s/instances/%s/" INACHEVEE, racine, id);
    if(tailleDe(f) >= 0) { erreur("Installation inachevée : réinstallez ce modpack pour la terminer."); goto fin; }
    { char noms[200]; if((n = packManquants(id, noms, sizeof(noms))) > 0) { erreur("Fichiers absents de Modrinth : %d. Le jeu ne démarre pas sans eux : %s (liste : fichiers_manquants.txt)", n, noms); goto fin; } }
    if(compteManque()) { erreur("Connectez une fois un compte Microsoft qui possède Minecraft Java pour jouer."); goto fin; }
    decrire(j, mc, uid, ver);
    if(mcImpossible(mc)) { erreur("Minecraft %s demande des bibliothèques que ce launcher n'a pas encore : elle ne peut pas démarrer.", mc); goto fin; }
    p->java = 8;
    for(c = jsonCle(j, "components"), c = c ? c->fils : NULL; c != NULL; c = c->suiv)
        if(composant(p, jsonTexte(c, "uid"), jsonTexte(c, "version")) != 0) goto fin;
    for(i = 0; i < p->ncomp; i++) fondre(p, p->comp[i]);
    if(p->ancien && !p->classe[0]) snprintf(p->classe, sizeof(p->classe), "ps4.Ancien");      /* leur main() veut une fenêtre AWT */
    if(comparer(mc, "26.2") >= 0 && p->nlib < 160) {     /* 26.2 a les classes de Vulkan sous la main même en OpenGL ; la création échoue ensuite, et le jeu prend OpenGL */
        Lib *l = &p->lib[p->nlib++];
        memset(l, 0, sizeof(*l));
        int sdl = comparer(mc, "26.3") >= 0;
        maven(sdl ? "org.lwjgl:lwjgl-vulkan:3.4.3" : "org.lwjgl:lwjgl-vulkan:3.4.1", l);
        snprintf(l->url, sizeof(l->url), "https://libraries.minecraft.net/%s", l->chemin);
        strcpy(l->sha1, sdl ? "ffdaf1898192059f059d66f9fa37e3debcac10e0" : "d0601fdc38890755e5638048c14cc0f7b990964b"); l->taille = sdl ? 8866042 : 8356700;
    }
    if(!p->java) { erreur("Minecraft %s demande un Java plus recent que celui de la console", mc); goto fin; }
    if(p->client.url[0] == 0 || p->classe[0] == 0) { erreur("composants incomplets"); goto fin; }
    for(i = 0; i < p->nlib; i++) { snprintf(f, sizeof(f), "%s/libraries/%s", racine, p->lib[i].chemin); tache(p->lib[i].url, f, p->lib[i].sha1, p->lib[i].taille); }
    for(i = 0; i < p->nannexe; i++) { snprintf(f, sizeof(f), "%s/libraries/%s", racine, p->annexe[i].chemin); tache(p->annexe[i].url, f, p->annexe[i].sha1, p->annexe[i].taille); }
    snprintf(f, sizeof(f), "%s/libraries/%s", racine, p->client.chemin); tache(p->client.url, f, p->client.sha1, p->client.taille);
    if(lancerTaches("Minecraft et ses bibliotheques") != 0 || assets(p) != 0 || lancerTaches("Sons, langues et textures") != 0) goto fin;

    etape("Reglages PS4");
    snprintf(g, sizeof(g), "%s/instances/%s/.minecraft", racine, id);
    snprintf(f, sizeof(f), "%s/mods/x", g); dossiers(f);
    if(assetsNommes(p, g, vrais, sizeof(vrais)) != 0) goto fin;
    reglagesDuPack(id);
    reglages(g, mc);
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
    int memoire = reglagesLignes(racine, id, mc, p->java >= 17 && uid[0] && (modsNombreux(g) || modAllume(g, "distanthorizons")) ? 2304 : (p->java >= 17 && uid[0]) || deux ? 1536 : 1024, moteur, sizeof(moteur));      /* les choix du joueur, voir reglages.h */
    if(moteur[0] == 0 && p->java >= 17 && modsPourMesa(g)) snprintf(moteur, sizeof(moteur), "-Dps4.gl=mesa\n");
    if(trois && strstr(moteur, "mesa")) deux = 0;
    if(comparer(mc, "1.20.5") >= 0 && comparer(mc, "1.21.2") < 0 && strstr(moteur, "mesa") == NULL) flouDesMenus(g);
    n = snprintf(o, sizeof(o), "-Dps4.java=%d\n%s-Duser.dir=%s\n-Xms64m\n-Xmx%dm\n-Dsun.nio.MaxDirectMemorySize=268435456\n", p->java, moteur, g, memoire);
    /* Un gros modpack garde environ 1,5 Go d'objets durables : sans borne, les objets jeunes prenaient un tiers du tas et tout se nettoyait sans cesse. */
    if(p->java >= 17 && memoire >= 2048) n += snprintf(o + n, sizeof(o) - n, "-XX:MaxNewSize=%dm\n%s-XX:ActiveProcessorCount=4\n-XX:ParallelGCThreads=4\n", memoire / 6, modAllume(g, "distanthorizons") ? "" : "-XX:+UseStringDeduplication\n");      /* chaque fil compte : la console en refuse vers 85 */
    { char code[8]; langueMinecraft("1.20", code, sizeof(code)); n += snprintf(o + n, sizeof(o) - n, "-Dps4.langue=%s\n", code); }    /* les annonces du côté Java (écran partagé) */
    if(deux) n += snprintf(o + n, sizeof(o) - n, "-Dps4.duo.mc=%s\n%s", mc, trois && p->java >= 17 ? "--add-opens=java.base/jdk.internal.loader=ALL-UNNAMED\n" : "");
    for(i = 0; i < p->njvm; i++) n += snprintf(o + n, sizeof(o) - n, "%s\n", p->jvm[i]);
    languageReload(g);
    tracesDePas(g);
    { char code[12]; langueMinecraft("1.20", code, sizeof(code)); touchesDesMods(g, code); }
    horizonsFils(g);
    rangementFtb(g);
    filsDeTravail(g);
    if(p->java >= 17) shadersEteints(g);
    if(p->java >= 17 && modsNombreux(g)) modelesAuBesoin(g);
    if(p->java >= 17) c2meFils(g);
    modsRallumes(g);
    {   /* au plus près du besoin : les bibliothèques C++ dès qu'il y a des mods, le dessin de texte et les agents pour ceux qui les demandent */
        static const char *const besoin[] = { "axiom-", "flashback-", "caxton-", "physics-mod-", "physicsmod-", NULL }, *const texte[] = { "modernui-", "mod-loading-screen-", NULL };
        char sous[300], fc[400]; int dessin = p->java >= 17 && modsCommencent(g, texte), rate;
        if(uid[0] && (dessin || modsCommencent(g, (const char *const[]){ "", NULL }))) {
            rate = correctifsPoser(p->java, dessin, sous, sizeof(sous)) != 0;
            if(avance.arret) goto fin;
            if(rate && (dessin || modsCommencent(g, besoin))) { erreur("Correctifs introuvables pour les mods de cette instance : vérifiez le réseau, ou installez le PKG complet."); goto fin; }
            if(!rate && dessin) {
                policesDecrire(sous, fc, sizeof(fc));
                n += snprintf(o + n, sizeof(o) - n, "-Dps4.awt=1\n-Dsun.boot.library.path=/app0/jre%d/lib:%s/java%d\n-Dsun.awt.fontconfig=%s\n", p->java, sous, p->java, fc);
            }
        }
    }
    /* réserves de fils adaptées à la console, voir ps4/fils_java/construire.sh */
    { char f[500]; if(p->java >= 17 && filsJavaPoser(racine, p->java, f, sizeof(f)) == 0) n += snprintf(o + n, sizeof(o) - n, "--patch-module=java.base=%s\n%s", f, modsAllumes(g) >= 200 ? "-Dps4.guetteurs=non\n" : ""); }
    { char ids[160]; if(modsEcartes(g, strcmp(uid, FABRIC) == 0 || strcmp(uid, "org.quiltmc.quilt-loader") == 0, ids, sizeof(ids))) n += snprintf(o + n, sizeof(o) - n, "-Dfabric.debug.disableModIds=%s\n", ids); }
    for(i = 0; i < p->nannexe; i++) if(strcmp(p->annexe[i].cle, "net.minecraftforge:forge:installer") == 0 || strcmp(p->annexe[i].cle, "net.neoforged:forge:installer") == 0
            || strcmp(p->annexe[i].cle, "net.neoforged:neoforge:installer") == 0)      /* Forge moderne se construit au premier lancement */
        forge13 = 1, forgeSommes(p->annexe[i].chemin), avance.premier = !forgeConstruit(p->annexe[i].chemin),
        n += snprintf(o + n, sizeof(o) - n, "-Dfml.earlyprogresswindow=false\n-Dforgewrapper.librariesDir=%s/libraries\n-Dforgewrapper.installer=%s/libraries/%s\n-Dforgewrapper.minecraft=%s/libraries/%s\n", racine, racine, p->annexe[i].chemin, racine, p->client.chemin);
    n += snprintf(o + n, sizeof(o) - n, "%s-Djava.class.path=%s/ps4/ps4.jar%s%s%s%s%s%s", trois ? "-Dorg.lwjgl.system.allocator=system\n-Dsodium.checks.issue2561=false\n-Djna.nosys=false\n-Djna.nounpack=true\n-Dveil.disableImgui=true\n" : "", racine, trois ? "" : ":", trois ? "" : racine, trois ? "" : "/ps4/lwjgl-ps4.jar", p->java == 8 ? ":" : "", p->java == 8 ? racine : "", p->java == 8 ? "/ps4/zipfs.jar" : "");       /* zipfs : Fabric et 1.12 ouvrent les jars comme des dossiers */
    if(trois && p->java >= 25) n += snprintf(o + n, sizeof(o) - n, ":%s/ps4/lwjgl3-recent.jar", racine);
    if(trois) n += snprintf(o + n, sizeof(o) - n, ":%s/ps4/lwjgl3-glfw.jar", racine);
    if(forge13 && p->java == 8) n += snprintf(o + n, sizeof(o) - n, ":%s/ps4/nashorn.jar", racine);      /* les mods de Forge 1.13+ se modifient en JavaScript */
    snprintf(f, sizeof(f), "%s/ps4/lwjgl-3.2.2.jar", racine); coeur3 = tailleDe(f) > 0;      /* corrigé, voir ps4/java_lwjgl3/Retenir.java */
    for(i = 0; i < p->nlib && n < (int)sizeof(o) - 1500; i++)      /* deux jars pour un même paquet : refusé par les modules de Forge */
        if(coeur3 && strcmp(p->lib[i].chemin, "org/lwjgl/lwjgl/3.2.2/lwjgl-3.2.2.jar") == 0) n += snprintf(o + n, sizeof(o) - n, ":%s", f);
        else if(!(trois && p->java >= 17 && (strncmp(p->lib[i].cle, "org.lwjgl:lwjgl-glfw", 20) == 0 || strncmp(p->lib[i].cle, "org.lwjgl:lwjgl-opengl", 22) == 0))) n += snprintf(o + n, sizeof(o) - n, ":%s/libraries/%s", racine, p->lib[i].chemin);
    n += snprintf(o + n, sizeof(o) - n, ":%s/libraries/%s\n%s%s\n", racine, p->client.chemin,
                  deux ? trois ? "ps4.Duo3\n" : "ps4.Duo\n" : strcmp(mc, "1.8.9") == 0 && uid[0] == 0 ? "ps4.Depart\n" : "", p->classe);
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
        if(strcmp(s, "${auth_session}") == 0) { if(strcmp(jeton, "0") == 0) v = "-"; else { snprintf(session, sizeof(session), "token:%s:%s", jeton, joueurId); v = session; } }      /* avant 1.7 */
        if(strcmp(s, "${assets_root}") == 0) { snprintf(f, sizeof(f), "%s/assets", racine); v = f; }
        if(strcmp(s, "${game_assets}") == 0) v = vrais;
        n += snprintf(o + n, sizeof(o) - n, "%s\n", v);
    }
    n += snprintf(o + n, sizeof(o) - n, "--width\n1280\n--height\n720\n");
    if(comparer(mc, "26.2") >= 0) n += snprintf(o + n, sizeof(o) - n, "--graphicsBackend\nopengl\n");      /* Vulkan n'existe pas ici */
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
/* L'archive est lue dans son fichier, morceau par morceau : un modpack de 400 Mo ne tiendrait pas dans la mémoire de la console.
 * m : ou un petit jar rangé dans un autre, déjà en mémoire. */
#define ZIP_MEMOIRE (16L << 20)         /* la plus grosse entrée rendue en mémoire */
typedef struct { FILE *f; const unsigned char *m; long n, entree; int reste; } Zip;
typedef struct { long c, t, debut; int methode; } Entree;
static int zipLire(const Zip *z, long pos, void *o, long n) {
    if(pos < 0 || n < 0 || pos > z->n - n) return -1;
    if(z->m != NULL) { memcpy(o, z->m + pos, n); return 0; }
    return fseek(z->f, pos, SEEK_SET) == 0 && (long)fread(o, 1, n, z->f) == n ? 0 : -1;
}
static void zipFermer(Zip *z) { if(z->f != NULL) fclose(z->f); z->f = NULL; z->m = NULL; }
static int zipFin(Zip *z) {
    long n = z->n < 65600 ? z->n : 65600, i;
    unsigned char *d = n >= 22 ? malloc(n) : NULL;
    if(d != NULL && zipLire(z, z->n - n, d, n) == 0)
        for(i = n - 22; i >= 0; i--) if(L4(d + i) == 0x06054b50) { z->reste = L2(d + i + 10); z->entree = L4(d + i + 16); free(d); return 0; }
    free(d); zipFermer(z);
    return -1;
}
static int zipOuvrir(Zip *z, const char *chemin) {
    memset(z, 0, sizeof(*z));
    if((z->f = fopen(chemin, "rb")) == NULL) return -1;
    z->n = tailleDe(chemin);
    return zipFin(z);
}
static int zipMemoire(Zip *z, const char *t, long n) {
    memset(z, 0, sizeof(*z));
    z->m = (const unsigned char *)t; z->n = n;
    return zipFin(z);
}
/* L'entrée où est z : son nom, et où sont ses octets (si situer). *suite : la place de la suivante. */
static int zipEntree(const Zip *z, char *nom, int max, Entree *x, long *suite, int situer) {
    unsigned char e[46], l[30];
    long ln, k;
    if(zipLire(z, z->entree, e, 46) != 0 || L4(e) != 0x02014b50) return -1;
    x->methode = L2(e + 10); x->c = L4(e + 20); x->t = L4(e + 24); x->debut = L4(e + 42);
    ln = L2(e + 28); k = ln < max - 1 ? ln : max - 1;
    if(zipLire(z, z->entree + 46, nom, k) != 0) return -1;
    nom[k] = 0;
    *suite = z->entree + 46 + ln + L2(e + 30) + L2(e + 32);
    if(!situer) return 0;
    if(zipLire(z, x->debut, l, 30) != 0 || L4(l) != 0x04034b50) return -1;
    x->debut += 30 + L2(l + 26) + L2(l + 28);
    return x->debut <= z->n - x->c ? 0 : -1;
}
/* Décompresse l'entrée par morceaux, vers d (fichier) ou o (mémoire, x->t octets). Ni plus ni moins que la taille annoncée.
 * -1 : archive abîmée ; -2 : écriture impossible. */
static int zipVider(const Zip *z, const Entree *x, FILE *d, char *o) {
    enum { BLOC = 32768 };
    unsigned char *entree, *sortie;
    long lu = 0, fait = 0;
    int rc = 0, fin = Z_OK;
    z_stream s;
    if(x->methode != 8 && (x->methode != 0 || x->c != x->t)) return -1;
    if((entree = malloc(2 * BLOC)) == NULL) return -1;
    sortie = entree + BLOC;
    memset(&s, 0, sizeof(s));
    if(x->methode == 8 && inflateInit2(&s, -15) != Z_OK) { free(entree); return -1; }
    while(rc == 0 && fin != Z_STREAM_END) {
        const unsigned char *p = entree;
        long k;
        if(avance.arret && d != NULL) { rc = -2; break; }
        if(x->methode == 0 || s.avail_in == 0) {
            k = x->c - lu < BLOC ? x->c - lu : BLOC;
            if(zipLire(z, x->debut + lu, entree, k) != 0) { rc = -1; break; }
            lu += k; s.next_in = entree; s.avail_in = k;
        }
        if(x->methode == 0) { k = s.avail_in; s.avail_in = 0; if(lu == x->c) fin = Z_STREAM_END; }
        else {
            s.next_out = sortie; s.avail_out = BLOC;
            fin = inflate(&s, Z_NO_FLUSH);
            k = BLOC - s.avail_out; p = sortie;
            if((fin != Z_OK && fin != Z_STREAM_END) || (k == 0 && fin != Z_STREAM_END && lu == x->c && s.avail_in == 0)) { rc = -1; break; }
        }
        if(k > x->t - fait) rc = -1;
        else if(d == NULL) memcpy(o + fait, p, k);
        else if((long)fwrite(p, 1, k, d) != k) rc = -2;
        fait += k;
    }
    if(x->methode == 8) inflateEnd(&s);
    free(entree);
    return rc == 0 && fait != x->t ? -1 : rc;
}
/* Entrée suivante : son nom, et son contenu décompressé (à libérer). 0 : plus rien ; -1 : archive abîmée. */
static int zipSuivante(Zip *z, char *nom, int max, char **contenu, long *taille, const char *voulu) {
    Entree x;
    long suite;
    int veut;
    *contenu = NULL;
    if(z->reste-- <= 0) return 0;
    if(zipEntree(z, nom, max, &x, &suite, 0) != 0) return -1;
    *taille = x.t;
    veut = !(*nom && nom[strlen(nom) - 1] == '/') && (voulu == NULL || strcmp(voulu, nom) == 0);
    if(veut) {
        if(x.t > ZIP_MEMOIRE || zipEntree(z, nom, max, &x, &suite, 1) != 0 || (*contenu = malloc(x.t + 1)) == NULL) return -1;
        if(zipVider(z, &x, NULL, *contenu) != 0) { free(*contenu); *contenu = NULL; return -1; }
        (*contenu)[x.t] = 0;
    }
    z->entree = suite;
    return 1;
}
/* Noms des touches ajoutées par les mods, pour le menu rapide de la manette : ps4_touches.txt, « rang<tab>identifiant<tab>nom » (1 : anglais, 2 : langue du joueur).
 * Refait seulement quand la liste des mods ou la langue change. */
static void touchesTexte(FILE *o, int rang, char *t, int ancien) {
    char *l, *q;
    if(ancien) {       /* .lang : une ligne « identifiant=nom » */
        for(l = t; l && *l; l = q) { char *e; if((q = strchr(l, '\n')) != NULL) *q++ = 0; if((e = strchr(l, '=')) == NULL || e - l > 90) continue; *e++ = 0; e[strcspn(e, "\r\t")] = 0; if(*e && strlen(e) < 70 && strcasestr(l, "key")) fprintf(o, "%d\t%s\t%s\n", rang, l, e); }
        free(t); return;
    }
    Json *j = jsonLire(t), *v;
    for(v = j && j->type == '{' ? j->fils : NULL; v != NULL; v = v->suiv)
        if(v->cle && v->txt && v->txt[0] && strlen(v->cle) < 90 && strlen(v->txt) < 70 && strcasestr(v->cle, "key") && !strpbrk(v->txt, "\n\t") && !strpbrk(v->cle, "\n\t")) fprintf(o, "%d\t%s\t%s\n", rang, v->cle, v->txt);
    jsonLiberer(j);
}
static void touchesDesMods(const char *g, const char *langue) {
    char d[600], f[900], marque[80], lue[80] = "", a[24], b[24]; struct dirent *e; DIR *dir; FILE *o; unsigned long s = 5381;
    snprintf(d, sizeof(d), "%s/mods", g);
    if((dir = opendir(d)) == NULL) return;
    while((e = readdir(dir)) != NULL) if(finit(e->d_name, ".jar")) { unsigned long h = 5381; const char *c; for(c = e->d_name; *c; c++) h = h * 33 + (unsigned char)*c; s += h; }       /* somme : l'ordre ne compte pas */
    snprintf(marque, sizeof(marque), "# %lx %s\n", s, langue);
    snprintf(f, sizeof(f), "%s/ps4_touches.txt", g);
    if((o = fopen(f, "r")) != NULL) { if(fgets(lue, sizeof(lue), o) == NULL) lue[0] = 0; fclose(o); }
    if(strcmp(lue, marque) == 0 || (o = fopen(f, "w")) == NULL) { closedir(dir); return; }
    fputs(marque, o);
    snprintf(a, sizeof(a), "/lang/%s.", langue); snprintf(b, sizeof(b), "/lang/en_us.");
    for(rewinddir(dir); (e = readdir(dir)) != NULL;) {
        char nom[400], *c; long t; Zip z, avant;
        if(!finit(e->d_name, ".jar")) continue;
        snprintf(d, sizeof(d), "%s/mods/%s", g, e->d_name);
        if(zipOuvrir(&z, d) != 0) continue;
        for(;;) {
            int rang;
            avant = z;
            if(zipSuivante(&z, nom, sizeof(nom), &c, &t, "") <= 0) break;
            if(strncmp(nom, "assets/", 7) != 0 || t > 2 << 20 || !(finit(nom, ".json") || finit(nom, ".lang"))) continue;
            rang = strcasestr(nom, a) ? 2 : strcasestr(nom, b) ? 1 : 0;
            if(!rang) continue;
            z = avant;
            if(zipSuivante(&z, nom, sizeof(nom), &c, &t, NULL) <= 0) break;
            if(c != NULL) touchesTexte(o, rang, c, finit(nom, ".lang"));       /* libère c */
        }
        zipFermer(&z);
    }
    closedir(dir); fclose(o);
}
/* ForgeWrapper prend la somme d'un slim ou d'un extra déjà là pour celle attendue : faux, l'installateur le refabrique puis le juge
 * mauvais et l'efface, et le premier lancement échoue. On les compare donc aux sommes du profil ; si l'une diffère, les deux sont effacés.
 * Témoin f.ps4 (somme, taille, date) : un jar déjà vérifié n'est pas relu à chaque lancement. Jamais d'échec ici. */
static int sommeJuste(const char *f, const char *attendu) {
    static unsigned char b[1 << 16];
    unsigned char h[20];
    char t[700], vu[120] = "", hex[41];
    struct stat s;
    Sha1 sha;
    size_t n;
    FILE *d;
    if(stat(f, &s) != 0) return 1;
    snprintf(t, sizeof(t), "%.640s.ps4", f);
    snprintf(hex, sizeof(hex), "%s", attendu);
    char voulu[120];
    snprintf(voulu, sizeof(voulu), "%s %ld %ld\n", hex, (long)s.st_size, (long)s.st_mtime);
    if((d = fopen(t, "rb")) != NULL) { n = fread(vu, 1, sizeof(vu) - 1, d); vu[n] = 0; fclose(d); if(strcmp(vu, voulu) == 0) return 1; }
    if((d = fopen(f, "rb")) == NULL) return 1;
    sha1Debut(&sha);
    while((n = fread(b, 1, sizeof(b), d)) > 0) sha1Ajouter(&sha, b, n);
    int lu = !ferror(d);
    fclose(d);
    sha1Fin(&sha, h); enHexa(h, hex);
    if(!lu) return 1;
    if(strcasecmp(hex, attendu) != 0) return 0;
    ecrireFichier(t, voulu);
    return 1;
}
static void forgeSommes(const char *installateur) {
    static const char *const cles[2] = { "MC_SLIM", "MC_EXTRA" };
    char f[900], nom[400], *t = NULL;
    char jar[2][640];
    long taille;
    int i, faux = 0;
    Zip z;
    Json *j, *donnees;
    Lib l;
    snprintf(f, sizeof(f), "%s/libraries/%s", racine, installateur);
    if(zipOuvrir(&z, f) != 0) return;
    while(zipSuivante(&z, nom, sizeof(nom), &t, &taille, "install_profile.json") > 0 && t == NULL) ;
    zipFermer(&z);
    if(t == NULL || (j = jsonLire(t)) == NULL) return;
    donnees = jsonCle(j, "data");
    for(i = 0; i < 2; i++) {
        char cle[24], sha[41];
        const char *c = jsonTexte(jsonCle(donnees, cles[i]), "client"), *v;
        snprintf(cle, sizeof(cle), "%s_SHA", cles[i]);
        v = jsonTexte(jsonCle(donnees, cle), "client");
        jar[i][0] = 0;
        if(c[0] != '[' || v[0] != '\'' || strlen(v) != 42) continue;
        snprintf(nom, sizeof(nom), "%.*s", (int)strcspn(c + 1, "]"), c + 1);
        if(maven(nom, &l) != 0) continue;
        snprintf(jar[i], sizeof(jar[i]), "%s/libraries/%s", racine, l.chemin);
        snprintf(sha, sizeof(sha), "%.40s", v + 1);
        if(!sommeJuste(jar[i], sha)) faux = 1;
    }
    jsonLiberer(j);
    for(i = 0; faux && i < 2; i++) if(jar[i][0]) {
        unlink(jar[i]);
        snprintf(f, sizeof(f), "%.640s.cache", jar[i]); unlink(f);
        snprintf(f, sizeof(f), "%.640s.ps4", jar[i]); unlink(f);
    }
}

/* L'entrée où est z, écrite dans f : des mods rangés dans les réglages d'un modpack passent 300 Mo. -1 : archive abîmée ;
 * -2 : écriture impossible ou installation annulée. */
static int zipExtraire(const Zip *z, const char *f) {
    char nom[400];
    Entree x;
    long suite;
    FILE *d;
    int rc;
    if(zipEntree(z, nom, sizeof(nom), &x, &suite, 1) != 0 || x.t > 1L << 30) return -1;
    dossiers(f);
    if((d = fopen(f, "wb")) == NULL) { erreur("ecriture impossible : %s", f); return -2; }
    rc = zipVider(z, &x, d, NULL);
    if(fclose(d) != 0 && rc == 0) rc = -2;
    if(rc != 0) unlink(f);
    if(rc == -2) erreur(avance.arret ? "annule" : "ecriture impossible : %s", f);
    return rc;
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
/* Octets libres pour le launcher, -1 si on ne sait pas. La console rend parfois des valeurs inventées (voir stockage.c). */
long long placeEssai = -1;
static long long placeLibre(void) {
    struct statvfs d;
    if(placeEssai >= 0) return placeEssai;
    if(statvfs(racine, &d) != 0 || (d.f_frsize == 16384 && d.f_blocks == 1 << 19 && d.f_bavail == 1 << 19)) return -1;
    return (long long)d.f_bavail * d.f_frsize;
}
static int assezDePlace(long long octets) {
    long long libre = placeLibre();
    if(libre < 0 || libre >= octets + (64 << 20)) return 1;
    erreur("Pas assez de place libre : il faut %lld Mo.", ((octets + (64 << 20)) >> 20) + 1);
    return 0;
}
/* L'instance inachevée de ce modpack, s'il y en a une, et la version qu'elle attendait. */
static int reprise(const char *projet, char *id, int max, char vid[24]) {
    char d[600], f[900], p[80], v[24], *t;
    struct dirent *e;
    DIR *o;
    int la = 0;
    snprintf(d, sizeof(d), "%s/instances", racine);
    if((o = opendir(d)) == NULL) return 0;
    while(!la && (e = readdir(o)) != NULL) {
        if(e->d_name[0] == '.' || (int)strlen(e->d_name) >= max) continue;
        snprintf(f, sizeof(f), "%s/%s/" INACHEVEE, d, e->d_name);
        if((t = lire(f)) == NULL) continue;
        if(sscanf(t, "%79s %23s", p, v) == 2 && strcmp(p, projet) == 0) { snprintf(id, max, "%s", e->d_name); snprintf(vid, 24, "%s", v); la = 1; }
        free(t);
    }
    closedir(o);
    return la;
}
static void oublier(const char *mrpack) {
    char p[800];
    unlink(mrpack); snprintf(p, sizeof(p), "%s.tmp", mrpack); unlink(p);
}
/* Les autres .mrpack restés d'une coupure. */
static void oublierAutres(const char *garde) {
    char d[600], f[900];
    struct dirent *e;
    DIR *o;
    snprintf(d, sizeof(d), "%s/meta", racine);
    if((o = opendir(d)) == NULL) return;
    while((e = readdir(o)) != NULL) {
        if(strncmp(e->d_name, "modpack", 7) != 0) continue;
        snprintf(f, sizeof(f), "%s/%s", d, e->d_name);
        if(strncmp(f, garde, strlen(garde)) != 0) unlink(f);
    }
    closedir(o);
}
#include "manquants.c"
int packInstaller(const char *projet, const char *titre, char *id, int max) {
    char f[1600], nom[400], mc[32], uid[64] = "", ver[64] = "", vid[24], ancienne[24] = "", mrpack[600] = "", marque[120], *c;
    long long besoin;
    Json *j = NULL, *k, *v, *x = NULL;
    Zip z = { 0 };
    long n, taille;
    int rc = -1, r, creee = 0, reprendre, plein = 0;
    avance.arret = 0; avance.erreur[0] = 0; etape("Recherche du modpack");
    if(strlen(projet) > 64 || !nomSur(projet) || strchr(projet, '/')) return erreur("modpack refuse");      /* un nom de projet Modrinth fait jusqu'à 64 signes */
    coupures = fautes = 0; id[0] = 0;
    reprendre = reprise(projet, id, max, ancienne);
    if((j = packVersions(projet)) == NULL) { id[0] = 0; return -1; }
    /* une installation coupée reprend sa version, même si une plus récente est sortie */
    for(v = reprendre && j->type == '[' ? j->fils : NULL; v != NULL && strcmp(jsonTexte(v, "id"), ancienne) != 0; v = v->suiv) ;
    if(v == NULL) {
        v = choisirPack(j);
        if(reprendre) { instanceSupprimer(id); reprendre = 0; id[0] = 0; }
    }
    snprintf(vid, sizeof(vid), "%s", jsonTexte(v, "id"));
    for(k = jsonCle(v, "files"), k = k ? k->fils : NULL; k != NULL && strstr(jsonTexte(k, "filename"), ".mrpack") == NULL; k = k->suiv) ;
    if(k == NULL) { erreur("ce modpack n'a pas de fichier pour nos versions"); goto fin; }
    snprintf(mrpack, sizeof(mrpack), "%s/meta/modpack-%s.mrpack", racine, identifiantSur(vid) ? vid : "x");
    oublierAutres(mrpack);
    taille = atol(jsonTexte(k, "size"));
    snprintf(f, sizeof(f), "%s.tmp", mrpack);
    n = tailleDe(mrpack) >= 0 ? taille : tailleDe(f);
    if(!assezDePlace(n > 0 && n < taille ? taille - n : n >= taille ? 0 : taille)) { plein = 1; goto fin; }
    tache(jsonTexte(k, "url"), mrpack, jsonTexte(jsonCle(k, "hashes"), "sha1"), taille);
    if(ntaches) taches[ntaches - 1].borne = 1;
    if(lancerTaches("Modpack") != 0) goto fin;
    if(zipOuvrir(&z, mrpack) != 0) { fautes++; erreur("modpack illisible"); goto fin; }
    while((r = zipSuivante(&z, nom, sizeof(nom), &c, &n, "modrinth.index.json")) > 0 && c == NULL) ;
    if(r <= 0 || (x = jsonLire(c)) == NULL) { fautes++; erreur("modpack sans liste"); goto fin; }
    k = jsonCle(x, "dependencies"); snprintf(mc, sizeof(mc), "%s", jsonTexte(k, "minecraft"));
    if(*jsonTexte(k, "forge")) {      /* « 47.2.0 », « 1.20.1-47.2.0 » ou « 1.7.10-10.13.4.1614-1.7.10 » : le numéro de Forge seul */
        const char *s = jsonTexte(k, "forge");
        size_t m = strlen(mc);
        if(strncmp(s, mc, m) == 0 && s[m] == '-') s += m + 1;
        snprintf(uid, sizeof(uid), "net.minecraftforge"); snprintf(ver, sizeof(ver), "%s", s); ver[strcspn(ver, "-")] = 0;
    }
    else if(*jsonTexte(k, "neoforge")) { snprintf(uid, sizeof(uid), "net.neoforged"); snprintf(ver, sizeof(ver), "%s", jsonTexte(k, "neoforge")); }
    else if(*jsonTexte(k, "fabric-loader") || *jsonTexte(k, "legacy-fabric-loader")) { snprintf(uid, sizeof(uid), FABRIC); snprintf(ver, sizeof(ver), "%s", *jsonTexte(k, "fabric-loader") ? jsonTexte(k, "fabric-loader") : jsonTexte(k, "legacy-fabric-loader")); }
    else if(*jsonTexte(k, "quilt-loader")) { snprintf(uid, sizeof(uid), "org.quiltmc.quilt-loader"); snprintf(ver, sizeof(ver), "%s", jsonTexte(k, "quilt-loader")); }
    else if(k != NULL) for(v = k->fils; v != NULL; v = v->suiv) if(v->cle && strcmp(v->cle, "minecraft") != 0) { erreur("chargeur non pris en charge : %s", v->cle); goto fin; }
    if(!packPermis(mc)) { erreur("ce modpack demande Minecraft %s", mc); goto fin; }
    { const char *s = titre; while(*s && !((unsigned char)*s < 128 && isalnum((unsigned char)*s))) s++; if(!*s) titre = projet; }      /* titre sans lettre latine : le dossier prend le nom du projet */
    if(!reprendre) {
        snprintf(marque, sizeof(marque), "%s %s\n", projet, identifiantSur(vid) ? vid : "x");
        inacheve = marque; r = instanceCreer(titre, mc, uid, ver, id, max); inacheve = NULL;
        if(r != 0) goto fin;
    }
    creee = 1; besoin = 0;
    for(k = jsonCle(x, "files"), k = k ? k->fils : NULL; k != NULL; k = k->suiv) {
        const char *chemin = jsonTexte(k, "path");
        Json *d = jsonCle(k, "downloads");
        if(strcmp(jsonTexte(jsonCle(k, "env"), "client"), "unsupported") == 0) continue;
        for(d = d ? d->fils : NULL; d != NULL && (d->txt == NULL || !hotePermis(d->txt)); d = d->suiv) ;
        if(!nomSur(chemin) || d == NULL) { erreur("fichier refuse dans le modpack : %s", chemin); goto fin; }
        snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/%s", racine, id, chemin);
        taille = atol(jsonTexte(k, "fileSize"));
        if(tailleDe(f) != taille) besoin += taille;
        n = ntaches;
        tache(d->txt, f, jsonTexte(jsonCle(k, "hashes"), "sha1"), taille);
        if(ntaches > n) taches[n].borne = 1;
    }
    /* la place de ce qui reste à écrire : mods, puis réglages de l'archive */
    zipFermer(&z);
    if(zipOuvrir(&z, mrpack) != 0) { erreur("modpack abime"); goto fin; }
    while(z.reste > 0) {
        Entree e;
        long suite;
        if(zipEntree(&z, nom, sizeof(nom), &e, &suite, 0) != 0) break;
        if(strncmp(nom, "overrides/", 10) == 0 || strncmp(nom, "client-overrides/", 17) == 0) besoin += e.t;
        z.entree = suite; z.reste--;
    }
    if(!assezDePlace(besoin)) { plein = 1; goto fin; }
    if(lancerTaches("Mods du modpack") != 0) goto fin;
    etape("Reglages du modpack"); zipFermer(&z);
    if(zipOuvrir(&z, mrpack) != 0) { erreur("modpack abime"); goto fin; }
    for(;;) {
        Zip ici = z;
        const char *p;
        if(avance.arret) { r = -2; erreur("annule"); break; }
        if((r = zipSuivante(&z, nom, sizeof(nom), &c, &n, "")) <= 0) break;      /* les noms d'abord, sans décompresser */
        p = strncmp(nom, "overrides/", 10) == 0 ? nom + 10 : strncmp(nom, "client-overrides/", 17) == 0 ? nom + 17 : NULL;
        if(p == NULL || !*p || p[strlen(p) - 1] == '/' || !(nomSur(p) || (*p == '.' && p[1] != '.' && nomSur(p + 1)))) continue;
        snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/%s", racine, id, p);
        if((r = zipExtraire(&ici, f)) != 0) break;
    }
    if(r == -1) erreur("modpack abime");
    else if(r == 0 && (r = completerPack(id, mc, uid)) == 0) { snprintf(f, sizeof(f), "%s/instances/%s/langue_jeu", racine, id); unlink(f); langueJeu(id, mc);      /* le pack a posé son options.txt */ partageNoterPack(racine, id, projet, vid); }
    rc = r;
    if(rc == 0) { snprintf(f, sizeof(f), "%s/instances/%s/" INACHEVEE, racine, id); unlink(f); }
    if(rc == 0 && (r = packManquants(id, NULL, 0)) > 0) printf("launcher: %d fichiers manquent au modpack %s\n", r, id);
fin:
    zipFermer(&z);
    while(ntaches > 0) { ntaches--; free(taches[ntaches].url); free(taches[ntaches].vers); }
    /* coupé par le réseau : l'archive et l'instance restent, marquées, pour reprendre ; sinon tout part */
    r = rc != 0 && !avance.arret && fautes == 0 && (coupures > 0 || (plein && reprendre));      /* reprise sans place : on garde pour après le ménage */
    if(!r && mrpack[0]) oublier(mrpack);
    if(rc != 0 && !r && (creee || reprendre)) {
      /* sans tous ses mods elle ne marcherait pas, et un nouvel essai en crée une autre */
        char e[sizeof(avance.erreur)];
        memcpy(e, avance.erreur, sizeof(e)); instanceSupprimer(id); memcpy(avance.erreur, e, sizeof(e)); id[0] = 0;
    }
    if(rc != 0) id[0] = 0;
    jsonLiberer(j); jsonLiberer(x);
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
    snprintf(racine, sizeof(racine), "%s", dossier); compteInit(racine); githubInit(racine);
    snprintf(f, sizeof(f), "%s/instances/x", racine); dossiers(f);
    return httpsInit() == 0 ? 0 : erreur("chiffrement indisponible");
}
