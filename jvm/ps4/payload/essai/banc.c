/* Banc : exécute sous Linux le vrai code PS4 (depart.c et l'image du serveur), en jouant le noyau
 * et libkernel : constantes et structures FreeBSD 9 traduites ici. Il vérifie le chargement, les
 * relocalisations et toute la logique compilée pour la console ; il ne prouve rien du système PS4
 * lui-même (droits, appels réels, dispositions : elles sont supposées ici comme dans le payload). */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/random.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <unistd.h>

static const char *racine;              /* « /data » du payload = ce dossier */
static const char *chemin(const char *p, char *b) {
    if(strncmp(p, "/data", 5) == 0 && (p[5] == '/' || !p[5])) { snprintf(b, 4096, "%s%s", racine, p + 5); return b; }
    snprintf(b, 4096, "%s/hors_data%s", racine, p);        /* jamais hors du dossier d'essai */
    return b;
}
static __thread int err_bsd;
static long r(long rc) {                /* code d'erreur Linux -> FreeBSD */
    if(rc < 0) {
        int e = errno;
        err_bsd = e == EAGAIN ? 35 : e == EADDRINUSE ? 48 : e == ECONNRESET ? 54 : e == ECONNABORTED ? 53 : e == ENOTEMPTY ? 66 : e;
    }
    return rc;
}
static int *k_error(void) { return &err_bsd; }
static int *k_dlerr;

/* sockets */
struct bsd_sin { uint8_t len, famille; uint16_t port; uint32_t ip; char zero[8]; };
static int k_socket(int d, int t, int p) { return r(socket(d, t, p)); }
static int k_bind(int fd, const struct bsd_sin *a, socklen_t n) {
    struct sockaddr_in s = { .sin_family = a->famille, .sin_port = a->port };
    s.sin_addr.s_addr = htonl(INADDR_LOOPBACK);        /* le banc n'écoute jamais le réseau */
    return r(bind(fd, (void *)&s, sizeof(s)));
}
static int k_accept(int fd, struct bsd_sin *a, socklen_t *n) {
    struct sockaddr_in s;
    socklen_t l = sizeof(s);
    int c = accept(fd, (void *)&s, &l);
    if(c >= 0 && a) { a->len = 16; a->famille = 2; a->port = s.sin_port; a->ip = s.sin_addr.s_addr; *n = 16; }
    return r(c);
}
static int nosigpipe[4096];
static int k_setsockopt(int fd, int niveau, int opt, const void *v, socklen_t n) {
    if(niveau == 0xffff) {
        if(opt == 0x0800) { nosigpipe[fd & 4095] = 1; return 0; }
        if(opt == 0x0004) return r(setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, v, n));
        if(opt == 0x1006) return r(setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, v, n));
    } else if(niveau == 6 && opt == 1) return r(setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, v, n));
    fprintf(stderr, "banc : setsockopt inconnu %d %d\n", niveau, opt);
    err_bsd = 42; return -1;
}
/* comme sur la console : sans SO_NOSIGPIPE, un envoi vers une connexion coupée tue le processus */
static ssize_t k_send(int fd, const void *b, size_t n, int f) { return r(send(fd, b, n, nosigpipe[fd & 4095] ? MSG_NOSIGNAL : 0)); }
static ssize_t k_recv(int fd, void *b, size_t n, int f) { return r(recv(fd, b, n, f)); }
static int k_listen(int fd, int n) { return r(listen(fd, n)); }
static int k_shutdown(int fd, int h) { return r(shutdown(fd, h)); }
static int k_select(int n, fd_set *a, fd_set *b, fd_set *c, struct timeval *t) { return r(select(n, a, b, c, t)); }

/* fichiers */
struct bsd_stat { uint32_t dev, ino; uint16_t mode, nlink; uint32_t uid, gid, rdev; struct timespec a, m, c; int64_t size, blocks; uint32_t blksize, flags, gen, pad; struct timespec b; };
_Static_assert(sizeof(struct bsd_stat) == 120, "struct stat FreeBSD 9");
static int vers(int rc, const struct stat *s, struct bsd_stat *b) {
    if(rc == 0) {
        memset(b, 0, sizeof(*b));
        b->ino = s->st_ino; b->mode = s->st_mode; b->nlink = s->st_nlink; b->uid = s->st_uid; b->gid = s->st_gid;
        b->a = s->st_atim; b->m = s->st_mtim; b->c = s->st_ctim; b->size = s->st_size; b->blocks = s->st_blocks; b->blksize = s->st_blksize;
    }
    return r(rc);
}
static int k_stat(const char *p, struct bsd_stat *b) { char q[4096]; struct stat s; return vers(stat(chemin(p, q), &s), &s, b); }
static int k_lstat(const char *p, struct bsd_stat *b) { char q[4096]; struct stat s; return vers(lstat(chemin(p, q), &s), &s, b); }
static int k_fstat(int fd, struct bsd_stat *b) { struct stat s; return vers(fstat(fd, &s), &s, b); }
static int k_open(const char *p, int f, int mode) {
    char q[4096];
    int l = f & 3;
    if(strcmp(p, "/dev/urandom") == 0) return r(open(p, O_RDONLY));
    if(f & 0x0004) l |= O_NONBLOCK;
    if(f & 0x0008) l |= O_APPEND;
    if(f & 0x0200) l |= O_CREAT;
    if(f & 0x0400) l |= O_TRUNC;
    if(f & 0x0800) l |= O_EXCL;
    return r(open(chemin(p, q), l, mode));
}
static ssize_t k_read(int fd, void *b, size_t n) { return r(read(fd, b, n)); }
static ssize_t k_write(int fd, const void *b, size_t n) { return r(write(fd, b, n)); }
static off_t k_lseek(int fd, off_t o, int w) { return r(lseek(fd, o, w)); }
static int k_close(int fd) { nosigpipe[fd & 4095] = 0; return r(close(fd)); }
static int k_mkdir(const char *p, int m) { char q[4096]; return r(mkdir(chemin(p, q), m)); }
static int k_rmdir(const char *p) { char q[4096]; return r(rmdir(chemin(p, q))); }
static int k_unlink(const char *p) { char q[4096]; return r(unlink(chemin(p, q))); }
static int k_chmod(const char *p, int m) { char q[4096]; return r(chmod(chemin(p, q), m)); }
static int k_fchmod(int fd, int m) { return r(fchmod(fd, m)); }
static int k_rename(const char *a, const char *b) { char q[4096], s[4096]; return r(rename(chemin(a, q), chemin(b, s))); }
static int k_truncate(const char *p, off_t n) { char q[4096]; return r(truncate(chemin(p, q), n)); }
static int k_ftruncate(int fd, off_t n) { return r(ftruncate(fd, n)); }
static int k_utimes(const char *p, const struct timeval *t) { char q[4096]; return r(utimes(chemin(p, q), t)); }
static int k_getdents(int fd, char *out, int n) {       /* linux_dirent64 -> dirent FreeBSD 9 */
    char in[4096];
    long k = syscall(SYS_getdents64, fd, in, sizeof(in)), i = 0;
    int o = 0;
    if(k < 0) return r(-1);
    while(i < k) {
        struct { uint64_t ino; int64_t off; uint16_t reclen; uint8_t type; char name[]; } *d = (void *)(in + i);
        int l = strlen(d->name), t = (8 + l + 1 + 3) & ~3;
        if(o + t > n) break;            /* le tampon du payload (64 Ko) dépasse toujours notre entrée */
        *(uint32_t *)(out + o) = d->ino; *(uint16_t *)(out + o + 4) = t; out[o + 6] = d->type; out[o + 7] = l;
        memcpy(out + o + 8, d->name, l + 1);
        o += t; i += d->reclen;
    }
    return o;
}

/* divers */
static int k_gettimeofday(struct timeval *t, void *z) { return gettimeofday(t, z); }
static int k_clock_gettime(int c, struct timespec *t) { return clock_gettime(c == 5 ? CLOCK_BOOTTIME : CLOCK_REALTIME, t); }
static int k_getpid(void) { return getpid(); }
static int k_getuid(void) { return getuid(); }
static unsigned k_sleep(unsigned s) { return sleep(s); }
static int k_usleep(unsigned u) { return usleep(u); }
static int k_sysctl(const int *n, unsigned l, void *o, size_t *len, const void *neuf, size_t m) {
    if(l == 2 && n[0] == 1 && n[1] == 37) return r(getrandom(o, *len, 0) < 0 ? -1 : 0);
    if(l == 3 && n[0] == 1 && n[1] == 14 && n[2] == 8) {       /* deux faux processus : nous et « MCPS00189 » */
        if(!o) { *len = 2 * 1096; return 0; }
        memset(o, 0, 2 * 1096);
        *(int *)o = 1096; *(int *)((char *)o + 72) = getpid();
        *(int *)((char *)o + 1096) = 1096; *(int *)((char *)o + 1096 + 72) = 4242;
        *len = 2 * 1096; return 0;
    }
    err_bsd = 2; return -1;
}
static int k_appinfo(int pid, char *info) { memset(info, 0, 72); if(pid != 4242) return -1; strcpy(info + 16, "MCPS00189"); return 0; }
static int k_nom(int pid, char *out) { strcpy(out, "banc"); return 0; }
static int k_version(struct { size_t size; char text[0x1C]; unsigned v; } *v) { strcpy(v->text, "banc"); v->v = 0x12008011; return 0; }
static int k_notif(int d, char *req, size_t n, int b) { fprintf(stderr, "notification : %s\n", req + 45); return 0; }
static int k_load(const char *p, size_t a, const void *v, unsigned f, const void *o, int *res) { return 0x80020002; }
static int k_dlsym(int m, const char *n, void **a) { return -1; }
static int k_cancel(int s, int *old) { return pthread_setcancelstate(s, old); }

static const struct { const char *nom; void *f; } table[] = {
#define F(n, f) { #n, (void *)f }
    F(__error, k_error), F(socket, k_socket), F(bind, k_bind), F(accept, k_accept), F(listen, k_listen), F(setsockopt, k_setsockopt),
    F(send, k_send), F(recv, k_recv), F(shutdown, k_shutdown), F(select, k_select), F(stat, k_stat), F(lstat, k_lstat), F(fstat, k_fstat),
    F(open, k_open), F(read, k_read), F(write, k_write), F(lseek, k_lseek), F(close, k_close), F(mkdir, k_mkdir), F(rmdir, k_rmdir),
    F(unlink, k_unlink), F(chmod, k_chmod), F(fchmod, k_fchmod), F(rename, k_rename), F(truncate, k_truncate), F(ftruncate, k_ftruncate),
    F(utimes, k_utimes), F(getdents, k_getdents), F(gettimeofday, k_gettimeofday), F(clock_gettime, k_clock_gettime), F(getpid, k_getpid),
    F(getuid, k_getuid), F(sleep, k_sleep), F(usleep, k_usleep), F(sysctl, k_sysctl), F(htonl, htonl), F(htons, htons), F(ntohl, ntohl),
    F(mmap, NULL), F(sceKernelGetAppInfo, k_appinfo), F(sceKernelGetProcessName, k_nom), F(sceKernelGetSystemSwVersion, k_version),
    F(sceKernelSendNotificationRequest, k_notif), F(sceKernelLoadStartModule, k_load), F(sceKernelDlsym, k_dlsym),
    F(pthread_create, pthread_create), F(pthread_attr_init, pthread_attr_init), F(pthread_attr_destroy, pthread_attr_destroy),
    F(pthread_attr_setdetachstate, NULL), F(pthread_attr_setstacksize, pthread_attr_setstacksize), F(pthread_setcancelstate, k_cancel),
    F(pthread_mutex_init, NULL), F(pthread_mutex_lock, NULL), F(pthread_mutex_unlock, NULL), F(pthread_mutex_destroy, NULL),
};
/* mutex : sur Orbis le mutex est un pointeur créé au premier usage ; ici un mutex Linux par adresse */
static struct { void *cle; pthread_mutex_t m; } verrous[256];
static pthread_mutex_t garde = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t *verrou(void *cle) {
    int i;
    pthread_mutex_lock(&garde);
    for(i = 0; i < 255 && verrous[i].cle && verrous[i].cle != cle; i++) ;
    if(!verrous[i].cle) { verrous[i].cle = cle; pthread_mutex_init(&verrous[i].m, NULL); }
    pthread_mutex_unlock(&garde);
    return &verrous[i].m;
}
static int k_minit(void *m, void *a) { verrou(m); return 0; }
static int k_mlock(void *m) { return pthread_mutex_lock(verrou(m)); }
static int k_munlock(void *m) { return pthread_mutex_unlock(verrou(m)); }
static int k_mdestroy(void *m) { return 0; }
static void *k_mmap(void *a, size_t n, int p, int f, int fd, off_t o) {
    void *q = mmap(a, n, p, f == 0x1002 ? MAP_PRIVATE | MAP_ANONYMOUS : f, fd, o);
    if(q == MAP_FAILED) r(-1);
    return q;
}
static int k_detach(pthread_attr_t *a, int s) { return pthread_attr_setdetachstate(a, PTHREAD_CREATE_DETACHED); }

static long noyau(long n, long a, long b, long c, long d, long e, long f) {
    size_t i;
    if(n == 477) { void *q = k_mmap((void *)a, b, c, d, e, f); return q == MAP_FAILED ? -12 : (long)q; }
    if(n == 73) return munmap((void *)a, b);
    if(n == 74) return mprotect((void *)a, b, c);
    if(n == 591) {
        const char *nom = (const char *)b;
        void *p = NULL;
        for(i = 0; i < sizeof(table) / sizeof(table[0]); i++) if(strcmp(table[i].nom, nom) == 0) p = table[i].f;
        if(strcmp(nom, "mmap") == 0) p = (void *)k_mmap;
        if(strcmp(nom, "pthread_attr_setdetachstate") == 0) p = (void *)k_detach;
        if(strcmp(nom, "pthread_mutex_init") == 0) p = (void *)k_minit;
        if(strcmp(nom, "pthread_mutex_lock") == 0) p = (void *)k_mlock;
        if(strcmp(nom, "pthread_mutex_unlock") == 0) p = (void *)k_munlock;
        if(strcmp(nom, "pthread_mutex_destroy") == 0) p = (void *)k_mdestroy;
        if(!p) return -2;
        *(void **)c = p;
        return 0;
    }
    return -78;
}
long (*essai_noyau)(long, long, long, long, long, long, long) = noyau;


int charger(void);
int main(int argc, char **argv) {
    int rc;
    if(argc < 2) return 2;
    racine = argv[1];
    rc = charger();
    fprintf(stderr, "charger : %d\n", rc);
    if(rc != 0) return 1;
    for(;;) {                           /* le serveur vit dans son fil */
        int fd = socket(AF_INET, SOCK_STREAM, 0), one = 1, ok;
        struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
        sleep(1);
        ok = bind(fd, (void *)&a, sizeof(a)) == 0 && listen(fd, 1) == 0;
        close(fd);
        if(ok) { sleep(1); return 0; }          /* port libéré : arrêté */
    }
}
