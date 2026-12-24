/* Serveur SSH du payload, repris de ps4/ssh/ssh_ps4.c : clé publique seulement, réseau local
 * seulement, un seul exemplaire (le port sert de verrou), arrêt propre. */
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <pthread.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <wolfssl/wolfcrypt/settings.h>
#include <wolfssl/wolfcrypt/memory.h>
#include <wolfssl/wolfcrypt/random.h>
#include <wolfssh/ssh.h>
#include <wolfssh/keygen.h>
#include <wolfssh/wolfsftp.h>
#include "commun.h"
#include "cle_autorisee.h"      /* cle_autorisee[] : clé publique acceptée */

#define SESSIONS 4
static WOLFSSH_CTX *ctx;
static int ecoute = -1;
static volatile int arret;
static volatile int prises[SESSIONS];   /* socket + 1 ; 0 : place libre */

void arretDemande(void) { arret = 1; }

static int authTypes(WOLFSSH *ssh, void *unused) { return WOLFSSH_USERAUTH_PUBLICKEY; }

static int checkUser(byte type, WS_UserAuthData *a, void *unused) {
    unsigned char diff = 0;
    word32 i;
    if(type != WOLFSSH_USERAUTH_PUBLICKEY) return WOLFSSH_USERAUTH_FAILURE;
    if(a->sf.publicKey.publicKeySz != sizeof(cle_autorisee)) return WOLFSSH_USERAUTH_INVALID_PUBLICKEY;
    /* volatile : la clé reste un bloc dans le binaire, construire.sh le vérifie */
    for(i = 0; i < sizeof(cle_autorisee); i++) diff |= a->sf.publicKey.publicKey[i] ^ ((const volatile unsigned char *)cle_autorisee)[i];
    return diff == 0 ? WOLFSSH_USERAUTH_SUCCESS : WOLFSSH_USERAUTH_INVALID_PUBLICKEY;
}

/* Clé de la console : créée au premier lancement, gardée ensuite. */
static int hostKey(void) {
    static const char path[] = DOSSIER "/cle_console.der";
    byte key[256];
    int n = 0, fd = open(path, O_RDONLY);
    if(fd >= 0) { n = (int)read(fd, key, sizeof(key)); close(fd); }
    if(n <= 0) {
        if((n = wolfSSH_MakeEd25519Key(key, sizeof(key), WOLFSSH_ED25519KEY)) <= 0) return -1;
        if((fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600)) >= 0) {
            if(write(fd, key, n) != n) journal("cle de la console non enregistree\n");
            close(fd);
        }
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
        o->closed = 1;
    }
    return o->closed ? -1 : 0;
}

static void sftp(WOLFSSH *ssh) {
    while(!arret) {
        int rc = wolfSSH_SFTP_read(ssh), err = wolfSSH_get_error(ssh);
        if(rc >= 0 && err != WS_EOF) continue;
        if(err == WS_WANT_READ || err == WS_WANT_WRITE || err == WS_CHAN_RXD || err == WS_REKEYING) continue;
        if(err == WS_WINDOW_FULL) {
            if(wolfSSH_worker(ssh, NULL) >= 0 || patienter(wolfSSH_get_error(ssh))) continue;
        }
        break;
    }
}

static void delai(int fd, int secondes) {
    struct timeval tv = { secondes, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
}

static void *session(void *arg) {
    int place = (int)(long)arg, fd = prises[place] - 1, rc, one = 1;
    WOLFSSH *ssh = wolfSSH_new(ctx);
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    sysPreparerSocket(fd);      /* une connexion coupée ne doit pas tuer le processus hôte */
    if(ssh != NULL) {
        wolfSSH_set_fd(ssh, fd);
        wolfSSH_SFTP_SetDefaultPath(ssh, RACINE);
        delai(fd, 30);          /* un inconnu muet ne garde pas sa place */
        rc = wolfSSH_accept(ssh);
        delai(fd, 0);
        if(rc == WS_SFTP_COMPLETE) sftp(ssh);
        else if(rc == WS_SUCCESS) {
            Sortie o = { ssh, 0 };
            const char *cmd = wolfSSH_GetSessionCommand(ssh);
            int status = commande(&o, cmd != NULL ? cmd : "aide");
            wolfSSH_stream_exit(ssh, status);
        } else journal("connexion refusee (%s)\n", wolfSSH_get_error_name(ssh));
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
    prises[place] = 0;          /* avant close : « arreter » ne doit pas viser un numéro réutilisé */
    close(fd);
    return NULL;
}

/* 10/8, 172.16/12, 192.168/16, 169.254/16, 127/8 */
static int isLocal(unsigned int ip) {
    unsigned int a = ntohl(ip);
    return a >> 24 == 10 || a >> 20 == 0xAC1 || a >> 16 == 0xC0A8 || a >> 16 == 0xA9FE || a >> 24 == 127;
}

static int ouvrirEcoute(void) {
    struct sockaddr_in a;
    int one = 1, l = socket(AF_INET, SOCK_STREAM, 0);
    if(l < 0) return -1;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET; a.sin_port = htons(PORT);
#ifdef BOUCLE_LOCALE
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
#else
    a.sin_addr.s_addr = htonl(INADDR_ANY);
#endif
    setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    if(bind(l, (struct sockaddr *)&a, sizeof(a)) != 0 || listen(l, 4) != 0) { int e = errno; close(l); errno = e; return -1; }
    return l;
}

int serveurOuvrir(void) {
    static const wolfSSL_Malloc_cb m = memAllouer;
    arret = 0;
    if((ecoute = ouvrirEcoute()) < 0) return -1;
    mkdir(DOSSIER, 0700);
    wolfSSL_SetAllocators(m, memRendre, memRetailler);
    if(wolfSSH_Init() != WS_SUCCESS || (ctx = wolfSSH_CTX_new(WOLFSSH_ENDPOINT_SERVER, NULL)) == NULL) goto echec;
    wolfSSH_SetUserAuth(ctx, checkUser);
    wolfSSH_SetUserAuthTypes(ctx, authTypes);
    if(hostKey() != 0) { journal("cle de la console impossible\n"); goto echec; }
    return 0;
echec:
    close(ecoute); ecoute = -1;
    errno = 0;
    return -1;
}

void serveurTourner(void) {
    pthread_attr_t attr;
    long vu = sysMaintenant();
    int fails = 0, i;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 1024 * 1024);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    while(!arret) {
        struct timeval tv = { 1, 0 };
        struct sockaddr_in from;
        socklen_t n = sizeof(from);
        pthread_t t;
        fd_set r;
        long now;
        int fd, k;
        if(ecoute < 0) {        /* rouvre l'écoute après une veille ou une coupure du réseau */
            if((ecoute = ouvrirEcoute()) < 0) { sleep(3); continue; }
            journal("ecoute rouverte\n");
        }
        FD_ZERO(&r); FD_SET(ecoute, &r);
        k = select(ecoute + 1, &r, NULL, NULL, &tv);
        now = sysMaintenant();
        if(now - vu > 15 || fails >= 5) {       /* saut d'horloge : veille probable */
            for(i = 0; i < SESSIONS; i++) if(now - vu > 15 && prises[i]) shutdown(prises[i] - 1, SHUT_RDWR);  /* sessions mortes */
            close(ecoute); ecoute = -1; fails = 0; vu = now; continue;
        }
        vu = now;
        if(k < 0) { fails++; usleep(200000); continue; }
        if(k == 0) continue;
        fd = accept(ecoute, (struct sockaddr *)&from, &n);
        if(fd < 0) { fails++; usleep(200000); continue; }
        fails = 0;
        for(i = 0; i < SESSIONS && prises[i]; i++) ;
        if(!isLocal(from.sin_addr.s_addr) || i == SESSIONS) { close(fd); continue; }
        prises[i] = fd + 1;
        if(pthread_create(&t, &attr, session, (void *)(long)i) != 0) { prises[i] = 0; close(fd); }
    }
    if(ecoute >= 0) close(ecoute);
    ecoute = -1;
    for(i = 0; i < 100; i++) {          /* les autres sessions : 2 s, puis on les coupe */
        int k, reste = 0;
        for(k = 0; k < SESSIONS; k++) if(prises[k]) { reste = 1; if(i == 20) shutdown(prises[k] - 1, SHUT_RDWR); }
        if(!reste) break;
        usleep(100000);
    }
    pthread_attr_destroy(&attr);
    /* le contexte reste alloué si une session n'a pas fini */
    if(i < 100) { wolfSSH_CTX_free(ctx); wolfSSH_Cleanup(); ctx = NULL; }
    journal("arrete\n");
}
