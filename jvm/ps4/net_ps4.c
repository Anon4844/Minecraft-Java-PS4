/* Appels réseau dont la version PS4 diffère de celle attendue par musl et le JDK.
 * Reliés par --wrap (build_ps4.sh). */
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>

int sceNetInit(void);
int sceNetPoolCreate(const char *name, int size, int flags);
int sceNetResolverCreate(const char *name, int pool, int flags);
int sceNetResolverStartNtoa(int id, const char *host, struct in_addr *out, int timeout, int retry, int flags);
int sceNetResolverDestroy(int id);
int sceNetResolverGetError(int id, int *code);
int sceKernelUsleep(unsigned int us);

/* ShadPS4 simule poll (renvoie 0 aussitôt) : même travail avec select. */
int __wrap_poll(struct pollfd *p, nfds_t n, int timeout) {
    struct timeval tv = { timeout / 1000, timeout % 1000 * 1000 };
    fd_set r, w, x;
    int max = -1, rc, ready = 0;
    nfds_t i;

    FD_ZERO(&r); FD_ZERO(&w); FD_ZERO(&x);
    for(i = 0; i < n; i++) {
        p[i].revents = 0;
        if(p[i].fd < 0 || p[i].events == 0) continue;     /* rien d’attendu : ShadPS4 se figerait sur une prise pas encore reliée */
        if(p[i].fd >= FD_SETSIZE) { errno = EINVAL; return -1; }
        if(p[i].events & POLLIN) FD_SET(p[i].fd, &r);
        if(p[i].events & POLLOUT) FD_SET(p[i].fd, &w);
        FD_SET(p[i].fd, &x);
        if(p[i].fd > max) max = p[i].fd;
    }
    if(max < 0) {
        if(timeout > 0) sceKernelUsleep(timeout * 1000);
        return 0;
    }
    rc = select(max + 1, &r, &w, &x, timeout < 0 ? NULL : &tv);
    if(rc <= 0) return rc;
    for(i = 0; i < n; i++) {
        if(p[i].fd < 0 || p[i].events == 0) continue;
        if(FD_ISSET(p[i].fd, &r)) p[i].revents |= POLLIN;
        if(FD_ISSET(p[i].fd, &w)) p[i].revents |= POLLOUT;
        if(FD_ISSET(p[i].fd, &x)) p[i].revents |= POLLERR;
        if(p[i].revents) ready++;
    }
    return ready;
}

/* Mode non bloquant : option de socket propre à la PS4 (SO_NBIO). */
int __real_fcntl(int fd, int cmd, ...);
int jarEst(int fd);
static unsigned char nonblock[1024];
/* Le numéro sera repris par une autre prise, qui commence bloquante. */
void netFerme(int fd) { if(fd >= 0 && fd < 1024) nonblock[fd] = 0; }
int __wrap_fcntl(int fd, int cmd, ...) {
    va_list ap;
    long arg;
    va_start(ap, cmd); arg = va_arg(ap, long); va_end(ap);
    if(jarEst(fd)) { if(cmd == F_GETFL || cmd == F_SETFL || cmd == F_GETFD || cmd == F_SETFD || cmd == F_SETLK || cmd == F_SETLKW) return 0; errno = EINVAL; return -1; }
    /* Verrous de fichiers (dossier d'un monde, 1.14 et plus) : la console les refuse (EINVAL). Une seule application
     * ouvre ces fichiers, et Java surveille lui-même les doublons dans le programme : on les accorde. */
    if(cmd == F_SETLK || cmd == F_SETLKW) return 0;
    if(cmd == F_GETLK) { ((struct flock *)arg)->l_type = F_UNLCK; return 0; }
    if(cmd == F_SETFL && fd >= 0 && fd < 1024) {
        int on = (arg & O_NONBLOCK) != 0;
        if(setsockopt(fd, SOL_SOCKET, 0x1200, &on, sizeof(on)) == 0) { nonblock[fd] = on; return 0; }
    }
    if(cmd == F_GETFL && fd >= 0 && fd < 1024 && nonblock[fd]) return O_RDWR | O_NONBLOCK;
    if(cmd == F_SETFL) nonblock[fd & 1023] = 0;
    return __real_fcntl(fd, cmd, arg);
}

/* Existence du fichier ; les droits n'ont pas de sens dans une application. */
int __wrap_access(const char *path, int mode) {
    struct stat st;
    return stat(path, &st) == 0 ? 0 : -1;
}

/* Nom d'une adresse : musl interrogerait un DNS absent, dix secondes par essai. Seule la console a un nom. */
int __real_getnameinfo(const struct sockaddr *a, socklen_t n, char *h, socklen_t hn, char *s, socklen_t sn, int flags);
int __wrap_getnameinfo(const struct sockaddr *a, socklen_t n, char *h, socklen_t hn, char *s, socklen_t sn, int flags) {
    if(h == NULL || (flags & NI_NUMERICHOST)) return __real_getnameinfo(a, n, h, hn, s, sn, flags);
    if(a->sa_family == AF_INET && ntohl(((const struct sockaddr_in *)a)->sin_addr.s_addr) >> 24 == 127) { snprintf(h, hn, "localhost"); return s != NULL ? __real_getnameinfo(a, n, NULL, 0, s, sn, flags) : 0; }
    return flags & NI_NAMEREQD ? EAI_NONAME : __real_getnameinfo(a, n, h, hn, s, sn, flags | NI_NUMERICHOST);
}

/* DNS : musl lirait /etc/resolv.conf, absent. On passe par le système. */
int __real_getaddrinfo(const char *host, const char *service, const struct addrinfo *hints, struct addrinfo **res);
int __wrap_getaddrinfo(const char *host, const char *service, const struct addrinfo *hints, struct addrinfo **res) {
    static int pool = -1;
    char num[INET_ADDRSTRLEN];
    struct in6_addr a6;
    struct in_addr a;
    int id, rc;

    if(host == NULL || inet_pton(AF_INET, host, &a) == 1 || inet_pton(AF_INET6, host, &a6) == 1)
        return __real_getaddrinfo(host, service, hints, res);
    if(strcmp(host, "localhost") == 0)
        return __real_getaddrinfo("127.0.0.1", service, hints, res);
    if(pool < 0) { sceNetInit(); pool = sceNetPoolCreate("dns", 64 * 1024, 0); }
    id = pool < 0 ? pool : sceNetResolverCreate("dns", pool, 0);
    if(id < 0) { printf("reseau: recherche de noms impossible (%x, %x)\n", pool, id); return EAI_AGAIN; }
    rc = sceNetResolverStartNtoa(id, host, &a, 0, 0, 0);
    if(rc < 0 || a.s_addr == 0) { int q = 0; sceNetResolverGetError(id, &q); printf("reseau: %s introuvable, code %x, detail %x\n", host, rc, q); }
    sceNetResolverDestroy(id);
    if(rc < 0 || a.s_addr == 0 || inet_ntop(AF_INET, &a, num, sizeof(num)) == NULL) return EAI_NONAME;
    return __real_getaddrinfo(num, service, hints, res);
}

/* Simulé par ShadPS4 (limites à zéro) ; le JDK n'a besoin que du nombre de fichiers. */
#include <sys/resource.h>
int __wrap_getrlimit(int what, struct rlimit *r) {
    r->rlim_cur = r->rlim_max = what == RLIMIT_NOFILE ? 1024 : RLIM_INFINITY;
    return 0;
}

/* Simulé par ShadPS4, qui ne remplit même pas fd : deux sockets locales reliées.
 * Employé par les sélecteurs de Java pour se réveiller. */
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <unistd.h>
int __wrap_pipe(int fd[2]) {
    struct sockaddr_in a;
    socklen_t n = sizeof(a);
    int l, one = 1;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    fd[0] = fd[1] = -1;
    if((l = socket(AF_INET, SOCK_STREAM, 0)) < 0) return -1;
    if(bind(l, (struct sockaddr *)&a, sizeof(a)) == 0 && listen(l, 1) == 0
            && getsockname(l, (struct sockaddr *)&a, &n) == 0
            && (fd[1] = socket(AF_INET, SOCK_STREAM, 0)) >= 0
            && connect(fd[1], (struct sockaddr *)&a, sizeof(a)) == 0
            && (fd[0] = accept(l, NULL, NULL)) >= 0) {
        setsockopt(fd[1], IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
        close(l);
        return 0;
    }
    if(fd[1] >= 0) close(fd[1]);
    close(l);
    return -1;
}

/* ShadPS4 ne la connaît pas sous ce nom dans libkernel. */
int sceNetGetsockname(int s, struct sockaddr *a, socklen_t *n);
int __wrap_getsockname(int s, struct sockaddr *a, socklen_t *n) {
    int rc = sceNetGetsockname(s, a, n);
    if(rc < 0) { errno = rc & 0xFF; return -1; }
    return 0;
}

/* Octets en attente sur une prise : la console refuse FIONREAD aux applications. On les compte en les regardant sans les
 * retirer ; au-delà de 16 Ko la réponse est un minimum, ce que permet InputStream.available(). */
int __real_ioctl(int fd, unsigned long cmd, void *arg);
int __wrap_ioctl(int fd, unsigned long cmd, void *arg) {
    int rc = __real_ioctl(fd, cmd, arg), e = errno;
    char b[16384];
    ssize_t n;
    if(rc == 0 || (unsigned)cmd != 0x4004667fu) return rc;
    n = recv(fd, b, sizeof(b), MSG_PEEK | 0x80);        /* 0x80 : MSG_DONTWAIT de FreeBSD */
    if(n < 0) { if(errno != EAGAIN && errno != EWOULDBLOCK) { errno = e; return -1; } n = 0; }
    *(int *)arg = (int)n;
    return 0;
}
