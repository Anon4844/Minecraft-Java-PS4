/* Commandes de l'atelier : ssh ps4 COMMANDE [ARGUMENTS]. « aide » les liste. */
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "bascule.h"
#include "maj.h"
#include "version.h"
#include "atelier.h"
#include "../gfx/gfx.h"
#include "../gl/distant.h"
#include "jpeg.h"
#include "ecran.h"
#include <zlib.h>

int sceNetInit(void);
int sceNetCtlInit(void);
int sceNetCtlGetInfo(int code, void *info);
int sceKernelUsleep(unsigned int us);
unsigned long sceKernelGetProcessTime(void);
int sceKernelSendNotificationRequest(int device, void *req, size_t size, int blocking);
int sceSystemServiceLoadExec(const char *path, const char *args[]);
int sceSystemServiceHideSplashScreen(void);
void sceSystemServicePowerTick(void);
int sceKernelInstallExceptionHandler(int sig, void (*handler)(int, void *));
int sceKernelRemoveExceptionHandler(int sig);
int sceKernelRaiseException(pthread_t thread, int sig);
int sceKernelGetSystemSwVersion(void *v);
size_t sceKernelGetDirectMemorySize(void);
int sceKernelAvailableFlexibleMemorySize(size_t *out);
int sceKernelAvailableDirectMemorySize(off_t from, off_t to, size_t align, off_t *where, size_t *size);
int sceKernelMprotect(const void *addr, size_t len, int prot);

static volatile int java_state;         /* 0 : pas lancé, 1 : demandé, 2 : en cours, 3 : fini */
static char java_args[512];

#ifndef PUBLIC
static void ecrire(Sortie *o, const char *fmt, ...) {
    char b[2048];
    va_list ap;
    int n;
    va_start(ap, fmt); n = vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
    if(n > 0) sshWrite(o, b, n < (int)sizeof(b) ? n : (int)sizeof(b) - 1);
}
#endif

/* Une fois ouvert, le journal reçoit tout ce qui part vers stdout et stderr
 * (dup2 est simulé par ShadPS4, d'où ce détour à l'édition de liens). */
#include <fcntl.h>
#include <sys/uio.h>
static int journal_fd = -1;
#define VERS(fd) (((fd) == 1 || (fd) == 2) && journal_fd >= 0 ? journal_fd : (fd))
/* musl passe par _write et _writev, le JDK par write. */
ssize_t __real__write(int fd, const void *b, size_t n);
ssize_t __real_write(int fd, const void *b, size_t n);
ssize_t __real__writev(int fd, const struct iovec *v, int n);
ssize_t __wrap__write(int fd, const void *b, size_t n) { return __real__write(VERS(fd), b, n); }
ssize_t __wrap_write(int fd, const void *b, size_t n) { return __real_write(VERS(fd), b, n); }
ssize_t __wrap__writev(int fd, const struct iovec *v, int n) { return __real__writev(VERS(fd), v, n); }

static void notifier(const char *text) {
    struct { int type, req, prio, msg, target, user, u1, u2, app, err, u3; unsigned char icon; char message[1024], uri[1024], unk[1024]; } r;
    memset(&r, 0, sizeof(r));
    r.target = -1;
    snprintf(r.message, sizeof(r.message), "%s", text);
    sceKernelSendNotificationRequest(0, &r, sizeof(r), 0);
}

static int adresse(char *out) {     /* 16 octets */
    union { char ip[16]; char room[512]; } i;
    memset(&i, 0, sizeof(i));
    out[0] = 0;
    if(sceNetCtlGetInfo(14, &i) != 0 || i.ip[0] == 0) return -1;
    memcpy(out, i.ip, 15); out[15] = 0;
    return 0;
}

/* ---- plantages : noter la cause dans le journal, puis relancer l'atelier ---- */
static __thread void *guard[8];          /* __builtin_setjmp */
static __thread volatile int guarded, caught;

static void relancer(const char *path) {
    int rc;
    fflush(stdout);
    rc = sceSystemServiceLoadExec(path, NULL);
    printf("atelier: LoadExec %s : 0x%x\n", path, rc);
    fflush(stdout);
}

void redemarrer(void) { relancer("/app0/eboot.bin"); }        /* mise à jour prête, et l'utilisateur d'accord */

static void unblock(void) {
    sigset_t s;
    sigfillset(&s);
    pthread_sigmask(SIG_UNBLOCK, &s, NULL);
}

static void crash(int sig, void *context) {
    static volatile int once;
    unsigned long *mc = context != NULL ? (unsigned long *)((char *)context + 64) : NULL;   /* mcontext de FreeBSD */
    if(guarded) { guarded = 0; caught = sig; unblock(); __builtin_longjmp(guard, 1); }
    if(!__sync_bool_compare_and_swap(&once, 0, 1)) for(;;) sceKernelUsleep(1000000);
    printf("\nPLANTAGE : signal %d", sig);
    if(mc != NULL)
        printf(", rip 0x%lx (programme en 0x%lx), adresse 0x%lx, rsp 0x%lx, rax 0x%lx, rdi 0x%lx, rsi 0x%lx",
               mc[20], (unsigned long)&atelierMain, mc[17], mc[23], mc[7], mc[1], mc[2]);
    if(mc != NULL) {      /* adresses du programme trouvées sur la pile : la suite des appelants */
        extern char __text_start[];
        unsigned long *p = (unsigned long *)(mc[23] & -8UL), base = (unsigned long)__text_start;
        int i, n = 0;
        printf("\nappelants (depuis le debut du code) :");
        for(i = 0; i < 400 && n < 24; i++) if(p[i] > base && p[i] < base + 0x860000) { printf(" %lx", p[i] - base); n++; }
    }
    printf("\n");
    fflush(stdout);
    unblock();
    relancer("/app0/eboot.bin");
    _exit(1);
}
static void crashInfo(int sig, void *info, void *context) { crash(sig, context); }

#if defined(MOTEUR_HOTSPOT) && !defined(PUBLIC)
#include "systeme.h"
static Sortie *sortie_reserve;
static void direReserve(const char *l) { ecrire(sortie_reserve, "%s", l); }
#endif

static void catchCrashes(void) {
    signal(SIGPIPE, SIG_IGN);       /* écrire dans une connexion coupée fermait tout le programme */
    static const int sigs[] = { SIGILL, SIGFPE, SIGBUS, SIGSEGV };
    unsigned i;
    for(i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
        struct sigaction a;
        int rc = sceKernelInstallExceptionHandler(sigs[i], crash), rc2;
        memset(&a, 0, sizeof(a));
        a.sa_handler = (void (*)(int))crashInfo;
        a.sa_flags = SA_SIGINFO;
        rc2 = sigaction(sigs[i], &a, NULL);
        printf("atelier: signal %d, exception 0x%x, sigaction %d\n", sigs[i], rc, rc2);
    }
}

#ifndef PUBLIC                   /* commandes reçues par SSH : absentes de la variante publique */
/* ---- essais de mémoire exécutable ---- */
/* libkernel n'exporte pas les fonctions sceKernelJit* aux jeux : on passe par
 * les appels système jitshm_create (533) et jitshm_alias (534) d'Orbis. */
static long appel(long n, long a, long b, long c) {
    long rc; unsigned char err;
    __asm__ volatile("syscall; setc %1" : "=a"(rc), "=q"(err) : "a"(n), "D"(a), "S"(b), "d"(c) : "rcx", "r8", "r9", "r10", "r11", "memory", "cc");
    return err ? -rc : rc;
}
#define JIT_SIZE 0x4000
static const unsigned char code42[] = { 0xB8, 42, 0, 0, 0, 0xC3 };      /* mov eax, 42 ; ret */

/* w : où écrire, x : où exécuter ; lock : à rendre exécutable entre les deux */
static void tryCode(Sortie *o, const char *what, unsigned char *w, unsigned char *x, int lock) {
    int v = -1, rc = 0;
    caught = 0;
    if(__builtin_setjmp(guard) == 0) {
        guarded = 1;
        memcpy(w, code42, sizeof(code42));
        if(lock) rc = sceKernelMprotect(x, JIT_SIZE, 5);
        if(rc == 0) v = ((int (*)(void))x)();
        guarded = 0;
    }
    if(rc != 0) ecrire(o, "%s : mprotect refuse 0x%x\n", what, rc);
    else if(v == 42) ecrire(o, "%s : MARCHE\n", what);
    else ecrire(o, "%s : echec (signal %d)\n", what, caught);
}

static int jit(Sortie *o, const char *arg) {
    int which = atoi(arg), fd = -1, alias = -1, rc;
    void *p, *q;
    if(which == 0 || which == 1) {
        p = mmap(NULL, JIT_SIZE, 7, MAP_PRIVATE | MAP_ANON, -1, 0);
        if(p == MAP_FAILED) ecrire(o, "1 mmap RWX : refuse (errno %d)\n", errno);
        else { tryCode(o, "1 mmap RWX", p, p, 0); munmap(p, JIT_SIZE); }
    }
    if(which == 0 || which == 2) {
        p = mmap(NULL, JIT_SIZE, 3, MAP_PRIVATE | MAP_ANON, -1, 0);
        if(p == MAP_FAILED) ecrire(o, "2 mmap RW : refuse (errno %d)\n", errno);
        else { tryCode(o, "2 mmap RW puis mprotect RX", p, p, 1); munmap(p, JIT_SIZE); }
    }
    if(which == 0 || which == 3) {
        fd = -1; caught = 0;
        if(__builtin_setjmp(guard) == 0) { guarded = 1; fd = (int)appel(533, 0, JIT_SIZE, 7); }
        guarded = 0;
        if(fd < 0) ecrire(o, "3 memoire JIT : creation refusee, erreur %d, signal %d\n", -fd, caught);
        else {
            alias = (int)appel(534, fd, 3, 0);
            p = mmap(NULL, JIT_SIZE, 5, MAP_SHARED, fd, 0);
            rc = errno;
            q = alias < 0 ? MAP_FAILED : mmap(NULL, JIT_SIZE, 3, MAP_SHARED, alias, 0);
            if(alias < 0 || p == MAP_FAILED || q == MAP_FAILED)
                ecrire(o, "3 memoire JIT : alias %d, vue RX %s (errno %d), vue RW %s\n", alias, p == MAP_FAILED ? "refusee" : "ok", rc, q == MAP_FAILED ? "refusee" : "ok");
            else tryCode(o, "3 memoire JIT, deux vues", q, p, 0);
        }
    }
    return 0;
}

/* ---- suspension de threads par exception ---- */
static volatile int raised;
static void onRaise(int sig, void *context) { raised = context != NULL ? 2 : 1; }
static void *spin(void *stop) { while(!*(volatile int *)stop) sceKernelUsleep(1000); return NULL; }
static int exceptions(Sortie *o) {
    static volatile int stop;
    pthread_t t;
    int rc, i;
    if(java_state == 2) { ecrire(o, "Java tourne et s'en sert : a essayer avant.\n"); return 1; }
    stop = raised = 0;
    rc = sceKernelInstallExceptionHandler(SIGUSR1, onRaise);
    ecrire(o, "installation 0x%x\n", rc);
    if(pthread_create(&t, NULL, spin, (void *)&stop) != 0) return 1;
    rc = sceKernelRaiseException(t, SIGUSR1);
    for(i = 0; i < 100 && !raised; i++) sceKernelUsleep(5000);
    stop = 1; pthread_join(t, NULL);
    ecrire(o, "envoi 0x%x, %s\n", rc, raised == 2 ? "MARCHE" : raised ? "recue sans contexte" : "jamais recue");
    return raised ? 0 : 1;
}

/* ---- erreurs mémoire rattrapées ---- HotSpot en dépend : le gestionnaire change le
 * contexte (ici rip et rax) et le programme doit reprendre là où on le lui dit. */
static volatile unsigned long sonde_reprise, sonde_vu[8];
static volatile int sonde_n;
static void sonde(int sig, void *info, void *context) {
    unsigned long *mc = (unsigned long *)((char *)context + 64);
    if(sonde_n++ > 3) _exit(3);
    sonde_vu[0] = sig; sonde_vu[1] = mc[20]; sonde_vu[2] = mc[17]; sonde_vu[3] = mc[23];
    sonde_vu[4] = (unsigned long)&mc; sonde_vu[5] = (unsigned long)info > 4096 ? *(unsigned long *)((char *)info + 24) : 0;
    sonde_vu[6] = mc[19];
    mc[20] = sonde_reprise; mc[7] = 777;
}
static void sonde2(int sig, void *context) { sonde(sig, NULL, context); }

static unsigned long lireAvecReprise(volatile void *p) {
    unsigned long v = 0, rip;
    __asm__ volatile("leaq 1f(%%rip), %1; movq %1, %2; movq (%3), %0; 1:"
                     : "=&a"(v), "=&r"(rip), "=m"(sonde_reprise) : "r"(p) : "memory");
    return v;
}

static int contexte(Sortie *o) {
    struct sigaction a, old[2];
    static const int sigs[2] = { SIGSEGV, SIGBUS };
    char *page = mmap(NULL, 0x8000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    int way, i, bad = 0;
    if(java_state == 2) { ecrire(o, "Java tourne : a essayer avant.\n"); return 1; }
    i = sceKernelMprotect(page, 0x4000, 0);
    ecrire(o, "page %p, mprotect NONE 0x%x\n", (void *)page, i);
    for(way = 0; way < 2; way++) {
        for(i = 0; i < 2; i++) {
            memset(&a, 0, sizeof(a));
            a.sa_handler = (void (*)(int))sonde; a.sa_flags = SA_SIGINFO;
            if(way == 0) sigaction(sigs[i], &a, &old[i]);
            else ecrire(o, "exception installee 0x%x\n", sceKernelInstallExceptionHandler(sigs[i], sonde2));
        }
        for(i = 0; i < 3; i++) {
            void *p = i == 0 ? (void *)16 : i == 1 ? page + 64 : (void *)0x7000000000000000UL;
            unsigned long v;
            sonde_n = 0; memset((void *)sonde_vu, 0, sizeof(sonde_vu));
            v = lireAvecReprise(p);
            ecrire(o, "%s, lecture %p : %s ; signal %lu, rip %lx, mc_addr %lx, si_addr %lx, rsp %lx, pile du gestionnaire %lx, err %lx\n",
                   way ? "exception" : "sigaction", p, v == 777 && sonde_n == 1 ? "MARCHE" : "ECHEC",
                   sonde_vu[0], sonde_vu[1], sonde_vu[2], sonde_vu[5], sonde_vu[3], sonde_vu[4], sonde_vu[6]);
            if(v != 777) bad = 1;
        }
        if(way == 1) for(i = 0; i < 2; i++) sceKernelRemoveExceptionHandler(sigs[i]);
    }
    munmap(page, 0x8000);
    catchCrashes();
    return bad;
}

/* ---- fichiers ---- */
static int lister(Sortie *o, const char *path) {
    char full[1024];
    struct dirent *e;
    struct stat s;
    DIR *d = opendir(path);
    if(d == NULL) { ecrire(o, "%s : errno %d\n", path, errno); return 1; }
    while((e = readdir(d)) != NULL) {
        snprintf(full, sizeof(full), "%s/%s", path, e->d_name);
        if(stat(full, &s) != 0) ecrire(o, "?            %s\n", e->d_name);
        else ecrire(o, "%12lld %s%s\n", (long long)s.st_size, e->d_name, S_ISDIR(s.st_mode) ? "/" : "");
    }
    closedir(d);
    return 0;
}

static int montrer(Sortie *o, const char *path, long last) {
    char b[8192];
    size_t n;
    FILE *f = fopen(path, "rb");
    if(f == NULL) { ecrire(o, "%s : errno %d\n", path, errno); return 1; }
    if(last > 0) { fseek(f, 0, SEEK_END); fseek(f, ftell(f) > last ? -last : 0, ftell(f) > last ? SEEK_END : SEEK_SET); }
    while((n = fread(b, 1, sizeof(b), f)) > 0 && sshWrite(o, b, (int)n) == 0) ;
    fclose(f);
    return 0;
}

/* Suit le journal pendant s secondes, ou jusqu'à la fin de Java si s vaut 0. */
static int suivre(Sortie *o, int s) {
    char b[8192];
    long pos = 0;
    int t = 0;
    size_t n;
    for(;;) {
        int over = s > 0 ? t >= s * 5 : java_state != 1 && java_state != 2;
        FILE *f = fopen(ATELIER "/journal.txt", "rb");
        fflush(stdout);
        if(f != NULL) {
            fseek(f, pos, SEEK_SET);
            while((n = fread(b, 1, sizeof(b), f)) > 0) { pos += n; if(sshWrite(o, b, (int)n) != 0) break; }
            fclose(f);
        }
        if(over || o->closed) return 0;
        sceKernelUsleep(200000); t++;
    }
}

static int ecran(Sortie *o) {       /* image PPM */
    int w, h, i;
    uint32_t *c = gfxCapture(&w, &h);
    unsigned char *q = (unsigned char *)c;
    if(c == NULL) return 1;
    ecrire(o, "P6\n%d %d\n255\n", w, h);
    for(i = 0; i < w * h; i++, q += 3) { uint32_t v = c[i]; q[0] = v >> 16; q[1] = v >> 8; q[2] = v; }
    sshWrite(o, c, w * h * 3);
    free(c);
    return 0;
}

/* Joueur à distance. Le client envoie I (veut une image) ou K suivi d'un Ordre.
 * Réponse à I : 6 entiers (largeur, hauteur, images montrées, état de Java, Mo libres en
 * mémoire flexible et directe), puis l'image réduite de moitié, en RVB. */
static int piloter(Sortie *o) {
    char c;
    Ordre k;
    while(sshRead(o, &c, 1) == 0) {
        if(c == 'K') { if(sshRead(o, &k, sizeof(k)) == 0) distantOrdre(&k); }
        else if(c == 'I' || c == 'J') {       /* I : image brute ; J : JPEG, avec deux nombres de plus */
            int w = 0, h = 0, x, y, i, t[8];
            uint32_t *p = gfxCapture(&w, &h);
            size_t flex = 0, direct = 0;
            off_t off;
            unsigned char *q, *img;
            if(p == NULL) w = h = 0;
            img = (unsigned char *)p;       /* réduite sur place */
            sceKernelAvailableFlexibleMemorySize(&flex);
            sceKernelAvailableDirectMemorySize(0, sceKernelGetDirectMemorySize(), 0, &off, &direct);
            t[0] = w / 2; t[1] = h / 2; t[2] = gfxImages(); t[3] = java_state; t[4] = flex >> 20; t[5] = direct >> 20;
            for(q = img, y = 0; y + 1 < h; y += 2) for(x = 0; x + 1 < w; x += 2) {
                const uint32_t *a = p + y * w + x, *b = a + w;
                uint32_t v[4] = { a[0], a[1], b[0], b[1] };
                for(i = 16; i >= 0; i -= 8) *q++ = ((v[0] >> i & 255) + (v[1] >> i & 255) + (v[2] >> i & 255) + (v[3] >> i & 255) + 2) >> 2;
            }
            t[6] = padMenu(); t[7] = 0;
            if(c == 'J') {
                uint8_t *j = malloc(t[0] * t[1] * 3 + 2048);
                if(j != NULL && p != NULL) t[7] = jpegEcrire(img, t[0], t[1], 88, j);
                sshWrite(o, t, sizeof(t));
                sshWrite(o, j, t[7]);
                free(j);
            } else {
                sshWrite(o, t, 24);
                sshWrite(o, img, t[0] * t[1] * 3);
            }
            free(p);
        }
        else break;
    }
    return 0;
}

/* Décompresse un fichier gzip : les programmes arrivent trois fois plus vite. */
static int degzip(Sortie *o, const char *src, const char *dst) {
    static unsigned char in[65536], out[65536];
    z_stream z;
    int f = open(src, O_RDONLY), g = -1, rc = Z_OK, n;
    long total = 0;
    memset(&z, 0, sizeof(z));
    if(f >= 0) g = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if(g < 0 || inflateInit2(&z, 31) != Z_OK) { ecrire(o, "errno %d\n", errno); if(f >= 0) close(f); if(g >= 0) close(g); return 1; }
    while(rc == Z_OK && (n = read(f, in, sizeof(in))) > 0) {
        z.next_in = in; z.avail_in = n;
        do {
            z.next_out = out; z.avail_out = sizeof(out);
            rc = inflate(&z, Z_NO_FLUSH);
            n = sizeof(out) - z.avail_out;
            if(write(g, out, n) != n) rc = Z_ERRNO;
            total += n;
        } while(rc == Z_OK && z.avail_out == 0);
        if(rc == Z_BUF_ERROR) rc = Z_OK;
    }
    inflateEnd(&z); close(f); close(g);
    if(rc == Z_STREAM_END) ecrire(o, "intact, %ld octets\n", total);     /* somme de contrôle vérifiée */
    else ecrire(o, "fichier abime (%d)\n", rc);
    return rc != Z_STREAM_END;
}

static int etat(Sortie *o) {
    static const char *const names[] = { "pas lance", "demande", "en cours", "fini" };
    struct { size_t size; char text[0x1C]; unsigned int v; } sw;
    char ip[16];
    size_t flex = 0;
    memset(&sw, 0, sizeof(sw)); sw.size = sizeof(sw);
    sceKernelGetSystemSwVersion(&sw);
    sceKernelAvailableFlexibleMemorySize(&flex);
    adresse(ip);
    off_t where = 0;
    size_t large = 0;
    sceKernelAvailableDirectMemorySize(0, sceKernelGetDirectMemorySize(), 0x4000, &where, &large);
    ecrire(o, "logiciel systeme %.27s (0x%08x)\nadresse %s, port %d\nplus grand bloc direct libre %zu Mo, flexible libre %zu Mo\n"
              "en marche depuis %lu s\nimages montrees %d\njava %s %s\n",
           sw.text, sw.v, ip, ATELIER_PORT, large >> 20, flex >> 20,
           sceKernelGetProcessTime() / 1000000, gfxImages(), names[java_state], java_args);
    return 0;
}

static const char help[] =
    "etat                    version, memoire, Java\n"
    "lanceur                 ce que montre le launcher\n"
    "touche NOM              appuie sur un bouton du launcher : haut bas gauche droite croix rond triangle carre l1 r1\n"
    "jit [1|2|3]             essais de memoire executable\n"
    "exceptions              essai de suspension d'un thread\n"
    "contexte                erreurs memoire rattrapees (pour HotSpot)\n"
    "reserve                 autotest de la memoire de HotSpot\n"
    "java FICHIER            lance Java avec ce fichier d'options (une fois par demarrage)\n"
    "journal [OCTETS]        sortie du programme (la fin seulement si OCTETS)\n"
    "suivre [SECONDES]       journal en direct ; sans duree : jusqu'a la fin de Java\n"
    "avant                   journal du demarrage precedent (plantage compris)\n"
    "ecran                   image affichee, en PPM\n"
    "piloter                 joueur a distance, protocole binaire\n"
    "ls [D] | cat F | rm F | rmdir D | mkdir D | mv A B    (chemins sans espace)\n"
    "degzip SOURCE DESTINATION   decompresse et verifie\n"
    "notifier TEXTE          message a l'ecran\n"
    "relancer [EBOOT]        redemarre l'atelier, ou un autre programme\n"
    "planter                 plantage volontaire, pour verifier la relance\n"
    "Fichiers : sftp ou scp, dossier " ATELIER "\n";

int commande(Sortie *o, const char *line) {
    char b[1024], *a, *c;
    int rc;
    snprintf(b, sizeof(b), "%s", line);
    a = b + strcspn(b, " ");
    if(*a) *a++ = 0;
    if(strcmp(b, "aide") == 0) { ecrire(o, "%s", help); return 0; }
    if(strcmp(b, "etat") == 0) return etat(o);
    if(strcmp(b, "jit") == 0) return jit(o, a);
#ifdef MOTEUR_HOTSPOT
    if(strcmp(b, "reserve") == 0) { sortie_reserve = o; return ps4_memoire_essai(direReserve); }
#endif
    if(strcmp(b, "contexte") == 0) return contexte(o);
    if(strcmp(b, "exceptions") == 0) return exceptions(o);
    if(strcmp(b, "journal") == 0) { fflush(stdout); return montrer(o, ATELIER "/journal.txt", atol(a)); }
    if(strcmp(b, "suivre") == 0) return suivre(o, atoi(a));
    if(strcmp(b, "avant") == 0) return montrer(o, ATELIER "/journal.1.txt", 0);
    if(strcmp(b, "ecran") == 0) return ecran(o);
    if(strcmp(b, "piloter") == 0) return piloter(o);
    if(strcmp(b, "notifier") == 0) { notifier(a); return 0; }
    if(strcmp(b, "ls") == 0) return lister(o, *a ? a : ATELIER);
    if(strcmp(b, "cat") == 0) return montrer(o, a, 0);
    if(strcmp(b, "java") == 0) {
        struct stat s;
        if(stat(a, &s) != 0) { ecrire(o, "%s introuvable\n", a); return 1; }
        if(java_state != 0) { ecrire(o, "deja lance : « relancer » d'abord\n"); return 1; }
        snprintf(java_args, sizeof(java_args), "%s", a);
        java_state = 1;
        return 0;
    }
    if(strcmp(b, "planter") == 0) { *(volatile int *)16 = 1; return 0; }
    if(strcmp(b, "touche") == 0) { ecranTouche(a); return 0; }
    if(strcmp(b, "lanceur") == 0) { ecrire(o, "%s\n", ecranOu()); return 0; }
    if(strcmp(b, "relancer") == 0) {
        ecrire(o, "redemarrage\n");
        relancer(*a ? a : "/app0/eboot.bin");
        ecrire(o, "refuse, voir le journal\n");
        return 1;
    }
    if(strcmp(b, "rm") == 0) rc = unlink(a);
    else if(strcmp(b, "rmdir") == 0) rc = rmdir(a);
    else if(strcmp(b, "mkdir") == 0) rc = mkdir(a, 0777);
    else if(strcmp(b, "degzip") == 0 && (c = strchr(a, ' ')) != NULL) { *c++ = 0; return degzip(o, a, c); }
    else if(strcmp(b, "mv") == 0 && (c = strchr(a, ' ')) != NULL) { *c++ = 0; rc = rename(a, c); }
    else { ecrire(o, "commande inconnue : %s\n%s", b, help); return 127; }
    if(rc != 0) ecrire(o, "errno %d\n", errno);
    return rc != 0;
}

#endif
/* ---- contrôles du démarrage ---- */
int sceKernelGetModuleList(int *list, size_t max, size_t *count);
int sceKernelDlsym(int module, const char *name, void **addr);

/* Fonctions du système absentes de cette console : les appeler ferme le programme.
 * La liste vient de l'exécutable (build_pkg.sh). */
static void verifierImports(void) {
    int mods[128], total = 0, missing = 0;
    size_t n = 0, i;
    char name[128];
    FILE *f = fopen("/app0/imports.txt", "r");
    if(f == NULL) return;
    if(sceKernelGetModuleList(mods, 128, &n) != 0) { printf("atelier: liste des modules refusee\n"); fclose(f); return; }
    while(fgets(name, sizeof(name), f) != NULL) {
        void *p = NULL;
        name[strcspn(name, "\n")] = 0;
        for(i = 0; i < n && p == NULL; i++) if(sceKernelDlsym(mods[i], name, &p) != 0) p = NULL;
        total++;
        if(p == NULL && missing++ < 40) printf("atelier: absente %s\n", name);
    }
    fclose(f);
    if(missing == total) printf("atelier: controle non pris en charge ici\n");
    printf("atelier: %d fonctions du systeme, %d absentes\n", total, missing);
}

static int existe(const char *path) { struct stat s; return stat(path, &s) == 0; }
static void poser(const char *path) { int fd = open(path, O_WRONLY | O_CREAT, 0666); if(fd >= 0) close(fd); }


/* Un jeu dit quel Java il veut par « -Dps4.java=17 » dans ses options (8 sinon). Si ce n'est pas le nôtre, on se relance
 * avec le bon moteur ; en quittant le jeu, l'application revient d'elle-même au premier. */
static int marqueMesa(char *m, size_t n) {       /* ce fichier dans le dossier du jeu : toujours Mesa */
    char l[4096]; FILE *f = fopen(java_args, "r"); int ok = 0;
    if(f == NULL) return 0;
    while(!ok && fgets(l, sizeof(l), f) != NULL && l[0] == '-') if(strncmp(l, "-Duser.dir=", 11) == 0) { l[strcspn(l, "\r\n")] = 0; snprintf(m, n, "%s/.mesa", l + 11); ok = 1; }
    fclose(f);
    return ok;
}
/* « -Dps4.gl=atelier » : le joueur veut notre OpenGL pour cette instance, ni marque ni secours. */
static int atelierImpose(void) {
    char l[4096]; FILE *f = fopen(java_args, "r"); int oui = 0;
    if(f == NULL) return 0;
    while(!oui && fgets(l, sizeof(l), f) != NULL && l[0] == '-') oui = strncmp(l, "-Dps4.gl=atelier", 16) == 0;
    fclose(f);
    return oui;
}
/* Moteur Java v (m : avec le pilote Mesa) : celui de la version Debug si elle tourne, sinon la mise à jour, sinon le PKG. */
static int trouverMoteur(char *o, size_t max, int v, int mesa) {
    const char *m = mesa ? "m" : "";
    if(debugActif(ATELIER)) { snprintf(o, max, ATELIER "/debug/java%d%s.elf", v, m); if(existe(o)) return 1; }
    snprintf(o, max, ATELIER "/java%d%s.elf", v, m);
    if(!existe(o)) snprintf(o, max, "/app0/java%d%s.elf", v, m);
    return existe(o);
}
/* Le jeu s'arrête en erreur après un shader que notre traducteur a refusé : on le relance avec le pilote Mesa, et on s'en souvient. */
extern int gl_refus;
void secoursMesa(void) {
#ifndef PS4_MESA
    char m[64], q[512];
    if(!gl_refus || atelierImpose()) return;
    if(!trouverMoteur(m, sizeof(m), PS4_JAVA, 1)) { printf("atelier: shaders refuses, et Mesa absent\n"); return; }
    if(marqueMesa(q, sizeof(q))) poser(q);
    printf("atelier: shaders refuses, on repart avec Mesa\n");
    preparerSuite(m, java_args);
#endif
}
static void choisirMoteur(void) {
    char l[4096], m[512];
    int v = 8, mesa = 0;
    FILE *f = fopen(java_args, "r");
    if(f == NULL) return;
    while(fgets(l, sizeof(l), f) != NULL && l[0] == '-') { sscanf(l, "-Dps4.java=%d", &v); if(strncmp(l, "-Dps4.gl=mesa", 13) == 0) mesa = 1; }
    fclose(f);
    if(v != 8 && !atelierImpose() && marqueMesa(m, sizeof(m)) && existe(m)) mesa = 1;
#ifdef PS4_MESA
    if(v == PS4_JAVA && mesa) return;
#else
    if((v == PS4_JAVA && !mesa) || (v == 8 && !mesa)) return;
#endif
    if(!trouverMoteur(m, sizeof(m), v, mesa)) { printf("atelier: ce jeu demande Java %d, absent\n", v); notifier("Java plus récent demandé par ce jeu : absent"); return; }
    printf("atelier: moteur %s\n", m);
    if(preparerSuite(m, java_args) == 0) relancer("/app0/eboot.bin");
}

#define SSH_COUPE -3
int atelierMain(void) {
    char ip[16] = "", old[16] = "-", line[128];
    int video, i, rc;

    mkdir(ATELIER, 0777);
    rename(ATELIER "/journal.1.txt", ATELIER "/journal.2.txt");
    rename(ATELIER "/journal.txt", ATELIER "/journal.1.txt");
    journal_fd = open(ATELIER "/journal.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("atelier: demarrage, programme en 0x%lx\n", (unsigned long)&atelierMain);
    catchCrashes();
    verifierImports();
    printf("atelier: reseau 0x%x", sceNetInit());
    printf(" 0x%x\n", sceNetCtlInit());
    /* accès distant : seulement si le propriétaire de la console a posé ce fichier */
#ifndef PUBLIC
    if(existe(ATELIER "/ssh.actif") || debugActif(ATELIER)) rc = sshStart();
    else
#endif
    { rc = SSH_COUPE; unlink(ATELIER "/nouveau.essai"); }
#ifndef PUBLIC
    printf("atelier: ssh %d\n", rc);
#endif
    /* si l'affichage a fait planter le lancement précédent, on s'en passe : SSH d'abord */
    if(existe(ATELIER "/affichage.essai")) { printf("atelier: affichage saute (rm " ATELIER "/affichage.essai)\n"); video = -1; }
    else {
        poser(ATELIER "/affichage.essai");
        video = gfxInit(1280, 720);
    }
    printf("atelier: affichage 0x%x\n", video);
    sceSystemServiceHideSplashScreen();
    if(java_demande != NULL) {      /* venu d'un autre moteur : on lance le jeu sans passer par l'écran */
        snprintf(java_args, sizeof(java_args), "%s", java_demande); java_state = 1;
        unlink(ATELIER "/affichage.essai");
    } else if(video == 0) ecranInit();

    for(i = 0; java_state != 1; i++) {
        if(i % (video == 0 ? 120 : 20) == 0) {
            adresse(ip);
            if(ip[0] && strcmp(ip, old) != 0) {
                strcpy(old, ip);
#ifndef PUBLIC
                if(rc != SSH_COUPE) {
                    snprintf(line, sizeof(line), rc == 0 ? "Atelier pret : %s port %d" : "Atelier : SSH en panne (%s %d)", ip, ATELIER_PORT);
                    notifier(line);
                }
#endif
                printf("atelier: adresse %s\n", ip);
            }
            sceSystemServicePowerTick();
        }
        if(video == 0) {
            snprintf(line, sizeof(line), "%s", !ip[0] ? "pas de réseau" : rc == SSH_COUPE ? "" : ip);
            if((video = ecranImage(line, java_args, sizeof(java_args))) == 1) break;        /* « Jouer » */
            if(video < 0) printf("atelier: affichage perdu\n");
            else if(i == 3) { unlink(ATELIER "/affichage.essai"); majConfirmer(ATELIER, VERSION_LANCEUR); }      /* premières images passées */
        } else sceKernelUsleep(100000);
    }
    majArreter();
    choisirMoteur();
    java_state = 2;
    printf("atelier: java %s\n", java_args);
    rc = runJava(java_args);
    printf("atelier: fin de java, code %d\n", rc);
    java_state = 3;
    for(;;) { sceKernelUsleep(30000000); sceSystemServicePowerTick(); }     /* SSH reste ouvert */
}
