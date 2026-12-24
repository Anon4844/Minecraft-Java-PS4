/* Mise en place d'une mise à jour téléchargée, et retour en arrière. Partagé par le chargeur du PKG (ssh/chargeur.c),
 * qui échange les fichiers avant de rien charger, et par le launcher (maj.c), qui les prépare.
 *
 * Tout tient dans le journal racine/maj/etat : « état version », puis une ligne « ancien taille destination » par fichier.
 *   pret     tout est téléchargé et vérifié dans racine/maj/
 *   bascule  échange en cours : repris là où il s'est arrêté
 *   essai    échange fait, la nouvelle version n'a pas encore montré qu'elle démarre
 *   retour   retour à l'ancienne en cours
 * Une coupure à tout moment laisse, au démarrage suivant, l'ancienne version entière ou la nouvelle entière. */
#ifndef BASCULE_H
#define BASCULE_H
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Liste fermée de ce qu'une mise à jour peut remplacer, sous /data/mcps4 : aucun chemin ne vient du réseau. */
static const char *const maj_destinations[] = {
    "nouveau.elf", "java17.elf", "java17m.elf", "java21.elf", "java21m.elf", "java25.elf", "java25m.elf",
    "launcher/ps4/ps4.jar", "launcher/ps4/ps4-allegement.jar", "launcher/ps4/ps4-allegement-fabric.jar", "launcher/ps4/lwjgl-ps4.jar",
    "launcher/ps4/lwjgl-3.2.2.jar", "launcher/ps4/lwjgl3-glfw.jar", "launcher/ps4/lwjgl3-recent.jar", "launcher/ps4/nashorn.jar", "launcher/ps4/zipfs.jar",
    "maj_version" };                    /* la version en place, écrite par le launcher */
#define MAJ_NB ((int)(sizeof(maj_destinations) / sizeof(*maj_destinations)))

#ifndef BASCULE_COUPURE
#define BASCULE_COUPURE()               /* les essais sur PC y coupent le courant */
#endif

typedef struct { char etat[8], version[24]; int nb; struct { int dest, ancien; long taille; } f[sizeof(maj_destinations) / sizeof(*maj_destinations)]; } MajJournal;

static inline int majDestination(const char *d) {
    int i;
    for(i = 0; i < MAJ_NB; i++) if(strcmp(maj_destinations[i], d) == 0) return i;
    return -1;
}
/* « 01.00 », « 1.2.3 » : des nombres séparés par des points, et rien d'autre. */
static inline int majVersionValide(const char *v) {
    int chiffres = 0, points = 0;
    for(; *v; v++) {
        if(*v >= '0' && *v <= '9') { if(++chiffres > 6) return 0; }
        else if(*v == '.' && chiffres && ++points < 4) chiffres = 0;
        else return 0;
    }
    return chiffres > 0;
}
static inline int majComparer(const char *a, const char *b) {
    while(*a || *b) {
        long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
        if(x != y) return x < y ? -1 : 1;
        if(*a == '.') a++; else if(*a) break;
        if(*b == '.') b++; else if(*b) break;
    }
    return 0;
}
/* racine/maj/<destination, « / » devenu « _ »>.suffixe : « nv » le nouveau, « anc » l'ancien. */
static inline void majAttente(char *o, int max, const char *racine, const char *dest, const char *suffixe) {
    char *p;
    int n = snprintf(o, max, "%s/maj/", racine);
    snprintf(o + n, max - n, "%s.%s", dest, suffixe);
    for(p = o + n; *p; p++) if(*p == '/') *p = '_';
}
static inline int majExiste(const char *f) { struct stat s; return stat(f, &s) == 0; }
/* Version Debug : un second jeu de programmes dans racine/debug/, à côté de la version normale, jamais fourni ni remplacé
 * par une mise à jour. Le réglage « Version Debug » du launcher pose debug.actif ; le chargeur l'ôte si elle ne démarre pas. */
static inline int debugPresent(const char *racine) { char f[300]; snprintf(f, sizeof(f), "%s/debug/nouveau.elf", racine); return majExiste(f); }
static inline int debugActif(const char *racine) { char f[300]; snprintf(f, sizeof(f), "%s/debug.actif", racine); return majExiste(f) && debugPresent(racine); }
static inline int debugRegler(const char *racine, int oui) {
    char f[300];
    int fd;
    snprintf(f, sizeof(f), "%s/debug.actif", racine);
    if(!oui) return !majExiste(f) || unlink(f) == 0 ? 0 : -1;
    if((fd = open(f, O_WRONLY | O_CREAT, 0666)) < 0) return -1;
    return close(fd);
}
/* Écrit à côté, force sur le disque, puis renomme : le fichier est l'ancien ou le nouveau, jamais à moitié. */
static inline int majEcrire(const char *f, const char *texte) {
    char t[320];
    int fd, n = strlen(texte), bon;
    snprintf(t, sizeof(t), "%s.tmp", f);
    if((fd = open(t, O_WRONLY | O_CREAT | O_TRUNC, 0666)) < 0) return -1;
    bon = write(fd, texte, n) == n && fsync(fd) == 0;
    bon &= close(fd) == 0;
    BASCULE_COUPURE();
    if(!bon || rename(t, f) != 0) { unlink(t); return -1; }
    BASCULE_COUPURE();
    return 0;
}
static inline int majLireTexte(const char *f, char *o, int max) {
    int fd = open(f, O_RDONLY), n;
    o[0] = 0;
    if(fd < 0) return -1;
    n = read(fd, o, max - 1); close(fd);
    if(n < 0) return -1;
    o[n] = 0;
    return n;
}
static inline int majJournalLire(const char *racine, MajJournal *j) {
    char f[300], t[2048], *l, *suite;
    memset(j, 0, sizeof(*j));
    snprintf(f, sizeof(f), "%s/maj/etat", racine);
    if(majLireTexte(f, t, sizeof(t)) <= 0 || (suite = strchr(t, '\n')) == NULL) return -1;
    *suite++ = 0;
    if(sscanf(t, "%7s %23s", j->etat, j->version) != 2 || !majVersionValide(j->version)) return -1;
    for(l = suite; *l && (suite = strchr(l, '\n')) != NULL; l = suite) {
        int ancien; long taille; char d[64];
        *suite++ = 0;
        if(j->nb >= MAJ_NB || sscanf(l, "%d %ld %63s", &ancien, &taille, d) != 3 || majDestination(d) < 0) return -1;
        j->f[j->nb].dest = majDestination(d); j->f[j->nb].ancien = ancien != 0; j->f[j->nb].taille = taille; j->nb++;
    }
    return j->nb > 0 ? 0 : -1;
}
static inline int majJournalEcrire(const char *racine, const MajJournal *j) {
    char f[300], t[2048];
    int i, n = snprintf(t, sizeof(t), "%s %s\n", j->etat, j->version);
    for(i = 0; i < j->nb; i++) n += snprintf(t + n, sizeof(t) - n, "%d %ld %s\n", j->f[i].ancien, j->f[i].taille, maj_destinations[j->f[i].dest]);
    snprintf(f, sizeof(f), "%s/maj/etat", racine);
    return majEcrire(f, t);
}
static inline void majOublier(const char *racine) {
    char f[300];
    snprintf(f, sizeof(f), "%s/maj/etat", racine);
    unlink(f);
}
/* Remet les anciens fichiers, et retient que cette version n'a pas démarré. Peut être repris après une coupure. */
static inline void majRetour(const char *racine) {
    MajJournal j;
    char d[300], a[300];
    int i, rates = 0;
    if(majJournalLire(racine, &j) != 0 || (strcmp(j.etat, "essai") != 0 && strcmp(j.etat, "bascule") != 0 && strcmp(j.etat, "retour") != 0)) return;
    strcpy(j.etat, "retour");
    majJournalEcrire(racine, &j);
    for(i = 0; i < j.nb; i++) {
        snprintf(d, sizeof(d), "%s/%s", racine, maj_destinations[j.f[i].dest]);
        majAttente(a, sizeof(a), racine, maj_destinations[j.f[i].dest], "anc");
        BASCULE_COUPURE();
        if(!j.f[i].ancien) { if(majExiste(d) && unlink(d) != 0) rates++; }
        else if(majExiste(a) && rename(a, d) != 0) rates++;
    }
    if(rates) return;                   /* on recommencera au prochain démarrage */
    snprintf(d, sizeof(d), "%s/maj/echec", racine); majEcrire(d, j.version);
    snprintf(d, sizeof(d), "%s/nouveau.essai", racine); unlink(d);
    snprintf(d, sizeof(d), "%s/affichage.essai", racine); unlink(d);      /* l'ancienne version retrouve l'écran */
    BASCULE_COUPURE();
    majOublier(racine);
}
/* Au démarrage, avant de rien charger. paquet : version du PKG installé. 1 : une nouvelle version vient d'être mise en
 * place, à essayer. */
static inline int majBasculer(const char *racine, const char *paquet) {
    MajJournal j;
    struct stat s;
    char d[300], n[300], a[300], v[32];
    int i;
    if(majJournalLire(racine, &j) != 0) { majOublier(racine); return 0; }
    if(strcmp(j.etat, "essai") == 0 || strcmp(j.etat, "retour") == 0) { majRetour(racine); return 0; }     /* pas confirmée */
    if(strcmp(j.etat, "pret") == 0) {
        snprintf(d, sizeof(d), "%s/maj_version", racine);
        majLireTexte(d, v, sizeof(v));
        if(majComparer(j.version, paquet) <= 0 || (v[0] && majComparer(j.version, v) <= 0)) { majOublier(racine); return 0; }
        for(i = 0; i < j.nb; i++) {
            majAttente(n, sizeof(n), racine, maj_destinations[j.f[i].dest], "nv");
            if(stat(n, &s) != 0 || (long)s.st_size != j.f[i].taille) { majOublier(racine); return 0; }
        }
        snprintf(d, sizeof(d), "%s/launcher", racine); mkdir(d, 0777);
        snprintf(d, sizeof(d), "%s/launcher/ps4", racine); mkdir(d, 0777);
        for(i = 0; i < j.nb; i++) {
            snprintf(d, sizeof(d), "%s/%s", racine, maj_destinations[j.f[i].dest]);
            majAttente(a, sizeof(a), racine, maj_destinations[j.f[i].dest], "anc");
            unlink(a);                  /* rien d'échangé encore : un reste d'une autre mise à jour */
            j.f[i].ancien = majExiste(d);
        }
        strcpy(j.etat, "bascule");
        if(majJournalEcrire(racine, &j) != 0) return 0;
    }
    if(strcmp(j.etat, "bascule") != 0) { majOublier(racine); return 0; }
    for(i = 0; i < j.nb; i++) {
        snprintf(d, sizeof(d), "%s/%s", racine, maj_destinations[j.f[i].dest]);
        majAttente(n, sizeof(n), racine, maj_destinations[j.f[i].dest], "nv");
        majAttente(a, sizeof(a), racine, maj_destinations[j.f[i].dest], "anc");
        if(!majExiste(n)) { if(majExiste(d)) continue; majRetour(racine); return 0; }
        BASCULE_COUPURE();
        if(j.f[i].ancien && !majExiste(a) && rename(d, a) != 0) { majRetour(racine); return 0; }
        BASCULE_COUPURE();
        if(rename(n, d) != 0) { majRetour(racine); return 0; }
    }
    strcpy(j.etat, "essai");
    if(majJournalEcrire(racine, &j) != 0) { majRetour(racine); return 0; }
    snprintf(d, sizeof(d), "%s/nouveau.essai", racine); unlink(d);
    return 1;
}
/* La version en cours montre son écran : si c'est celle qu'on essayait, elle est adoptée. */
static inline void majConfirmer(const char *racine, const char *version) {
    MajJournal j;
    char f[300];
    if(majJournalLire(racine, &j) != 0 || strcmp(j.etat, "essai") != 0 || majComparer(j.version, version) != 0) return;
    majOublier(racine);
    snprintf(f, sizeof(f), "%s/maj/echec", racine); unlink(f);
    snprintf(f, sizeof(f), "%s/nouveau.essai", racine); unlink(f);
}
#endif
