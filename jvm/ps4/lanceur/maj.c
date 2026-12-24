#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include "empreinte.h"
#ifdef PUBLIC
#include "signature.h"
#else
#include <wolfssl/wolfcrypt/ed25519.h>
#endif
#include <zlib.h>
#include "bascule.h"
#include "https.h"
#include "json.h"
#include "langues.h"
#include "maj.h"
#include "version.h"
#ifndef MAJ_CLE
#define MAJ_CLE "maj_cle.h"             /* clé publique des mises à jour, voir signer_maj.sh ; les essais ont la leur */
#endif
#include MAJ_CLE

#define DEPOT "Anon4844/Minecraft-Java-PS4"
#define API "https://api.github.com/repos/" DEPOT "/releases/latest"
#define FICHIERS "https://github.com/" DEPOT "/releases/download/"
#define ATTACHES "https://api.github.com/repos/" DEPOT "/releases/assets/"
#define TAILLE_MAXI (512L << 20)        /* un fichier */
#define MARGE (32L << 20)               /* place gardée libre */

/* lu par signer_maj.sh, pour ne pas publier un programme d' une autre version */
const char maj_marque[] = "MCPS4-VERSION:" VERSION_LANCEUR ";";

typedef struct { int dest, changer; long taille, compresse; unsigned char sha[32]; char url[320]; } Fichier;
static Fichier fichiers[sizeof(maj_destinations) / sizeof(*maj_destinations)];
static int nfichiers;
static char racine[200], app[200];
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static MajVue vue;
static volatile int occupe, arret, doffice;       /* doffice : installation lancée sans appui */
static int prive;      /* dépôt encore privé : jeton de lecture posé à la main dans maj_jeton.txt, sur nos consoles seulement */

static void montrer(int etat, const char *erreur) {
    pthread_mutex_lock(&verrou);
    vue.etat = etat;
    snprintf(vue.erreur, sizeof(vue.erreur), "%s", _T(erreur));
    pthread_mutex_unlock(&verrou);
    if(*erreur) printf("maj: %s\n", erreur);
}
void majVoir(MajVue *v) { pthread_mutex_lock(&verrou); *v = vue; pthread_mutex_unlock(&verrou); }
int majOccupe(void) { return occupe; }
void majArreter(void) { arret = 1; }
void majAutomatique(int oui) {
    char f[300];
    snprintf(f, sizeof(f), "%s/maj_auto.txt", racine);
    mkdir(racine, 0777);
    majEcrire(f, oui ? "1\n" : "0\n");
    if(!oui && doffice) arret = 1;
    pthread_mutex_lock(&verrou); vue.automatique = oui; pthread_mutex_unlock(&verrou);
}
void majInit(const char *r, const char *a) {
    char f[300], t[8];
    snprintf(racine, sizeof(racine), "%s", r); snprintf(app, sizeof(app), "%s", a);
    memset(&vue, 0, sizeof(vue));
    snprintf(f, sizeof(f), "%s/maj_auto.txt", racine);
    majLireTexte(f, t, sizeof(t));
    vue.automatique = t[0] != '0';      /* actif tant qu'on ne l'a pas coupé */
}

/* Seuls le dépôt et les serveurs de fichiers de GitHub, redirections comprises. */
static int permis(const char *url) {
    char hote[128];
    size_t n;
    if(strncmp(url, "https://", 8) != 0) return 0;
    n = strcspn(url + 8, "/?#");
    if(n == 0 || n >= sizeof(hote)) return 0;
    memcpy(hote, url + 8, n); hote[n] = 0;
    if(!strcasecmp(hote, "github.com") || !strcasecmp(hote, "api.github.com")) return 1;
    return n > 22 && !strcasecmp(hote + n - 22, ".githubusercontent.com");
}
/* Le jeton ne part que vers api.github.com, jamais dans un journal ni vers le serveur de fichiers. */
static void jeton(Connexion *c) {
    char f[300], t[260], l[300];
    size_t n;
    snprintf(f, sizeof(f), "%s/maj_jeton.txt", racine);
    majLireTexte(f, t, sizeof(t)); n = strcspn(t, " \t\r\n"); t[n] = 0;
    prive = 0;
    if(n < 20 || strspn(t, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_") != n) return;
    snprintf(l, sizeof(l), "Authorization: Bearer %s", t);
    prive = httpsEntete(c, "api.github.com", l) == 0;
}
typedef struct { char *p; long n, max; } Tampon;
static int garder(void *q, const void *d, int n) {
    Tampon *t = q;
    if(t->n + n > t->max) return 1;
    memcpy(t->p + t->n, d, n); t->n += n; t->p[t->n] = 0;
    return 0;
}
/* Un petit fichier entier en mémoire, au plus max octets. NULL : pas reçu. */
static char *petit(Connexion *c, const char *url, long max, long *taille) {
    Tampon t = { malloc(max + 1), 0, max };
    if(t.p == NULL) return NULL;
    t.p[0] = 0;
    if(httpsDemander(c, url, NULL, NULL, garder, &t) != 200) { free(t.p); return NULL; }
    if(taille != NULL) *taille = t.n;
    return t.p;
}
#ifdef PUBLIC
static int signe(const char *manifeste, long n, const char *sig) {
    return n >= 0 && signatureValable(maj_cle, manifeste, n, (const unsigned char *)sig);
}
#else
static int signe(const char *manifeste, long n, const char *sig) {
    ed25519_key cle;
    int res = 0;
    if(wc_ed25519_init(&cle) != 0) return 0;
    if(wc_ed25519_import_public(maj_cle, 32, &cle) != 0
            || wc_ed25519_verify_msg((const unsigned char *)sig, 64, (const unsigned char *)manifeste, n, &res, &cle) != 0) res = 0;
    wc_ed25519_free(&cle);
    return res == 1;
}
#endif
static int hexa(const char *s, unsigned char *o) {
    int i;
    for(i = 0; i < 64; i++) {
        int c = s[i], d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if(d < 0) return 0;
        o[i / 2] = i & 1 ? o[i / 2] | d : d << 4;
    }
    return s[64] == 0;
}
static const char *nomDe(const char *dest) { const char *p = strrchr(dest, '/'); return p ? p + 1 : dest; }
/* Manifeste (déjà vérifié) : « mcps4-maj 1 », « version X », puis « fichier nom taille sha256 destination ». */
static int lireManifeste(char *t, char *version, int max) {
    char *l, *suite;
    int i, programme = 0;
    nfichiers = 0; version[0] = 0;
    if(strncmp(t, "mcps4-maj 1\n", 12) != 0) return -1;
    for(l = t + 12; *l; l = suite) {
        char nom[64], hex[72], dest[64];
        long taille;
        Fichier *f;
        if((suite = strchr(l, '\n')) == NULL) return -1;
        *suite++ = 0;
        if(strncmp(l, "version ", 8) == 0) { if(version[0] || !majVersionValide(l + 8)) return -1; snprintf(version, max, "%s", l + 8); continue; }
        if(sscanf(l, "fichier %63s %ld %71s %63s", nom, &taille, hex, dest) != 4 || nfichiers >= MAJ_NB) return -1;
        f = &fichiers[nfichiers];
        memset(f, 0, sizeof(*f));
        f->dest = majDestination(dest); f->taille = taille;
        if(f->dest < 0 || strcmp(dest, "maj_version") == 0 || strcmp(nom, nomDe(dest)) != 0 || taille <= 0 || taille > TAILLE_MAXI || !hexa(hex, f->sha)) return -1;
        for(i = 0; i < nfichiers; i++) if(fichiers[i].dest == f->dest) return -1;
        programme |= strcmp(dest, "nouveau.elf") == 0;
        nfichiers++;
    }
    return version[0] && programme ? 0 : -1;
}
/* Le fichier a-t-il cette taille et cette somme ? */
static int pareil(const char *chemin, const Fichier *x) {
    unsigned char b[16384], h[32];
    Sha256 s;
    struct stat st;
    FILE *f;
    size_t n;
    if(stat(chemin, &st) != 0 || (long)st.st_size != x->taille || (f = fopen(chemin, "rb")) == NULL) return 0;
    sha256Debut(&s);
    while((n = fread(b, 1, sizeof(b), f)) > 0) sha256Ajouter(&s, b, n);
    fclose(f);
    sha256Fin(&s, h);
    return memcmp(h, x->sha, 32) == 0;
}
/* Ce qui sert aujourd'hui : le fichier envoyé ou mis à jour, sinon, pour un moteur, celui du PKG. */
static int aJour(const Fichier *x) {
    const char *d = maj_destinations[x->dest];
    char f[320];
    snprintf(f, sizeof(f), "%s/%s", racine, d);
    if(!majExiste(f) && strncmp(d, "java", 4) == 0) snprintf(f, sizeof(f), "%s/%s", app, d);
    return pareil(f, x);
}
/* Notes de la version, en une ligne et sans les signes de Markdown, coupées entre deux caractères. */
static void abreger(char *o, int max, const char *s) {
    int n = 0;
    for(; *s && n < max - 4; s++) {
        char c = (unsigned char)*s < 32 ? ' ' : *s;
        if(c == '#' || c == '*' || c == '`' || (c == ' ' && (n == 0 || o[n - 1] == ' '))) continue;
        o[n++] = c;
    }
    if(*s) {
        while(n > 0 && (o[n - 1] & 0xC0) == 0x80) n--;
        if(n > 0 && (o[n - 1] & 0xC0) == 0xC0) n--;
        n += snprintf(o + n, max - n, "\xE2\x80\xA6");
    }
    o[n] = 0;
}
static const char *adresseDe(const Json *assets, const char *nom, long *taille) {
    Json *a;
    for(a = assets ? assets->fils : NULL; a != NULL; a = a->suiv) {
        const char *u = jsonTexte(a, prive ? "url" : "browser_download_url"), *debut = prive ? ATTACHES : FICHIERS;
        if(strcmp(jsonTexte(a, "name"), nom) != 0 || strncasecmp(u, debut, strlen(debut)) != 0 || strlen(u) >= 320) continue;
        if(taille != NULL) *taille = atol(jsonTexte(a, "size"));
        return u;
    }
    return NULL;
}
static void chercher(Connexion *c) {
    MajJournal jl;
    MajVue neuve;
    Json *j = NULL;
    const Json *assets;
    const char *tag, *um, *us;
    char *t = NULL, *manifeste = NULL, *sig = NULL, version[24], nom[80], f[300], v[32];
    long n = 0, ns = 0;
    int i;
    if(majJournalLire(racine, &jl) == 0 && strcmp(jl.etat, "pret") == 0 && majComparer(jl.version, VERSION_LANCEUR) > 0) {       /* déjà téléchargée */
        pthread_mutex_lock(&verrou); snprintf(vue.version, sizeof(vue.version), "%s", jl.version); vue.etat = MAJ_PRETE; pthread_mutex_unlock(&verrou);
        return;
    }
    /* dépôt privé ou sans version publiée (404), pas de réseau : rien à dire */
    t = petit(c, API, 1 << 20, NULL);
    if(t == NULL && prive) { httpsEntete(c, NULL, NULL); prive = 0; t = petit(c, API, 1 << 20, NULL); }      /* jeton périmé : comme tout le monde */
    if(t == NULL) goto fin;
    if((j = jsonLire(t)) == NULL) { free(t); goto fin; }
    tag = jsonTexte(j, "tag_name");
    if(*tag == 'v' || *tag == 'V') tag++;
    if(!majVersionValide(tag) || majComparer(tag, VERSION_LANCEUR) <= 0) goto fin;
    assets = jsonCle(j, "assets");
    um = adresseDe(assets, "maj.txt", NULL); us = adresseDe(assets, "maj.sig", NULL);
    if(um == NULL || us == NULL || (manifeste = petit(c, um, 16384, &n)) == NULL || (sig = petit(c, us, 64, &ns)) == NULL) goto fin;
    if(ns != 64 || (long)strlen(manifeste) != n || !signe(manifeste, n, sig)) { printf("maj: signature refusee\n"); goto fin; }
    if(lireManifeste(manifeste, version, sizeof(version)) != 0 || majComparer(version, VERSION_LANCEUR) <= 0 || majComparer(version, tag) != 0) {
        printf("maj: manifeste refuse\n"); goto fin;
    }
    memset(&neuve, 0, sizeof(neuve));
    for(i = 0; i < nfichiers; i++) {
        const char *u;
        snprintf(nom, sizeof(nom), "%s.gz", nomDe(maj_destinations[fichiers[i].dest]));
        if((u = adresseDe(assets, nom, &fichiers[i].compresse)) == NULL) { printf("maj: %s absent de la publication\n", nom); goto fin; }
        snprintf(fichiers[i].url, sizeof(fichiers[i].url), "%s", u);
        fichiers[i].changer = !aJour(&fichiers[i]);
        if(fichiers[i].changer) neuve.taille += fichiers[i].compresse;
    }
    snprintf(f, sizeof(f), "%s/maj/echec", racine); majLireTexte(f, v, sizeof(v));
    snprintf(neuve.version, sizeof(neuve.version), "%s", version);
    abreger(neuve.notes, sizeof(neuve.notes), jsonTexte(j, "body"));
    neuve.etat = MAJ_NOUVELLE; neuve.ratee = v[0] && majComparer(v, version) == 0;
    pthread_mutex_lock(&verrou); neuve.automatique = vue.automatique; vue = neuve; pthread_mutex_unlock(&verrou);
    printf("maj: version %s disponible, %ld Ko\n", version, neuve.taille / 1024);
fin:
    jsonLiberer(j); free(manifeste); free(sig);
}

/* ---- téléchargement : décompressé au fil de l'eau, jamais au-delà de la taille annoncée ---- */
typedef struct { z_stream z; FILE *f; Sha256 sha; long ecrit, max; int fini, disque; } Flux;
static int decompresser(void *q, const void *d, int n) {
    Flux *x = q;
    unsigned char o[32768];
    if(arret) return 1;
    x->z.next_in = (unsigned char *)d; x->z.avail_in = n;
    pthread_mutex_lock(&verrou); vue.recu += n; pthread_mutex_unlock(&verrou);
    do {
        int rc, k;
        if(x->fini) return x->z.avail_in != 0;
        x->z.next_out = o; x->z.avail_out = sizeof(o);
        rc = inflate(&x->z, Z_NO_FLUSH);
        if(rc != Z_OK && rc != Z_STREAM_END && rc != Z_BUF_ERROR) return 1;
        k = sizeof(o) - x->z.avail_out;
        if(x->ecrit + k > x->max) return 1;
        if(k > 0 && (int)fwrite(o, 1, k, x->f) != k) { x->disque = 1; return 1; }
        sha256Ajouter(&x->sha, o, k); x->ecrit += k;
        if(rc == Z_STREAM_END) x->fini = 1;
        if(rc == Z_BUF_ERROR) break;
    } while(x->z.avail_in > 0 || x->z.avail_out == 0);
    return 0;
}
/* 0, -1 : réseau ou fichier abîmé, -2 : écriture impossible */
static int prendre(Connexion *c, const Fichier *x, const char *vers) {
    char t[340];
    unsigned char h[32];
    Flux flux;
    int code, bon;
    long avant;
    snprintf(t, sizeof(t), "%s.tmp", vers);
    memset(&flux, 0, sizeof(flux));
    if((flux.f = fopen(t, "wb")) == NULL) return -2;
    if(inflateInit2(&flux.z, 15 + 16) != Z_OK) { fclose(flux.f); unlink(t); return -1; }
    flux.max = x->taille; sha256Debut(&flux.sha);
    pthread_mutex_lock(&verrou); avant = vue.recu; pthread_mutex_unlock(&verrou);
    code = httpsDemander(c, x->url, NULL, NULL, decompresser, &flux);
    inflateEnd(&flux.z);
    sha256Fin(&flux.sha, h);
    bon = code == 200 && flux.fini && flux.ecrit == x->taille && memcmp(h, x->sha, 32) == 0;
    if(fflush(flux.f) != 0 || fsync(fileno(flux.f)) != 0) flux.disque = 1;
    if(fclose(flux.f) != 0) flux.disque = 1;
    if(bon && !flux.disque && rename(t, vers) == 0) return 0;
    unlink(t);
    pthread_mutex_lock(&verrou); vue.recu = avant; pthread_mutex_unlock(&verrou);
    return flux.disque || bon ? -2 : -1;
}
#ifdef MAJ_PLACE
long long MAJ_PLACE(const char *dossier);
#else
#define MAJ_PLACE placeLibre
static long long placeLibre(const char *dossier) {
    struct statvfs s;
    return statvfs(dossier, &s) == 0 ? (long long)s.f_bavail * s.f_frsize : -1;
}
#endif
static void installer(Connexion *c) {
    MajJournal j;
    char d[320], n[320], version[24], texte[32], erreur[320];
    long long faut = MARGE, libre;
    int i, essai, rc = 0, deja[sizeof(maj_destinations) / sizeof(*maj_destinations)];
    if(majJournalLire(racine, &j) == 0 && strcmp(j.etat, "pret") != 0) { montrer(MAJ_NOUVELLE, "La version en cours n'est pas encore confirmée : réessayez."); return; }
    pthread_mutex_lock(&verrou); snprintf(version, sizeof(version), "%s", vue.version); vue.recu = 0; pthread_mutex_unlock(&verrou);
    snprintf(d, sizeof(d), "%s/maj", racine); mkdir(racine, 0777); mkdir(d, 0777);
    majOublier(racine);
    for(i = 0; i < MAJ_NB; i++) { majAttente(n, sizeof(n), racine, maj_destinations[i], "anc"); unlink(n); }     /* ceux de la fois d'avant */
    for(i = 0; i < nfichiers && !arret; i++) {
        majAttente(n, sizeof(n), racine, maj_destinations[fichiers[i].dest], "nv");
        deja[i] = fichiers[i].changer && pareil(n, &fichiers[i]);        /* reçu avant une interruption */
        if(fichiers[i].changer && !deja[i]) faut += fichiers[i].taille;
        if(deja[i]) { pthread_mutex_lock(&verrou); vue.recu += fichiers[i].compresse; pthread_mutex_unlock(&verrou); }
    }
    libre = MAJ_PLACE(d);
    if(!arret && libre >= 0 && libre < faut) {
        snprintf(erreur, sizeof(erreur), _T("Pas assez de place libre : il faut %lld Mo."), (faut + (1 << 20) - 1) >> 20);
        montrer(MAJ_NOUVELLE, erreur); return;
    }
    for(i = 0; i < nfichiers && !arret && rc == 0; i++) {
        if(!fichiers[i].changer || deja[i]) continue;
        majAttente(n, sizeof(n), racine, maj_destinations[fichiers[i].dest], "nv");
        for(essai = 0; essai < 3 && !arret; essai++) if((rc = prendre(c, &fichiers[i], n)) != -1) break;
    }
    if(arret) { montrer(MAJ_NOUVELLE, ""); return; }
    if(rc != 0) { montrer(MAJ_NOUVELLE, rc == -2 ? "Écriture impossible : vérifiez la place libre de la console." : "Téléchargement interrompu ou fichier abîmé. Rien n'a été changé."); return; }
    /* tout est là : le journal, qui fait foi */
    memset(&j, 0, sizeof(j));
    strcpy(j.etat, "pret"); snprintf(j.version, sizeof(j.version), "%s", version);
    for(i = 0; i < nfichiers; i++) if(fichiers[i].changer) { j.f[j.nb].dest = fichiers[i].dest; j.f[j.nb].taille = fichiers[i].taille; j.nb++; }
    snprintf(texte, sizeof(texte), "%s", version);
    majAttente(n, sizeof(n), racine, "maj_version", "nv");
    j.f[j.nb].dest = majDestination("maj_version"); j.f[j.nb].taille = strlen(texte); j.nb++;
    if(majEcrire(n, texte) != 0 || majJournalEcrire(racine, &j) != 0) { montrer(MAJ_NOUVELLE, "Écriture impossible : vérifiez la place libre de la console."); return; }
    snprintf(d, sizeof(d), "%s/maj/echec", racine); unlink(d);
    montrer(MAJ_PRETE, "");
    printf("maj: version %s prete\n", version);
}

static void *fil(void *quoi) {
    Connexion *c = httpsOuvrir();
    if(c != NULL) {
        httpsFiltre(c, permis);
        jeton(c);
        if(quoi) installer(c); else chercher(c);
        httpsFermer(c);
    } else if(quoi) montrer(MAJ_NOUVELLE, "Plus de mémoire");
    __sync_synchronize(); occupe = 0;
    return NULL;
}
static void demarrer(int installation) {
    pthread_t f;
    pthread_attr_t at;
    MajVue v;
    if(debugActif(racine)) return;      /* les mises à jour concernent la version normale */
    majVoir(&v);
    if(occupe || (installation && v.etat != MAJ_NOUVELLE) || (!installation && v.etat == MAJ_PRETE)) return;
    occupe = 1; arret = 0;
    if(installation) montrer(MAJ_ENCOURS, "");
    pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 20); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if(pthread_create(&f, &at, fil, installation ? &vue : NULL) != 0) { occupe = 0; if(installation) montrer(MAJ_NOUVELLE, "Plus de mémoire"); }
    pthread_attr_destroy(&at);
}
void majVerifier(void) { demarrer(0); }
void majInstaller(void) { if(occupe) return; doffice = 0; demarrer(1); }
/* Mise en place sans rien demander : une seule fois par version, sinon une mise en place impossible redémarrerait sans fin. */
int majRedemarrerSeul(void) {
    char f[300], t[24];
    MajVue v;
    majVoir(&v);
    if(v.etat != MAJ_PRETE || !v.automatique) return 0;
    snprintf(f, sizeof(f), "%s/maj_vue.txt", racine);
    majLireTexte(f, t, sizeof(t));
    t[strcspn(t, "\r\n")] = 0;
    if(strcmp(t, v.version) == 0 || majEcrire(f, v.version) != 0) return 0;
    return 1;
}
void majTour(int libre, int jeu) {
    MajVue v;
    if(occupe) { if(jeu || (doffice && !libre)) arret = 1; return; }
    if(!libre || jeu) return;
    majVoir(&v);
    if(v.etat == MAJ_NOUVELLE && v.automatique && !v.ratee && !v.erreur[0]) { doffice = 1; demarrer(1); }
}
