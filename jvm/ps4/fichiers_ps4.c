/* La PS4 refuse plus de 250 fichiers ouverts, et un Minecraft chargé de mods garde chacun de ses jars ouvert.
 * Un jar ouvert en lecture reçoit donc un numéro virtuel ; NR d'entre eux au plus sont ouverts pour de vrai, les autres
 * sont rouverts quand on les lit. Tout le reste (mondes, réseau, écriture) passe tel quel. */
#include <sys/socket.h>
#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <unistd.h>
#include "fichiers.h"

#define BASE 0x4000
#define NV 4096
#ifndef NR
#define NR 96
#endif
#define VIRTUEL(fd) ((fd) >= BASE && (fd) < BASE + NV)

int __real_open(const char *, int, ...);
int __real_close(int);
ssize_t __real_read(int, void *, size_t);
ssize_t __real_pread(int, void *, size_t, off_t);
ssize_t __real_readv(int, const struct iovec *, int);
off_t __real_lseek(int, off_t, int);
int __real_fstat(int, struct stat *);
int __real_dup2(int, int);

typedef struct { char *chemin; int reel, usage, ferme; off_t pos; unsigned long vu; } Jar;
static Jar jars[NV];
static int nreels, libre;
static unsigned long tic;
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

/* ferme pour de vrai le jar au repos le moins utilisé ; verrou tenu */
static int evincer(void) {
    int i, m = -1;
    for(i = 0; i < NV; i++) if(jars[i].chemin && jars[i].reel >= 0 && jars[i].usage == 0 && (m < 0 || jars[i].vu < jars[m].vu)) m = i;
    if(m < 0) return -1;
    __real_close(jars[m].reel); jars[m].reel = -1; nreels--;
    return 0;
}
static void oublier(Jar *j) { if(j->reel >= 0) { __real_close(j->reel); nreels--; } free(j->chemin); memset(j, 0, sizeof(*j)); if(j - jars < libre) libre = j - jars; }

/* fd vient d'être ouvert : renvoie le numéro à donner au programme. */
int jarOuvrir(int fd, const char *chemin, int flags) {
    size_t n = strlen(chemin);
    char *c;
    int i;
    if(fd < 0 || (flags & (O_ACCMODE | O_CREAT | O_TRUNC)) != O_RDONLY || chemin[0] != '/' || n < 5) return fd;
    if(strcmp(chemin + n - 4, ".jar") != 0 && strstr(chemin, "/assets/objects/") == NULL) return fd;       /* Forge 1.7.10 garde aussi des centaines de sons ouverts */
    if((c = strdup(chemin)) == NULL) return fd;
    pthread_mutex_lock(&verrou);
    for(i = libre; i < NV && jars[i].chemin; i++) ;
    if(i == NV) { pthread_mutex_unlock(&verrou); free(c); return fd; }
    libre = i + 1;
    jars[i] = (Jar){ c, fd, 0, 0, 0, ++tic };
    if(++nreels > NR) evincer();
    pthread_mutex_unlock(&verrou);
    return BASE + i;
}
/* Pour ouvrir autre chose quand il n'y a plus de place : libère un jar. 0 si c'est fait. */
int jarPlace(void) { int rc; pthread_mutex_lock(&verrou); rc = evincer(); pthread_mutex_unlock(&verrou); return rc; }
/* 1 : c'était un jar, fermé. -1 : déjà fermé. 0 : pas à nous. */
int jarFermer(int fd) {
    Jar *j = &jars[fd - BASE];
    int rc = 1;
    if(!VIRTUEL(fd)) return 0;
    pthread_mutex_lock(&verrou);
    if(j->chemin == NULL || j->ferme) rc = -1;
    else if(j->usage > 0) j->ferme = 1;
    else oublier(j);
    pthread_mutex_unlock(&verrou);
    return rc;
}
/* Le vrai fichier derrière fd, à rendre ensuite. */
int jarPrendre(int fd) {
    Jar *j = &jars[fd - BASE];
    int r;
    if(!VIRTUEL(fd)) return fd;
    pthread_mutex_lock(&verrou);
    if(j->chemin == NULL || j->ferme) { pthread_mutex_unlock(&verrou); errno = EBADF; return -1; }
    if(j->reel < 0) {
        if(nreels >= NR) evincer();
        while((r = __real_open(j->chemin, O_RDONLY)) < 0 && errno == EMFILE && evincer() == 0) ;
        if(r < 0) { r = errno; pthread_mutex_unlock(&verrou); errno = r; return -1; }
        j->reel = r; nreels++;
    }
    j->usage++; j->vu = ++tic; r = j->reel;
    pthread_mutex_unlock(&verrou);
    return r;
}
void jarRendre(int fd) {
    Jar *j = &jars[fd - BASE];
    int e = errno;
    if(!VIRTUEL(fd)) return;
    pthread_mutex_lock(&verrou);
    if(--j->usage == 0 && j->ferme) oublier(j);
    pthread_mutex_unlock(&verrou);
    errno = e;
}
int jarEst(int fd) { return VIRTUEL(fd); }

ssize_t __wrap_pread(int fd, void *b, size_t n, off_t o) {
    ssize_t k;
    int r;
    if(!VIRTUEL(fd)) return __real_pread(fd, b, n, o);
    if((r = jarPrendre(fd)) < 0) return -1;
    k = __real_pread(r, b, n, o);
    jarRendre(fd);
    return k;
}
ssize_t __wrap_read(int fd, void *b, size_t n) {
    ssize_t k;
    if(!VIRTUEL(fd)) return __real_read(fd, b, n);
    if((k = __wrap_pread(fd, b, n, jars[fd - BASE].pos)) > 0) jars[fd - BASE].pos += k;
    return k;
}
ssize_t __wrap_readv(int fd, const struct iovec *v, int n) {
    ssize_t k, t = 0;
    int i;
    if(!VIRTUEL(fd)) return __real_readv(fd, v, n);
    for(i = 0; i < n; i++) {
        if((k = __wrap_read(fd, v[i].iov_base, v[i].iov_len)) < 0) return t > 0 ? t : -1;
        t += k;
        if((size_t)k < v[i].iov_len) break;
    }
    return t;
}
int __wrap_fstat(int fd, struct stat *s) {
    int r, rc;
    if(!VIRTUEL(fd)) return __real_fstat(fd, s);
    if((r = jarPrendre(fd)) < 0) return -1;
    rc = __real_fstat(r, s);
    jarRendre(fd);
    return rc;
}
off_t __wrap_lseek(int fd, off_t o, int d) {
    struct stat s;
    if(!VIRTUEL(fd)) return __real_lseek(fd, o, d);
    if(jars[fd - BASE].chemin == NULL) { errno = EBADF; return -1; }
    if(d == SEEK_CUR) o += jars[fd - BASE].pos;
    else if(d == SEEK_END) { if(__wrap_fstat(fd, &s) != 0) return -1; o += s.st_size; }
    else if(d != SEEK_SET) { errno = EINVAL; return -1; }
    if(o < 0) { errno = EINVAL; return -1; }
    return jars[fd - BASE].pos = o;
}
/* Java remplace un fichier par une prise morte avant de le fermer : inutile pour un jar, close suit. */
/* Java ferme une connexion qu'un fil écoute encore en posant par-dessus une prise témoin (AF_UNIX) puis en envoyant un signal à ce fil.
   La console refuse ce dup2 (EPERM), et l'erreur tombait en plein « Sauvegarder et quitter » avec Simple Voice Chat. On coupe la connexion :
   le fil est réveillé, voit que c'est fermé et s'en va. Les autres dup2 refusés restent des erreurs. */
int __wrap_dup2(int a, int b) {
    struct sockaddr_storage t; socklen_t l = sizeof(t); int r, e, attend = 0, fa, fb; static int dit;
    if(VIRTUEL(b)) return b;
    if((r = __real_dup2(a, b)) >= 0 || a == b) return r;
    e = errno;
    /* la prise témoin n'a pas d'adresse Internet (la console refuse même qu'on la lui demande) ; celle qu'on ferme en a une */
    /* famille : le deuxième octet, comme sur BSD (le premier est la longueur) */
    memset(&t, 0, sizeof(t)); fa = getsockname(a, (struct sockaddr *)&t, &l) == 0 ? ((unsigned char *)&t)[1] : -1;
    l = sizeof(t); memset(&t, 0, sizeof(t)); fb = getsockname(b, (struct sockaddr *)&t, &l) == 0 ? ((unsigned char *)&t)[1] : -1;
    if(fa != 2 && fa != 28 && (fb == 2 || fb == 28)) {        /* AF_INET, AF_INET6 */
        socklen_t lt = sizeof(attend);
        if(getsockopt(b, SOL_SOCKET, SO_ACCEPTCONN, &attend, &lt) == 0 && attend) {
            /* en attente de connexions : ni signal ni coupure ne réveillent accept() ici, une connexion à soi-même si */
            int c = socket(fb, SOCK_STREAM, 0);
            if(c >= 0) { fcntl(c, F_SETFL, fcntl(c, F_GETFL) | O_NONBLOCK); connect(c, (struct sockaddr *)&t, l); usleep(2000); close(c); }
        }
        shutdown(b, SHUT_RDWR);
        return b;
    }
    if(dit++ < 3) printf("dup2 %d sur %d refuse (%d), familles %d et %d\n", a, b, e, fa, fb);
    errno = e;
    return r;
}
