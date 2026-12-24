/* Atelier : serveur SSH pour travailler sur la console à distance.
 * Accès par clé seulement, depuis le réseau local seulement. Les commandes sont
 * dans commandes.c ; les fichiers passent par SFTP (sftp, scp). */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <wolfssl/wolfcrypt/settings.h>
#include <wolfssl/wolfcrypt/random.h>
#include <wolfssh/ssh.h>
#include <wolfssh/keygen.h>
#include <wolfssh/wolfsftp.h>
#include "atelier.h"
#include "cle_autorisee.h"      /* cle_autorisee[] : clé publique acceptée */

int sceKernelUsleep(unsigned int us);

int sysctl(const int *name, unsigned int n, void *old, size_t *oldlen, const void *new, size_t newlen);

static WOLFSSH_CTX *ctx;
static volatile int sessions;

/* libSceRandom n'est pas chargée d'office sur la console : on demande au noyau.
 * Sans hasard de qualité, pas de SSH : on renvoie une erreur. */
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
        if(sysctl(name, 2, out, &k, NULL, 0) != 0 || k == 0) { printf("ssh: pas de source de hasard\n"); return -1; }
        out += k; n -= k;
    }
    return 0;
}

static int authTypes(WOLFSSH *ssh, void *unused) { return WOLFSSH_USERAUTH_PUBLICKEY; }

static int checkUser(byte type, WS_UserAuthData *a, void *unused) {
    unsigned char diff = 0;
    word32 i;
    if(type != WOLFSSH_USERAUTH_PUBLICKEY) return WOLFSSH_USERAUTH_FAILURE;
    if(a->sf.publicKey.publicKeySz != sizeof(cle_autorisee)) return WOLFSSH_USERAUTH_INVALID_PUBLICKEY;
    for(i = 0; i < sizeof(cle_autorisee); i++) diff |= a->sf.publicKey.publicKey[i] ^ cle_autorisee[i];
    return diff == 0 ? WOLFSSH_USERAUTH_SUCCESS : WOLFSSH_USERAUTH_INVALID_PUBLICKEY;
}

/* Clé de la console : créée au premier lancement, gardée ensuite. */
static int hostKey(void) {
    static const char path[] = ATELIER "/cle_console.der";
    byte key[256];
    FILE *f = fopen(path, "rb");
    int n = 0;
    if(f != NULL) { n = (int)fread(key, 1, sizeof(key), f); fclose(f); }
    if(n <= 0) {
        if((n = wolfSSH_MakeEd25519Key(key, sizeof(key), WOLFSSH_ED25519KEY)) <= 0) return -1;
        if((f = fopen(path, "wb")) != NULL) { fwrite(key, 1, n, f); fclose(f); chmod(path, 0600); }
    }
    return wolfSSH_CTX_UsePrivateKey_buffer(ctx, key, n, WOLFSSH_FORMAT_ASN1) == WS_SUCCESS ? 0 : -1;
}

static int patienter(int err) {
    return err == WS_WINDOW_FULL || err == WS_REKEYING || err == WS_WANT_READ || err == WS_WANT_WRITE || err == WS_CHAN_RXD
        || err == WS_EOF;       /* le client n'a plus rien à dire, mais il écoute encore */
}

int sshWrite(Sortie *o, const void *data, int n) {
    const byte *p = data;
    while(n > 0 && !o->closed) {
        int rc = wolfSSH_stream_send(o->ssh, (byte *)p, n > 16384 ? 16384 : n);
        if(rc > 0) { p += rc; n -= rc; continue; }
        rc = wolfSSH_get_error(o->ssh);
        if(patienter(rc)) {     /* fenêtre pleine : lire l'accord du client pour la suite */
            word32 ch;
            if(wolfSSH_worker(o->ssh, &ch) >= 0 || patienter(rc = wolfSSH_get_error(o->ssh))) continue;
        }
        printf("ssh: envoi interrompu (%d, %s)\n", rc, wolfSSH_get_error_name(o->ssh));
        o->closed = 1;
    }
    return o->closed ? -1 : 0;
}

/* Lit exactement n octets ; -1 : client parti. */
int sshRead(Sortie *o, void *data, int n) {
    byte *p = data;
    while(n > 0 && !o->closed) {
        int rc = wolfSSH_stream_read(o->ssh, p, n);
        if(rc > 0) { p += rc; n -= rc; continue; }
        rc = wolfSSH_get_error(o->ssh);
        if(rc == WS_EOF || !patienter(rc)) o->closed = 1;
    }
    return o->closed ? -1 : 0;
}

static void sftp(WOLFSSH *ssh) {
    for(;;) {
        int rc = wolfSSH_SFTP_read(ssh), err = wolfSSH_get_error(ssh);
        if(rc >= 0 && err != WS_EOF) continue;
        if(err == WS_WANT_READ || err == WS_WANT_WRITE || err == WS_CHAN_RXD || err == WS_REKEYING) continue;
        if(err == WS_WINDOW_FULL) { wolfSSH_worker(ssh, NULL); continue; }
        break;
    }
}

static void *session(void *arg) {
    int fd = (int)(long)arg, rc, one = 1;
    WOLFSSH *ssh = wolfSSH_new(ctx);
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    setsockopt(fd, SOL_SOCKET, 0x0800, &one, sizeof(one));     /* SO_NOSIGPIPE : une connexion coupee ne doit pas fermer le programme */
    if(ssh != NULL) {
        wolfSSH_set_fd(ssh, fd);
        wolfSSH_SFTP_SetDefaultPath(ssh, ATELIER);
        rc = wolfSSH_accept(ssh);
        if(rc == WS_SFTP_COMPLETE) sftp(ssh);
        else if(rc == WS_SUCCESS) {
            Sortie o = { ssh, 0 };
            const char *cmd = wolfSSH_GetSessionCommand(ssh);
            int status = commande(&o, cmd != NULL ? cmd : "aide");
            wolfSSH_stream_exit(ssh, status);
        } else printf("ssh: connexion refusee (%s)\n", wolfSSH_get_error_name(ssh));
        wolfSSH_shutdown(ssh);
        wolfSSH_free(ssh);
    }
    /* laisse le client raccrocher le premier (5 s au plus) : sinon il croit à une coupure */
    for(rc = 0; rc < 50; rc++) {
        struct timeval tv = { 0, 100000 };
        char junk[512];
        fd_set r;
        FD_ZERO(&r); FD_SET(fd, &r);
        if(select(fd + 1, &r, NULL, NULL, &tv) > 0 && recv(fd, junk, sizeof(junk), 0) <= 0) break;
    }
    close(fd);
    __sync_fetch_and_sub(&sessions, 1);
    return NULL;
}

/* 10/8, 172.16/12, 192.168/16, 169.254/16, 127/8 */
static int isLocal(unsigned int ip) {
    unsigned int a = ntohl(ip);
    return a >> 24 == 10 || a >> 20 == 0xAC1 || a >> 16 == 0xC0A8 || a >> 16 == 0xA9FE || a >> 24 == 127;
}

static void *serve(void *arg) {
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 1024 * 1024);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    for(;;) {       /* rouvre l'écoute après une veille ou une coupure du réseau */
        struct sockaddr_in a;
        int one = 1, fails = 0, l = socket(AF_INET, SOCK_STREAM, 0);
        memset(&a, 0, sizeof(a));
        a.sin_family = AF_INET; a.sin_port = htons(ATELIER_PORT); a.sin_addr.s_addr = htonl(INADDR_ANY);
        setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
        if(l < 0 || bind(l, (struct sockaddr *)&a, sizeof(a)) != 0 || listen(l, 4) != 0)
            printf("ssh: ecoute impossible, nouvel essai (errno %d)\n", errno);
        else {
            printf("ssh: pret, port %d\n", ATELIER_PORT);
            unlink(ATELIER "/nouveau.essai");      /* cette version marche */
            while(fails < 5) {
                struct sockaddr_in from;
                socklen_t n = sizeof(from);
                pthread_t t;
                int fd = accept(l, (struct sockaddr *)&from, &n);
                if(fd < 0) { fails++; sceKernelUsleep(200000); continue; }
                fails = 0;
                if(!isLocal(from.sin_addr.s_addr) || sessions >= 8) { close(fd); continue; }
                __sync_fetch_and_add(&sessions, 1);
                if(pthread_create(&t, &attr, session, (void *)(long)fd) != 0) {
                    __sync_fetch_and_sub(&sessions, 1);
                    close(fd);
                }
            }
        }
        if(l >= 0) close(l);
        sceKernelUsleep(3000000);
    }
    return NULL;
}

int sshStart(void) {
    pthread_t t;
    if(wolfSSH_Init() != WS_SUCCESS || (ctx = wolfSSH_CTX_new(WOLFSSH_ENDPOINT_SERVER, NULL)) == NULL) return -1;
    wolfSSH_SetUserAuth(ctx, checkUser);
    wolfSSH_SetUserAuthTypes(ctx, authTypes);
    if(hostKey() != 0) { printf("ssh: cle de la console refusee\n"); return -2; }
    return pthread_create(&t, NULL, serve, NULL);
}
