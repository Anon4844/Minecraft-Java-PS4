/* Côté PS4. Seule libkernel est liée (résolue par depart.c) ; le reste est demandé au besoin.
 * On tourne dans le processus choisi par BinLoader : pas de gestionnaire de signaux, pas de
 * variables par thread, pas de tas partagé. */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include "commun.h"

int *__error(void);
#undef d_fileno                 /* dirent.h le renomme à tort : le champ de bits/dirent.h garde ce nom */
int sysctl(const int *name, unsigned int n, void *old, size_t *oldlen, const void *new, size_t newlen);
int sceKernelSendNotificationRequest(int device, void *req, size_t size, int blocking);
int sceKernelGetSystemSwVersion(void *v);
int sceKernelGetProcessName(int pid, char *out);
int sceKernelGetAppInfo(int pid, void *info);
int sceKernelLoadStartModule(const char *path, size_t argc, const void *argv, unsigned flags, const void *opt, int *res);
int sceKernelDlsym(int module, const char *name, void **addr);

/* musl (pour les en-têtes) : errno est celui du système */
int *__errno_location(void) { return __error(); }
int *___errno_location(void) { return __error(); }       /* nom interne de la même dans libc.a */

time_t time(time_t *t) {
    struct timeval tv = { 0, 0 };
    gettimeofday(&tv, NULL);
    if(t != NULL) *t = tv.tv_sec;
    return tv.tv_sec;
}

/* Ce que wolfSSL et wolfSSH attendent d'une libc et que libkernel n'a pas. */
void *malloc(size_t n) { return memAllouer(n); }
void free(void *p) { memRendre(p); }
void *calloc(size_t n, size_t t) {
    void *p = t != 0 && n > (size_t)-1 / t ? NULL : memAllouer(n * t);
    if(p != NULL) memset(p, 0, n * t);
    return p;
}
void *realloc(void *p, size_t n) { return memRetailler(p, n); }
char *ps4_getcwd(char *buf, size_t n) { snprintf(buf, n, "%s", RACINE); return buf; }     /* pas de dossier courant : la racine sftp */
int chown(const char *p, uid_t u, gid_t g) { *__error() = EPERM; return -1; }
int fchown(int fd, uid_t u, gid_t g) { *__error() = EPERM; return -1; }
int remove(const char *p) { return unlink(p) == 0 || rmdir(p) == 0 ? 0 : -1; }
int printf(const char *fmt, ...) { return 0; }
/* vsnprintf de musl tirerait sinon la langue courante, rangée dans le fil (%fs) */
char *strerror(int e) { return "erreur"; }
int wctomb(char *s, wchar_t c) { return -1; }

/* dates des listes sftp, en temps universel (calcul des jours civils) */
struct tm *gmtime_r(const time_t *t, struct tm *r) {
    long s = *t < 0 ? 0 : (long)*t, j = s / 86400, z = j + 719468, ere = z / 146097, je = z - ere * 146097;
    long ae = (je - je / 1460 + je / 36524 - je / 146096) / 365, ja = je - (365 * ae + ae / 4 - ae / 100), mp = (5 * ja + 2) / 153;
    int mois = mp < 10 ? mp + 3 : mp - 9, an = ae + ere * 400 + (mois <= 2);
    static const short avant[] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    memset(r, 0, sizeof(*r));
    r->tm_sec = s % 60; r->tm_min = s / 60 % 60; r->tm_hour = s / 3600 % 24;
    r->tm_mday = ja - (153 * mp + 2) / 5 + 1; r->tm_mon = mois - 1; r->tm_year = an - 1900;
    r->tm_wday = (j + 4) % 7;
    r->tm_yday = avant[mois - 1] + r->tm_mday - 1 + (mois > 2 && an % 4 == 0 && (an % 100 != 0 || an % 400 == 0));
    return r;
}
struct tm *localtime_r(const time_t *t, struct tm *r) { return gmtime_r(t, r); }
struct tm *gmtime(const time_t *t) { static struct tm r; return gmtime_r(t, &r); }

/* libkernel n'a pas opendir : getdents, disposition FreeBSD 9 (celle de struct dirent). */
struct __dirstream { int fd, pos, fin; char buf[0x10000]; };
DIR *opendir(const char *path) {
    struct stat s;
    DIR *d;
    int fd = open(path, O_RDONLY);
    if(fd < 0) return NULL;
    if(fstat(fd, &s) != 0 || !S_ISDIR(s.st_mode)) { close(fd); *__error() = ENOTDIR; return NULL; }
    if((d = memAllouer(sizeof(*d))) == NULL) { close(fd); return NULL; }
    d->fd = fd; d->pos = d->fin = 0;
    return d;
}
struct dirent *readdir(DIR *d) {
    for(;;) {
        struct dirent *e;
        if(d->pos >= d->fin) {
            d->fin = getdents(d->fd, (struct dirent *)d->buf, sizeof(d->buf)); d->pos = 0;
            if(d->fin <= 0) { d->fin = 0; return NULL; }
        }
        e = (struct dirent *)(d->buf + d->pos);
        if(e->d_reclen == 0) return NULL;
        d->pos += e->d_reclen;
        if(e->d_fileno != 0) return e;
    }
}
int closedir(DIR *d) { int rc = close(d->fd); memRendre(d); return rc; }

/* comme ps4/ssh/ssh_ps4.c : sans hasard de qualité, pas de SSH */
int ps4Seed(unsigned char *out, unsigned int n) {
    int fd = open("/dev/urandom", O_RDONLY);
    if(fd >= 0) {
        while(n > 0) {
            ssize_t k = read(fd, out, n);
            if(k <= 0) break;
            out += k; n -= k;
        }
        close(fd);
    }
    while(n > 0) {
        int name[2] = { 1, 37 };        /* CTL_KERN, KERN_ARND */
        size_t k = n > 64 ? 64 : n;
        if(sysctl(name, 2, out, &k, NULL, 0) != 0 || k == 0) { journal("pas de source de hasard\n"); return -1; }
        out += k; n -= k;
    }
    return 0;
}

void journal(const char *fmt, ...) {
    char b[512];
    va_list ap;
    int n, fd;
    va_start(ap, fmt); n = vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
    if(n <= 0 || (fd = open(DOSSIER "/journal.txt", O_WRONLY | O_CREAT | O_APPEND, 0600)) < 0) return;
    write(fd, b, n < (int)sizeof(b) ? n : (int)sizeof(b) - 1);
    close(fd);
}

void sysNotifier(const char *text) {
    struct { int type, req, prio, msg, target, user, u1, u2, app, err, u3; unsigned char icon; char message[1024], uri[1024], unk[1024]; } r;
    memset(&r, 0, sizeof(r));
    r.target = -1;
    snprintf(r.message, sizeof(r.message), "%s", text);
    sceKernelSendNotificationRequest(0, &r, sizeof(r), 0);
}

void sysPreparerSocket(int fd) {
    int one = 1;
    if(setsockopt(fd, SOL_SOCKET, 0x0800, &one, sizeof(one)) != 0) journal("SO_NOSIGPIPE refuse (%d)\n", *__error());
}

long sysMaintenant(void) { return time(NULL); }

static long depuis;

static void processus(char *out, size_t n) {
    char nom[64] = "";
    if(sceKernelGetProcessName(getpid(), nom) != 0) strcpy(nom, "?");
    snprintf(out, n, "processus %.40s, pid %d, uid %d", nom, (int)getpid(), (int)getuid());
}

void sysEtat(char *out, size_t n) {
    struct { size_t size; char text[0x1C]; unsigned int v; } sw;
    struct timespec t = { 0, 0 };
    char p[128];
    memset(&sw, 0, sizeof(sw)); sw.size = sizeof(sw);
    sceKernelGetSystemSwVersion(&sw);
    clock_gettime(5, &t);       /* CLOCK_UPTIME de FreeBSD */
    processus(p, sizeof(p));
    snprintf(out, n, "logiciel systeme %.27s (0x%08x)\nconsole en marche depuis %ld s, ce serveur depuis %ld s\n%s\n",
             sw.text, sw.v, (long)t.tv_sec, sysMaintenant() - depuis, p);
}

/* bibliothèque du système chargée à la demande */
static void *fonction(const char *lib, const char *nom) {
    char path[128];
    void *p = NULL;
    int m;
    snprintf(path, sizeof(path), "/system/common/lib/%s", lib);
    m = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
    if(m < 0) m = sceKernelLoadStartModule(lib, 0, NULL, 0, NULL, NULL);
    if(m < 0) { journal("%s : 0x%x\n", lib, m); return NULL; }
    return sceKernelDlsym(m, nom, &p) == 0 ? p : NULL;
}

/* Utilisateur connecté. Le service peut refuser de répondre dans ce processus : on prend alors le compte de la console
 * dont le dossier (/user/home/<numéro en hexadécimal>) a servi en dernier. */
static int utilisateur(int *user) {
    int (*init)(void *) = (int (*)(void *))fonction("libSceUserService.sprx", "sceUserServiceInitialize");
    static const char *const noms[] = { "sceUserServiceGetForegroundUser", "sceUserServiceGetInitialUser" };
    int prio = 256, rc = -1, i;
    DIR *d;
    struct dirent *e;
    time_t recent = 0;
    if(init != NULL) { rc = init(NULL); if(rc != 0) rc = init(&prio); journal("service utilisateur : 0x%x\n", rc); }
    for(i = 0; i < 2; i++) {
        int (*qui)(int *) = (int (*)(int *))fonction("libSceUserService.sprx", noms[i]);
        if(qui != NULL && (rc = qui(user)) == 0 && *user > 0) return 0;
        journal("%s : 0x%x\n", noms[i], rc);
    }
    if((d = opendir("/user/home")) == NULL) return rc;
    while((e = readdir(d)) != NULL) {
        char p[64], *fin;
        struct stat st;
        unsigned long n = strtoul(e->d_name, &fin, 16);
        if(strlen(e->d_name) != 8 || *fin != 0) continue;
        snprintf(p, sizeof(p), "/user/home/%s", e->d_name);
        if(stat(p, &st) == 0 && st.st_mtime >= recent) { recent = st.st_mtime; *user = (int)n; rc = 0; }
    }
    closedir(d);
    journal("compte retenu : 0x%x\n", *user);
    return rc;
}

/* 1 : introuvable ou refusé (le code est donné tel quel). */
int sysLancer(const char *titre, char *out, size_t n) {
    struct { uint32_t size, user, opt; uint64_t crash; uint32_t flag; } param;   /* LncAppParam (OpenOrbis) */
    int (*lncInit)(void) = (int (*)(void))fonction("libSceSystemService.sprx", "sceLncUtilInitialize");
    int (*lancer)(const char *, const char **, void *) =
        (int (*)(const char *, const char **, void *))fonction("libSceSystemService.sprx", "sceLncUtilLaunchApp");
    const char *argv[] = { NULL };
    int user = -1, rc;
    if(lancer == NULL) lancer = (int (*)(const char *, const char **, void *))fonction("libSceSystemService.sprx", "sceSystemServiceLaunchApp");
    if(lancer == NULL) { snprintf(out, n, "fonctions de lancement indisponibles dans ce processus"); return 1; }
    if((rc = utilisateur(&user)) != 0) { snprintf(out, n, "utilisateur courant introuvable : 0x%x", rc); return 1; }
    if(lncInit != NULL) lncInit();
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param); param.user = user;
    rc = lancer(titre, argv, &param);
    journal("lancement de %s : 0x%x\n", titre, rc);
    if(rc < 0) { snprintf(out, n, "refuse par le systeme : 0x%x", rc); return 1; }
    snprintf(out, n, "demande acceptee (0x%x), verifier avec « tourne »", rc);
    return 0;
}

/* Parcourt les processus : sceKernelGetAppInfo donne le titre de chacun. */
static int appTrouvee;          /* numéro d'application du dernier sysTourne positif */
int sysTourne(const char *titre) {
    int name[4] = { 1, 14, 8, 0 };      /* CTL_KERN, KERN_PROC, KERN_PROC_PROC */
    size_t len = 0, pos;
    char *buf;
    int trouve = 0, lus = 0;
    if(sysctl(name, 3, NULL, &len, NULL, 0) != 0 || len == 0) return -1;
    len += len / 4;
    if((buf = memAllouer(len)) == NULL) return -1;
    if(sysctl(name, 3, buf, &len, NULL, 0) != 0) { memRendre(buf); return -1; }
    for(pos = 0; pos + 76 <= len && !trouve; ) {
        int taille = *(int *)(buf + pos), pid = *(int *)(buf + pos + 72);      /* ki_structsize, ki_pid */
        struct { int app, unk; char pad[4]; int type; char titre[10]; char reste[0x2E]; char marge[128]; } info;
        if(taille <= 0) break;
        memset(&info, 0, sizeof(info));
        if(sceKernelGetAppInfo(pid, &info) == 0) { lus++; if(strncmp(info.titre, titre, 10) == 0) { trouve = pid; appTrouvee = info.app; } }
        pos += taille;
    }
    memRendre(buf);
    return trouve ? trouve : lus ? 0 : -1;
}

/* Ferme l'application comme le ferait le menu de la console ; rien si elle ne tourne pas. */
int sysFermer(const char *titre, char *out, size_t n) {
    int (*lncInit)(void) = (int (*)(void))fonction("libSceSystemService.sprx", "sceLncUtilInitialize");
    int (*tuer)(int, int, int, int) = (int (*)(int, int, int, int))fonction("libSceSystemService.sprx", "sceSystemServiceKillApp");
    int rc = sysTourne(titre);
    if(rc <= 0) { snprintf(out, n, rc < 0 ? "impossible a savoir" : "ne tourne pas"); return rc < 0; }
    if(tuer == NULL) { snprintf(out, n, "fonction de fermeture indisponible dans ce processus"); return 1; }
    if(lncInit != NULL) lncInit();
    rc = tuer(appTrouvee, -1, 0, 0);
    journal("fermeture de %s (application 0x%x) : 0x%x\n", titre, appTrouvee, rc);
    snprintf(out, n, rc < 0 ? "refuse par le systeme : 0x%x" : "fermeture demandee (0x%x)", rc);
    return rc < 0;
}

/* Notre application figée : SIGKILL, et l'attente de ses fils (champ ki_wmesg de FreeBSD 9), pour savoir ce qui bloque. */
int sysTuer(char *out, size_t n) {
    int pid = sysTourne(TITRE), name[4] = { 1, 14, 1, pid }, k = 0;     /* KERN_PROC_PID, avec les fils : 1 | 0x10 */
    char *buf; size_t len = 0, pos;
    if(pid <= 0) { snprintf(out, n, "ne tourne pas"); return 1; }
    name[2] = 1 | 0x10;
    if(sysctl(name, 4, NULL, &len, NULL, 0) == 0 && len && (buf = memAllouer(len += len / 4)) != NULL) {
        if(sysctl(name, 4, buf, &len, NULL, 0) == 0) for(pos = 0; pos + 500 <= len; ) {
            int taille = *(int *)(buf + pos), i;
            char t[1200]; int j = 0;
            if(taille <= 0) break;
            for(i = 300; i < taille - 1 && i < 700 && j < 1000; i++) { unsigned char c = buf[pos + i]; if(c > 32 && c < 127) t[j++] = c; else if(j && t[j - 1] != ' ') t[j++] = ' '; }
            t[j] = 0; if(k++ < 40) journal("fil : %s\n", t);
            pos += taille;
        }
        memRendre(buf);
    }
    k = kill(pid, 9);
    snprintf(out, n, "SIGKILL a %d : %d, errno %d", pid, k, k ? errno : 0); journal("%s\n", out);
    return k != 0;
}

/* Application que le système croit encore ouverte alors que son processus n'existe plus : la clore par son numéro, si c'est la nôtre. */
int sysClore(char *out, size_t n) {
    static const char lib[] = "libSceSystemService.sprx";
    int (*init)(void) = (int (*)(void))fonction(lib, "sceLncUtilInitialize");
    int (*grande)(void) = (int (*)(void))fonction(lib, "sceSystemServiceGetAppIdOfBigApp");
    int (*nom)(int, char *) = (int (*)(int, char *))fonction(lib, "sceLncUtilGetAppTitleId");
    int (*forcer)(int) = (int (*)(int))fonction(lib, "sceLncUtilForceKillApp");
    char t[64] = "";
    int id, rc;
    if(init) init();
    if(!grande) { snprintf(out, n, "fonction absente"); return 1; }
    id = grande(); rc = id > 0 && nom ? nom(id, t) : -1; t[sizeof(t) - 1] = 0;
    journal("application ouverte : 0x%x, titre %s (0x%x), nom %d, forcer %d\n", id, t, rc, nom != NULL, forcer != NULL);
    if(id <= 0) { snprintf(out, n, "aucune application ouverte (0x%x)", id); return 1; }
    if(sysTourne(TITRE) > 0 && appTrouvee == id) snprintf(t, sizeof(t), "%s", TITRE);      /* le nom manque quand elle se ferme mal */
    if(strcmp(t, TITRE) != 0) { snprintf(out, n, "application 0x%x : %s, pas la notre", id, t); return 1; }
    if(!forcer) {       /* selon le firmware */
        static const char *const autres[] = { "sceLncUtilKillApp", "sceLncUtilKillAppWithReason", "sceLncUtilKillLocalProcess", "sceSystemServiceKillLocalProcess", "sceLncUtilSuspendApp", "sceLncUtilResumeApp", "sceLncUtilGetAppStatus", "sceApplicationInitialize", "sceApplicationKill", "sceApplicationForceKill" };
        unsigned i; size_t m = snprintf(out, n, "application 0x%x a nous ;", id);
        for(i = 0; i < sizeof(autres) / sizeof(*autres); i++) { int (*f)(int, int, int, int) = (int (*)(int, int, int, int))fonction(lib, autres[i]); if(!f) continue;
            m += snprintf(out + m, n - m, " %s", autres[i] + 3); if(i < 2) m += snprintf(out + m, n - m, " (0x%x)", f(id, 0, 0, 0)); }
        journal("%s\n", out); return 1;
    }
    rc = forcer(id); snprintf(out, n, "application 0x%x : 0x%x", id, rc); journal("%s\n", out);
    return rc != 0;
}
/* Notre application restée suspendue (et elle seule, jamais un programme du système) : SIGCONT, 19 sur FreeBSD et non 18 comme dans les en-têtes musl. */
int sysReprendre(char *out, size_t n) {
    int name[4] = { 1, 14, 8, 0 }, vus = 0;
    size_t len = 0, pos; char *buf;
    snprintf(out, n, "aucun processus suspendu");
    if(sysctl(name, 3, NULL, &len, NULL, 0) != 0 || (buf = memAllouer(len += len / 4)) == NULL) return 1;
    if(sysctl(name, 3, buf, &len, NULL, 0) == 0) for(pos = 0; pos + 500 <= len; ) {
        int taille = *(int *)(buf + pos), pid = *(int *)(buf + pos + 72), rc;
        if(taille <= 0) break;
        if(buf[pos + 388] == 4 && strncmp((const char *)buf + pos + 447, "eboot.bin", 10) == 0) { rc = kill(pid, 19); snprintf(out, n, "%.20s (%d) : reprise %d, errno %d", buf + pos + 447, pid, rc, rc ? errno : 0); journal("%s\n", out); vus++; }
        pos += taille;
    }
    memRendre(buf);
    return !vus;
}
void sysProcessus(Sortie *o) {
    int name[4] = { 1, 14, 8, 0 };
    size_t len = 0, pos; char *buf, l[160];
    if(sysctl(name, 3, NULL, &len, NULL, 0) != 0 || (buf = memAllouer(len += len / 4)) == NULL) return;
    if(sysctl(name, 3, buf, &len, NULL, 0) == 0) for(pos = 0; pos + 500 <= len; ) {
        int taille = *(int *)(buf + pos);
        if(taille <= 0) break;
        snprintf(l, sizeof(l), "%d etat %d %.20s | %.9s\n", *(int *)(buf + pos + 72), buf[pos + 388], buf + pos + 447, buf + pos + 428);
        sshWrite(o, l, (int)strlen(l)); pos += taille;
    }
    memRendre(buf);
}

/* GoldHEN (SDK des greffons, MIT) : appel système 500, commande 2 = sortir du bac à sable.
 * Seulement si /data est inaccessible ; aucun décalage noyau de notre côté. */
__attribute__((noinline)) static int liberer(void) {
    static char sauvegarde[512];
    long rc;
    unsigned char err;
    register long a __asm__("rax") = 500;
    __asm__ volatile("syscall; setc %1" : "+a"(a), "=q"(err) : "D"(2L), "S"(sauvegarde) : "rcx", "rdx", "r8", "r9", "r10", "r11", "memory", "cc");
    rc = a;
    return err ? -(int)rc : (int)rc;
}

static int dossierUtilisable(void) {
    int fd;
    mkdir(DOSSIER, 0700);
    fd = open(DOSSIER "/journal.txt", O_WRONLY | O_CREAT | O_APPEND, 0600);
    if(fd < 0) return 0;
    close(fd);
    return 1;
}

static void *tourner(void *unused) {
    serveurTourner();
    sysNotifier("SSH permanent arrete");
    return NULL;
}

/* Appelé par depart.c. Rend la main à BinLoader, le serveur reste dans son fil
 * (BLOQUANT : le garder dans celui de BinLoader, si le processus hôte disparaît au retour). */
int entree(void) {
    char p[128], m[256];
    int jb = 0;
    if(!dossierUtilisable()) { jb = liberer(); dossierUtilisable(); }
    processus(p, sizeof(p));
    if(serveurOuvrir() != 0) {
        snprintf(m, sizeof(m), errno == EADDRINUSE ? "SSH permanent : deja en marche (port %d)" : "SSH permanent : demarrage impossible (port %d)", PORT);
        journal("%s ; %s, errno %d\n", m, p, errno);
        sysNotifier(m);
        return 1;
    }
    depuis = sysMaintenant();
    journal("demarrage : %s, liberation %d\n", p, jb);
    snprintf(m, sizeof(m), "SSH permanent pret, port %d\n%s", PORT, p);
    sysNotifier(m);
#ifdef BLOQUANT
    tourner(NULL);
#else
    {
        pthread_t t;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setstacksize(&attr, 512 * 1024);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        if(pthread_create(&t, &attr, tourner, NULL) != 0) { sysNotifier("SSH permanent : fil refuse"); return 1; }
        pthread_attr_destroy(&attr);
    }
#endif
    return 0;
}
