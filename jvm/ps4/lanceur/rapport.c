#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "https.h"
#include "json.h"
#include "rapport.h"
#include "version.h"
#ifndef RAPPORT_USB
#define RAPPORT_USB "/mnt/usb"          /* suivi du numéro, 0 à 7 */
#endif
#define PART_PLANTAGE (200 << 10)
#define PART_JOURNAL (350 << 10)
#define LIGNES_MAXI 6000                /* par partie ; mclo.gs coupe à 25000 en tout */

const char *const rapport_causes[CAUSE_NB] = {
    "Cause non reconnue.",
    "Le jeu a manqué de mémoire.",
    "Un mod est installé en double.",
    "Il manque un mod dont un autre a besoin.",
    "Un mod demande une autre version de Java.",
    "Trop de fichiers ouverts à la fois.",
    "La console a refusé un shader.",
    "Le programme s'est arrêté brutalement.",
};

#ifdef __ORBIS__
typedef struct { size_t taille; char texte[0x1c]; unsigned version; } VersionSysteme;
int sceKernelGetSystemSwVersion(VersionSysteme *v);
int sceUserServiceGetLoginUserIdList(int liste[4]);
int sceUserServiceGetUserName(int user, char *nom, size_t taille);
#endif

/* ---- texte qui grandit ---- */
typedef struct { char *p; size_t n, cap; int rate; } Buf;
static void mettre(Buf *b, const char *s, size_t n) {
    if(b->rate) return;
    if(b->n + n + 1 > b->cap) {
        size_t cap = (b->n + n) * 2 + 4096;
        char *p = realloc(b->p, cap);
        if(p == NULL) { b->rate = 1; return; }
        b->p = p; b->cap = cap;
    }
    memcpy(b->p + b->n, s, n); b->n += n; b->p[b->n] = 0;
}
static void dire(Buf *b, const char *s) { mettre(b, s, strlen(s)); }
static char *rendre(Buf *b) { mettre(b, "", 0); if(b->rate) { free(b->p); return NULL; } return b->p; }

/* ---- nettoyage ---- */
typedef struct { char n[64][64]; int nb; } Noms;
static int lettre(int c) { return isalnum((unsigned char)c) || c == '_'; }
static void retenir(Noms *l, const char *s, size_t n) {
    static const char *const communs[] = { "joueur", "player", "server", "steve", "alex", "the" };
    int i;
    while(n > 0 && isspace((unsigned char)s[n - 1])) n--;
    if(n < 2 || n >= sizeof(*l->n) || l->nb == 64 || *s == '<' || *s == '$') return;
    for(i = 0; i < (int)(sizeof(communs) / sizeof(*communs)); i++) if(strlen(communs[i]) == n && !strncasecmp(s, communs[i], n)) return;
    for(i = 0; i < l->nb; i++) if(strlen(l->n[i]) == n && !strncasecmp(s, l->n[i], n)) return;
    memcpy(l->n[l->nb], s, n); l->n[l->nb++][n] = 0;
}
static size_t longNom(const char *s) { size_t n = 0; while(lettre(s[n]) || s[n] == '-') n++; return n; }
/* Les noms que le jeu écrit lui-même : ils seront retirés partout. */
static void chercherNoms(Noms *l, const char *t) {
    static const char *const apres[] = { "Setting user: ", "--username ", "--username\n", "UUID of player " };
    static const char *const avant[] = { " joined the game", " left the game", "[/" };
    const char *p, *q;
    size_t i;
    for(i = 0; i < sizeof(apres) / sizeof(*apres); i++)
        for(p = t; (p = strstr(p, apres[i])) != NULL; ) { p += strlen(apres[i]); retenir(l, p, longNom(p)); }
    for(i = 0; i < sizeof(avant) / sizeof(*avant); i++)
        for(p = t; (p = strstr(p, avant[i])) != NULL; p++) {
            for(q = p; q > t && (lettre(q[-1]) || q[-1] == '-'); q--) ;
            retenir(l, q, p - q);
        }
    for(p = t; (p = strstr(p, "GameProfile")) != NULL; p++) {
        const char *fin = strchr(p, '\n');
        if((q = strstr(p, "name=")) != NULL && (fin == NULL || q < fin)) retenir(l, q + 5, longNom(q + 5));
    }
}
static int hexas(const char *s) { int n = 0; while(isxdigit((unsigned char)s[n])) n++; return n; }
static size_t uuid(const char *s) {
    static const int g[] = { 8, 4, 4, 4, 12 };
    int i, n = 0;
    if(hexas(s) == 32 && !lettre(s[32])) return 32;
    for(i = 0; i < 5; i++) {
        if(i && s[n++] != '-') return 0;
        if(hexas(s + n) < g[i] || (i < 4 && hexas(s + n) != g[i])) return 0;
        n += g[i];
    }
    return isxdigit((unsigned char)s[n]) ? 0 : n;
}
static size_t courriel(const char *s) {
    size_t a = 0, n, point = 0, i;
    while(isalnum((unsigned char)s[a]) || (s[a] && strchr("._%+-", s[a]))) a++;
    if(a == 0 || s[a] != '@') return 0;
    for(n = a + 1; isalnum((unsigned char)s[n]) || s[n] == '.' || s[n] == '-'; n++) ;
    while(s[n - 1] == '.') n--;
    for(i = a + 1; i < n; i++) if(s[i] == '.') point = i;
    if(point <= a + 1 || n - point < 3) return 0;
    for(i = point + 1; i < n; i++) if(!isalpha((unsigned char)s[i])) return 0;
    return n;
}
static size_t ipv4(const char *debut, const char *s) {
    const char *p = s, *q = s;
    int i, v, k;
    for(i = 0; i < 4; i++) {
        if(i && *p++ != '.') return 0;
        for(v = 0, k = 0; isdigit((unsigned char)*p) && k < 4; k++) v = v * 10 + *p++ - '0';
        if(k == 0 || k > 3 || v > 255) return 0;
    }
    if(isdigit((unsigned char)*p) || (*p == '.' && isdigit((unsigned char)p[1]))) return 0;
    if(!strncmp(s, "127.0.0.1", p - s) || !strncmp(s, "0.0.0.0", p - s)) return 0;
    if(!strncmp(p, ".jar", 4) || !strncmp(p, ".zip", 4)) return 0;                 /* numéro de version d'un fichier */
    while(q > debut && (q[-1] == ' ' || q[-1] == ':')) q--;
    if((q - debut >= 6 && !strncasecmp(q - 6, "ersion", 6)) || (s - debut >= 4 && (!strncmp(s - 4, "jdk-", 4) || !strncmp(s - 4, "jre-", 4)))) return 0;
    return p - s;
}
static size_t ipv6(const char *s) {          /* et adresses MAC */
    int n = 0, points = 0, chiffre = 0, double_ = 0;
    while(isxdigit((unsigned char)s[n]) || s[n] == ':') {
        if(s[n] == ':') { points++; if(s[n + 1] == ':') double_ = 1; } else if(isdigit((unsigned char)s[n])) chiffre = 1;
        n++;
    }
    if(isalnum((unsigned char)s[n]) || s[n] == '_') return 0;
    return points >= 4 || (double_ && points >= 2 && chiffre && n >= 4) ? n : 0;
}
/* « clé : valeur » dont la valeur est secrète. option : « --clé valeur », un espace suffit. */
static const struct { const char *cle, *par; int option; } secrets[] = {
    { "--accessToken", "<jeton>", 1 }, { "--username", "<nom>", 1 }, { "--uuid", "<uuid>", 1 }, { "--xuid", "<jeton>", 1 }, { "--clientId", "<jeton>", 1 },
    { "Bearer", "<jeton>", 1 }, { "Setting user", "<nom>", 0 }, { "accessToken", "<jeton>", 0 }, { "access_token", "<jeton>", 0 }, { "refresh_token", "<jeton>", 0 },
    { "refreshToken", "<jeton>", 0 }, { "token", "<jeton>", 0 }, { "password", "<jeton>", 0 }, { "passwd", "<jeton>", 0 }, { "Authorization", "<jeton>", 0 },
    { "xuid", "<jeton>", 0 }, { "clientId", "<jeton>", 0 }, { "client_id", "<jeton>", 0 }, { "api_key", "<jeton>", 0 }, { "apikey", "<jeton>", 0 } };
/* p : une ligne sans son retour. attente : clé laissée sans valeur à la fin de la précédente (arguments un par ligne). */
static void ligne(Buf *o, const char *p, const Noms *noms, const char **attente) {
    const char *s = p, *q;
    size_t n, i;
    if(*attente != NULL) { if(*p) dire(o, *attente); *attente = NULL; return; }
    while(*s) {
        int debut = s == p || !lettre(s[-1]);
        for(i = 0; i < sizeof(secrets) / sizeof(*secrets); i++) {
            int egal = 0;
            n = strlen(secrets[i].cle);
            if(strncasecmp(s, secrets[i].cle, n) || (!strcmp(secrets[i].cle, "Bearer") && !debut)) continue;
            for(q = s + n; *q == ' ' || *q == '\t' || *q == '"' || *q == '\'' || *q == '=' || *q == ':'; q++) if(*q == '=' || *q == ':') egal = 1;
            if(secrets[i].option) {
                if(q == s + n && *q) continue;
                if(!*q) { *attente = secrets[i].par; mettre(o, s, q - s); return; }
            } else if(!egal) continue;
            if(!strncasecmp(q, "Bearer ", 7)) q += 7;
            if(*q == '<' || !*q) continue;
            mettre(o, s, q - s); dire(o, secrets[i].par);
            s = q + strcspn(q, " \t,\"'&;}])");
            break;
        }
        if(i < sizeof(secrets) / sizeof(*secrets)) continue;
        if(!strncmp(s, "eyJ", 3)) {
            for(n = 3; isalnum((unsigned char)s[n]) || (s[n] && strchr("_.-", s[n])); n++) ;
            if(n >= 12) { dire(o, "<jeton>"); s += n; continue; }
        }
        if((s == p || (!isalnum((unsigned char)s[-1]) && !strchr("._%+-", s[-1]))) && (n = courriel(s)) != 0) { dire(o, "<courriel>"); s += n; continue; }
        if((s == p || !isalnum((unsigned char)s[-1])) && (n = uuid(s)) != 0) { dire(o, "<uuid>"); s += n; continue; }
        if((s == p || (!isdigit((unsigned char)s[-1]) && s[-1] != '.')) && (n = ipv4(p, s)) != 0) { dire(o, "<ip>"); s += n; continue; }
        if((s == p || (!isalnum((unsigned char)s[-1]) && s[-1] != ':')) && (n = ipv6(s)) != 0) { dire(o, "<ip>"); s += n; continue; }
        if(!strncmp(s, "/user/home/", 11) && (n = hexas(s + 11)) != 0) { dire(o, "/user/home/<id>"); s += 11 + n; continue; }
        for(i = 0; i < (size_t)noms->nb; i++) {
            n = strlen(noms->n[i]);
            if(!strncasecmp(s, noms->n[i], n) && (debut || !lettre(*s)) && (!lettre(s[n]) || !lettre(s[n - 1]))) break;
        }
        if(i < (size_t)noms->nb) { dire(o, "<nom>"); s += n; continue; }
        { char c = (unsigned char)*s < 32 && *s != '\t' ? ' ' : *s; mettre(o, &c, 1); s++; }
    }
}
/* Ce que les joueurs écrivent et l'adresse des serveurs : retirés d'un bloc. */
static void nettoyerDans(Buf *o, const char *t, const Noms *noms) {
    const char *attente = NULL;
    Buf l = { 0 };
    while(*t) {
        size_t n = strcspn(t, "\n");
        char *c, *d;
        l.n = 0; mettre(&l, t, n && t[n - 1] == '\r' ? n - 1 : n);
        if(l.rate) { o->rate = 1; break; }
        d = NULL;
        if((c = strstr(l.p, "[CHAT]")) != NULL) d = c + 6;
        else if((c = strstr(l.p, "]: <")) != NULL) d = c + 4;
        else if((c = strstr(l.p, "issued server command")) != NULL) d = c + 21;
        else if((c = strstr(l.p, "Connecting to ")) != NULL) d = c + 14;
        if(d != NULL && *d) *d = 0; else d = NULL;
        ligne(o, l.p, noms, &attente);
        if(d != NULL) dire(o, " <retiré>");
        t += n;
        if(*t == '\n') { dire(o, "\n"); t++; }
    }
    free(l.p);
}
char *rapportNettoyer(const char *texte, const char *const *donnes, int n) {
    Noms *noms = calloc(1, sizeof(*noms));
    Buf o = { 0 };
    int i;
    if(noms == NULL) return NULL;
    for(i = 0; i < n; i++) if(donnes[i] != NULL) retenir(noms, donnes[i], strlen(donnes[i]));
    chercherNoms(noms, texte);
    nettoyerDans(&o, texte, noms);
    free(noms);
    return rendre(&o);
}

/* ---- ce qu'on rassemble ---- */
/* Au plus max octets d'un vrai fichier (pas un lien), le début ou la fin ; coupé à une ligne entière. "" : rien. */
static char *lire(const char *chemin, long max, int fin) {
    struct stat s;
    FILE *f;
    char *t, *p;
    long n;
    if(lstat(chemin, &s) != 0 || !S_ISREG(s.st_mode) || (f = fopen(chemin, "rb")) == NULL) return calloc(1, 1);
    if((t = malloc(max + 1)) == NULL) { fclose(f); return NULL; }
    if(fin && s.st_size > max) fseek(f, s.st_size - max, SEEK_SET);
    n = fread(t, 1, max, f);
    fclose(f);
    for(p = t; p < t + n; p++) if(*p == 0) *p = ' ';
    t[n] = 0;
    if(s.st_size > max) {
        if(fin) { if((p = strchr(t, '\n')) != NULL) memmove(t, p + 1, strlen(p + 1) + 1); else *t = 0; }
        else if((p = strrchr(t, '\n')) != NULL) p[1] = 0; else *t = 0;
    }
    return t;
}
/* Le nettoyé, ramené à max octets et LIGNES_MAXI lignes, du côté demandé. */
static void partie(Buf *o, const char *titre, const char *brut, const Noms *noms, size_t max, int fin) {
    Buf c = { 0 };
    char *p, *d, *e;
    int lignes = 0;
    if(brut == NULL || !*brut) return;
    nettoyerDans(&c, brut, noms);
    if((p = rendre(&c)) == NULL) { o->rate = 1; return; }
    d = p; e = p + c.n;
    if(fin) {
        char *q;
        for(q = e; q > p; q--) if(q[-1] == '\n' && q != e && (++lignes >= LIGNES_MAXI || (size_t)(e - q) >= max)) break;
        d = q;
        while((size_t)(e - d) > max) { char *s = strchr(d, '\n'); d = s && s + 1 < e ? s + 1 : e; }
    } else {
        char *q;
        for(q = p; q < e && (size_t)(q - p) < max && lignes < LIGNES_MAXI; q++) if(*q == '\n') lignes++;
        e = q;
    }
    dire(o, "\n===== "); dire(o, titre); dire(o, " =====\n");
    mettre(o, d, e - d);
    if(e > d && e[-1] != '\n') dire(o, "\n");
    free(p);
}
static int contient(const char *t, const char *const *m) { for(; t != NULL && *m; m++) if(strstr(t, *m)) return 1; return 0; }
static int cause(const char *a, const char *b, const char *c) {
    static const char *const signes[CAUSE_NB][6] = {
        { NULL },
        { "java.lang.OutOfMemoryError", "Could not reserve enough space", "insufficient memory for the Java Runtime", "Out of memory" },
        { "DuplicateModsFoundException", "DuplicateModsException", "Found duplicate mods", "Duplicate mods found", "Found a duplicate mod" },
        { "MissingModsException", "which is missing!", "Missing or unsupported mandatory dependencies", "Missing mandatory dependencies" },
        { "UnsupportedClassVersionError", "has been compiled by a more recent version" },
        { "Too many open files", "fichiers: plus de place" },
        { "atelier: shaders refuses", " non traduit : " },
        { "PLANTAGE : signal", "atelier: arret brutal", "A fatal error has been detected by the Java Runtime" },
    };
    int i;
    for(i = 1; i < CAUSE_NB; i++) if(contient(a, signes[i]) || contient(b, signes[i]) || contient(c, signes[i])) return i;
    return CAUSE_INCONNUE;
}
static int nomSur(const char *s) { return *s && strcmp(s, ".") && strcmp(s, "..") && !strpbrk(s, "/\\"); }
/* Le journal de la dernière partie jouée : celui d'aujourd'hui, ou d'avant le redémarrage qui a suivi le plantage. */
static char *journal(const char *racine) {
    static const char *const noms[] = { "journal.txt", "journal.1.txt", "journal.2.txt" };
    static const char *const signes[] = { "atelier: java ", "lanceur: demarrage de la VM", "PLANTAGE : signal", NULL };
    char f[600], *t;
    int i;
    for(i = 0; i < 3; i++) {
        snprintf(f, sizeof(f), "%s/%s", racine, noms[i]);
        t = lire(f, PART_JOURNAL * 2, 1);
        if(contient(t, signes)) return t;
        free(t);
    }
    snprintf(f, sizeof(f), "%s/journal.1.txt", racine);
    return lire(f, PART_JOURNAL * 2, 1);
}
/* La valeur d'une ligne « -Dcle=valeur », ou la ligne qui suit « --cle ». */
static void argument(const char *t, const char *cle, char *o, size_t max) {
    const char *p = strstr(t, cle);
    size_t n;
    o[0] = 0;
    if(p == NULL) return;
    p += strlen(cle);
    n = strcspn(p, "\r\n");
    if(n < max) { memcpy(o, p, n); o[n] = 0; }
}
static int triNoms(const void *a, const void *b) { return strcasecmp(*(char *const *)a, *(char *const *)b); }
static void mods(Buf *o, const char *dossier) {
    char *l[400], t[64];
    int n = 0, i;
    struct dirent *e;
    DIR *d = opendir(dossier);
    while(d != NULL && n < 400 && (e = readdir(d)) != NULL) {
        const char *x = strstr(e->d_name, ".jar");
        if(x != NULL && (!x[4] || !strcmp(x + 4, ".disabled"))) if((l[n] = strdup(e->d_name)) != NULL) n++;
    }
    if(d != NULL) closedir(d);
    qsort(l, n, sizeof(*l), triNoms);
    snprintf(t, sizeof(t), "\nMods (%d) :\n", n); dire(o, t);
    for(i = 0; i < n; i++) { dire(o, "  "); dire(o, l[i]); dire(o, "\n"); free(l[i]); }
}
static void composants(Buf *o, const char *fichier) {
    Json *j = jsonLire(lire(fichier, 1 << 16, 0)), *c = jsonCle(j, "components");
    char t[200];
    for(c = c ? c->fils : NULL; c != NULL; c = c->suiv) {
        const char *u = jsonTexte(c, "uid"), *nom = !strcmp(u, "net.minecraft") ? "Minecraft" : !strcmp(u, "net.minecraftforge") ? "Forge"
            : !strcmp(u, "net.fabricmc.fabric-loader") ? "Fabric" : !strcmp(u, "net.neoforged") ? "NeoForge" : !strcmp(u, "org.quiltmc.quilt-loader") ? "Quilt" : NULL;
        if(nom) { snprintf(t, sizeof(t), "%s : %.60s\n", nom, jsonTexte(c, "version")); dire(o, t); }
    }
    jsonLiberer(j);
}
/* Le plus récent des crash-reports écrits depuis depuis. */
static int dernierPlantage(const char *dossier, time_t depuis, char *o, size_t max, char *nom, size_t mnom) {
    struct dirent *e;
    struct stat s;
    char f[900];
    time_t mieux = 0;
    DIR *d = opendir(dossier);
    if(d == NULL) return 0;
    while((e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name);
        if(n < 5 || strcmp(e->d_name + n - 4, ".txt")) continue;
        snprintf(f, sizeof(f), "%s/%s", dossier, e->d_name);
        if(lstat(f, &s) == 0 && S_ISREG(s.st_mode) && s.st_mtime >= depuis && s.st_mtime >= mieux) { mieux = s.st_mtime; snprintf(o, max, "%s", f); snprintf(nom, mnom, "%s", e->d_name); }
    }
    closedir(d);
    return mieux != 0;
}
char *rapportComposer(const char *racine, const char *instance, Rapport *r, volatile int *arret) {
    char f[900], jeu[600], v[300], t[500], nomPlantage[128] = "", nomJoueur[80], *args, *jour, *log = NULL, *plantage = NULL, *entete;
    Noms *noms = calloc(1, sizeof(Noms));
    Buf h = { 0 }, o = { 0 };
    struct stat s;
    time_t depuis = 0, maintenant = time(NULL);
    const char *p;
    r->erreur[0] = 0; r->instance[0] = 0; r->cause = CAUSE_INCONNUE; r->plantage = 0;
    snprintf(f, sizeof(f), "%s/launcher/lancement.args", racine);
    args = lire(f, 1 << 16, 0);
    jour = journal(racine);
    if(noms == NULL || args == NULL || jour == NULL) goto rate;
    argument(args, "-Duser.dir=", v, sizeof(v));
    if((p = strstr(v, "/instances/")) != NULL) {
        snprintf(t, sizeof(t), "%.*s", (int)strcspn(p + 11, "/"), p + 11);
        if(instance == NULL) instance = t;
        if(!strcmp(instance, t) && lstat(f, &s) == 0) depuis = s.st_mtime - 5;       /* ce qui précède le lancement n'est pas de cette partie */
    }
    if(instance != NULL && nomSur(instance) && strlen(instance) < sizeof(r->instance)) snprintf(r->instance, sizeof(r->instance), "%s", instance);

    argument(args, "--username\n", nomJoueur, sizeof(nomJoueur)); retenir(noms, nomJoueur, strlen(nomJoueur));
#ifdef __ORBIS__
    {
        int l[4] = { -1, -1, -1, -1 }, i; char n[32];
        if(sceUserServiceGetLoginUserIdList(l) == 0) for(i = 0; i < 4; i++) if(l[i] != -1 && sceUserServiceGetUserName(l[i], n, sizeof(n)) == 0) { n[sizeof(n) - 1] = 0; retenir(noms, n, strlen(n)); }
    }
#endif
    strftime(t, sizeof(t), "Rapport de Minecraft sur PS4, %Y-%m-%d %H:%M\n\n", localtime(&maintenant)); dire(&h, t);
    dire(&h, "Launcher : " VERSION_LANCEUR
#ifdef PUBLIC
         " (publique)"
#endif
         "\n");
#ifdef __ORBIS__
    {
        VersionSysteme vs = { sizeof(vs), "", 0 };
        if(sceKernelGetSystemSwVersion(&vs) == 0) { snprintf(t, sizeof(t), "Logiciel système : %.27s\n", vs.texte); dire(&h, t); }
        else dire(&h, "Logiciel système : inconnu\n");
    }
#else
    dire(&h, "Logiciel système : essai sur PC\n");
#endif
    jeu[0] = 0;
    if(r->instance[0]) {
        snprintf(jeu, sizeof(jeu), "%s/launcher/instances/%s/.minecraft", racine, r->instance);
        snprintf(t, sizeof(t), "Instance : %s\n", r->instance); dire(&h, t);
        snprintf(f, sizeof(f), "%s/launcher/instances/%s/mmc-pack.json", racine, r->instance); composants(&h, f);
        argument(args, "-Dps4.java=", v, sizeof(v));
        if(depuis && *v) { snprintf(t, sizeof(t), "Java : %.8s\n", v); dire(&h, t); }
        snprintf(f, sizeof(f), "%s/crash-reports", jeu);
        if(dernierPlantage(f, depuis, v, sizeof(v), nomPlantage, sizeof(nomPlantage))) plantage = lire(v, PART_PLANTAGE * 2, 0);
        snprintf(f, sizeof(f), "%s/logs/latest.log", jeu);
        if(lstat(f, &s) == 0 && s.st_mtime >= depuis) log = lire(f, PART_JOURNAL * 2, 1);
    }
    if(arret != NULL && *arret) goto rate;
    r->cause = cause(plantage, log, jour);
    r->plantage = (plantage != NULL && *plantage) || r->cause == CAUSE_PROGRAMME;
    snprintf(t, sizeof(t), "Cause probable : %s\n", rapport_causes[r->cause]); dire(&h, t);
    if(*jeu) { snprintf(f, sizeof(f), "%s/mods", jeu); mods(&h, f); }

    if((entete = rendre(&h)) == NULL) goto rate;
    h.p = NULL;
    chercherNoms(noms, jour); if(log) chercherNoms(noms, log); if(plantage) chercherNoms(noms, plantage);
    nettoyerDans(&o, entete, noms);
    free(entete);
    snprintf(t, sizeof(t), "Rapport de Minecraft : %s", nomPlantage);
    partie(&o, t, plantage, noms, PART_PLANTAGE, 0);
    partie(&o, "latest.log (fin)", log, noms, PART_JOURNAL, 1);
    partie(&o, "Journal de la console (fin)", jour, noms, PART_JOURNAL, 1);
    if(o.n > RAPPORT_MAXI - 1) { o.n = RAPPORT_MAXI - 1; o.p[o.n] = 0; }
    free(noms); free(args); free(jour); free(log); free(plantage);
    if(arret != NULL && *arret) { free(o.p); snprintf(r->erreur, sizeof(r->erreur), "Abandonné."); return NULL; }
    if((entete = rendre(&o)) == NULL) snprintf(r->erreur, sizeof(r->erreur), "Mémoire insuffisante.");
    return entete;
rate:
    free(noms); free(args); free(jour); free(log); free(plantage); free(h.p);
    snprintf(r->erreur, sizeof(r->erreur), arret != NULL && *arret ? "Abandonné." : "Mémoire insuffisante.");
    return NULL;
}

/* ---- les trois sorties ---- */
/* Par un fichier « .part », pour ne jamais laisser un rapport à moitié écrit. */
static int ecrire(const char *chemin, const char *texte) {
    char p[400];
    FILE *f;
    int ok;
    snprintf(p, sizeof(p), "%s.part", chemin);
    unlink(p);
    if((f = fopen(p, "wb")) == NULL) return -1;
    ok = fwrite(texte, 1, strlen(texte), f) == strlen(texte) && fflush(f) == 0;
    if(ok) fsync(fileno(f));            /* une clé peut être retirée aussitôt */
    if(fclose(f) != 0) ok = 0;
    if(ok && rename(p, chemin) == 0) return 0;
    unlink(p);
    return -1;
}
static void nomDate(char *o, size_t max) { time_t t = time(NULL); strftime(o, max, "rapport-%Y%m%d-%H%M%S.txt", localtime(&t)); }
/* Les noms datés se trient comme le temps : on efface les plus anciens au-delà de dix. */
static void elaguer(const char *dossier) {
    char vieux[64], f[400];
    struct dirent *e;
    DIR *d;
    int n;
    for(;;) {
        if((d = opendir(dossier)) == NULL) return;
        for(n = 0, vieux[0] = 0; (e = readdir(d)) != NULL; )
            if(!strncmp(e->d_name, "rapport-", 8) && strlen(e->d_name) < sizeof(vieux)) { n++; if(!*vieux || strcmp(e->d_name, vieux) < 0) strcpy(vieux, e->d_name); }
        closedir(d);
        snprintf(f, sizeof(f), "%s/%s", dossier, vieux);
        if(n <= 10 || unlink(f) != 0) return;
    }
}
int rapportEnregistrer(const char *racine, const char *texte, Rapport *r) {
    char d[240], nom[40];
    struct stat s;
    r->erreur[0] = r->fichier[0] = 0;
    snprintf(d, sizeof(d), "%s/rapports", racine);
    mkdir(d, 0777);
    nomDate(nom, sizeof(nom));
    snprintf(r->fichier, sizeof(r->fichier), "%s/%s", d, nom);
    if(lstat(d, &s) != 0 || !S_ISDIR(s.st_mode) || ecrire(r->fichier, texte) != 0) {
        r->fichier[0] = 0; snprintf(r->erreur, sizeof(r->erreur), "Rapport non enregistré : disque plein ?"); return -1;
    }
    elaguer(d);
    return 0;
}
static int cleA(int i) {
    char d[300];
    struct stat s;
    snprintf(d, sizeof(d), RAPPORT_USB "%d", i);
    return stat(d, &s) == 0 && S_ISDIR(s.st_mode) && access(d, W_OK) == 0;
}
int rapportUsbPresente(void) { int i; for(i = 0; i < 8; i++) if(cleA(i)) return i; return -1; }
int rapportCopierUsb(const char *texte, Rapport *r) {
    char nom[40];
    int i;
    r->erreur[0] = r->usb[0] = 0;
    nomDate(nom, sizeof(nom));
    for(i = 0; i < 8; i++) if(cleA(i)) {        /* un dossier resté vide sans clé refuse l'écriture : on passe au suivant */
        snprintf(r->usb, sizeof(r->usb), RAPPORT_USB "%d/mcps4-%s", i, nom);
        if(ecrire(r->usb, texte) == 0) return 0;
    }
    r->usb[0] = 0;
    snprintf(r->erreur, sizeof(r->erreur), "Aucune clé USB utilisable.");
    return -1;
}
int rapportPermis(const char *url) { return !strncmp(url, "https://api.mclo.gs/", 20); }
typedef struct { char t[4096]; size_t n; } Reponse;
static int recevoir(void *q, const void *d, int n) {
    Reponse *p = q;
    if(p->n + n >= sizeof(p->t)) return 1;
    memcpy(p->t + p->n, d, n); p->n += n; p->t[p->n] = 0;
    return 0;
}
int rapportEnvoyer(const char *texte, Rapport *r, volatile int *arret) {
    char *net, *corps = NULL, *copie;
    Reponse rep = { "", 0 };
    Connexion *c = NULL;
    Json *j;
    size_t i, n;
    int rc = -1, code;
    r->erreur[0] = r->lien[0] = 0;
    net = rapportNettoyer(texte, NULL, 0);          /* par prudence, même si le texte vient de rapportComposer */
    if(net != NULL && strlen(net) > RAPPORT_MAXI) net[RAPPORT_MAXI] = 0;
    if(net != NULL) corps = malloc(strlen(net) * 3 + 16);
    if(corps == NULL) { snprintf(r->erreur, sizeof(r->erreur), "Mémoire insuffisante."); goto fin; }
    strcpy(corps, "content="); n = 8;
    for(i = 0; net[i]; i++) {
        unsigned char x = net[i];
        if(isalnum(x) || x == '-' || x == '_' || x == '.') corps[n++] = x;
        else { corps[n++] = '%'; corps[n++] = "0123456789ABCDEF"[x >> 4]; corps[n++] = "0123456789ABCDEF"[x & 15]; }
    }
    corps[n] = 0;
    if(arret != NULL && *arret) { snprintf(r->erreur, sizeof(r->erreur), "Abandonné."); goto fin; }
    if(httpsInit() != 0 || (c = httpsOuvrir()) == NULL) { snprintf(r->erreur, sizeof(r->erreur), "Chiffrement indisponible."); goto fin; }
    httpsFiltre(c, rapportPermis);
    code = httpsDemander(c, "https://api.mclo.gs/1/log", "application/x-www-form-urlencoded", corps, recevoir, &rep);
    if(code < 0) { snprintf(r->erreur, sizeof(r->erreur), "%s", https_erreur); goto fin; }
    if((copie = strdup(rep.t)) != NULL && (j = jsonLire(copie)) != NULL) {
        const char *u = jsonTexte(j, "url");
        if(code == 200 && !strncmp(u, "https://mclo.gs/", 16) && u[16] && strlen(u) < 60) {
            for(i = 16; isalnum((unsigned char)u[i]); i++) ;
            if(!u[i]) { snprintf(r->lien, sizeof(r->lien), "%s", u); rc = 0; }
        }
        if(rc != 0) snprintf(r->erreur, sizeof(r->erreur), "mclo.gs a refusé (%d) %.200s", code, jsonTexte(j, "error"));
        jsonLiberer(j);
    } else snprintf(r->erreur, sizeof(r->erreur), "Réponse illisible de mclo.gs (%d).", code);
fin:
    httpsFermer(c); free(corps); free(net);
    return rc;
}
