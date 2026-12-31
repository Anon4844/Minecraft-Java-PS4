/* Heure juste sans changer l'horloge système : on la demande en SNTP (UDP 123) et l'écart, s'il dépasse 5 minutes, est
 * ajouté à l'heure réelle que voit tout notre programme. L'édition de liens fait passer chaque appel par ici (--wrap,
 * build_ps4.sh) : clock_gettime, donc aussi time et gettimeofday (musl), TLS, HotSpot et JDK. CLOCK_MONOTONIC et
 * nanoTime ne changent pas. Les échéances absolues sont rendues au noyau, qui ne connaît que son heure : on retire
 * l'écart. L'écart est gardé dans dossier/heure.txt pour le programme suivant (autre moteur Java) et sans réseau. */
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include "heure.h"

#ifndef HEURE_SERVEURS
#define HEURE_SERVEURS "time.cloudflare.com", "pool.ntp.org", "time.google.com"
#endif
#ifndef HEURE_PORT
#define HEURE_PORT 123
#endif
#ifndef HEURE_DELAI_MS
#define HEURE_DELAI_MS 1500                 /* attente d'une réponse */
#endif
#ifndef HEURE_PAUSES
#define HEURE_PAUSES 0, 3, 10, 30, 120      /* secondes avant chaque tour : le réseau peut arriver après nous */
#endif
#define SEUIL_MS   (300 * 1000LL)           /* en dessous, l'horloge de la console est laissée telle quelle */
#define PERIME_S   (30 * 86400LL)           /* un écart plus vieux n'est plus repris */

int __real_clock_gettime(clockid_t id, struct timespec *t);
int __real_pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *t);
int __real_pthread_mutex_timedlock(pthread_mutex_t *m, const struct timespec *t) __attribute__((weak));

static long long decalage;                  /* millisecondes ajoutées à l'heure du système */
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static char fichier[300];
static int serie, obtenu, en_cours, fige, origine;      /* origine : 0 aucune, 1 fichier, 2 serveur */

static long long lireDecalage(void) { return __atomic_load_n(&decalage, __ATOMIC_RELAXED); }
static long long brut(void) {               /* heure du système, en millisecondes */
    struct timespec t;
    __real_clock_gettime(CLOCK_REALTIME, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}
static long long monotone(void) {
    struct timespec t;
    __real_clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}
/* Date de compilation (secondes, un jour de marge pour le fuseau) : aucune heure juste ne peut être avant. */
static long long compilation(void) {
#ifdef HEURE_COMPILATION
    return HEURE_COMPILATION;
#else
    static const char mois[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char m[4] = { __DATE__[0], __DATE__[1], __DATE__[2], 0 };
    int a = atoi(__DATE__ + 7), j = atoi(__DATE__ + 4), n = (int)(strstr(mois, m) - mois) / 3 + 1;
    /* jours depuis 1970, l'année comptée à partir de mars */
    long y = a - (n <= 2), ere = y / 400, ae = y - ere * 400, ja = (153 * (n + (n > 2 ? -3 : 9)) + 2) / 5 + j - 1;
    return (ere * 146097 + ae * 365 + ae / 4 - ae / 100 + ja - 719468 - 1) * 86400LL;
#endif
}

/* ---- l'heure vue par le programme ---- */
static int reelle(clockid_t id) {           /* les horloges « réelles » du noyau (FreeBSD : 9, 10, 13 en plus de 0) */
#ifdef __ORBIS__
    return id == 0 || id == 9 || id == 10 || id == 13;
#else
    return id == CLOCK_REALTIME;
#endif
}
static void ajouter(struct timespec *t, long long ms) {
    long long ns = t->tv_nsec + (ms % 1000) * 1000000;
    t->tv_sec += ms / 1000;
    if(ns < 0) { ns += 1000000000; t->tv_sec--; } else if(ns >= 1000000000) { ns -= 1000000000; t->tv_sec++; }
    t->tv_nsec = ns;
}
int __wrap_clock_gettime(clockid_t id, struct timespec *t) {
    int rc = __real_clock_gettime(id, t);
    long long d = lireDecalage();
    if(rc == 0 && d != 0 && reelle(id)) ajouter(t, d);
    return rc;
}
int __wrap_sceKernelGettimeofday(struct timeval *tv) {          /* pilote Mesa */
    struct timespec t;
    if(__wrap_clock_gettime(CLOCK_REALTIME, &t) != 0) return -1;
    tv->tv_sec = t.tv_sec; tv->tv_usec = t.tv_nsec / 1000;
    return 0;
}
/* Une échéance absolue est prise sur l'horloge monotone (HotSpot 17 et plus, Mesa) ou sur l'heure corrigée : la seconde
 * seule est à ramener à l'heure du noyau. On reconnaît l'horloge à la plus proche (elles diffèrent de dizaines d'années). */
static const struct timespec *noyau(const struct timespec *t, struct timespec *autre) {
    long long d = lireDecalage(), s, mono, juste;
    if(d == 0 || t == NULL) return t;
    s = t->tv_sec; mono = monotone() / 1000; juste = (brut() + d) / 1000;
    if(llabs(s - mono) <= llabs(s - juste)) return t;
    *autre = *t;
    ajouter(autre, -d);
    if(autre->tv_sec < 0) { autre->tv_sec = 0; autre->tv_nsec = 0; }
    return autre;
}
int __wrap_pthread_cond_timedwait(pthread_cond_t *c, pthread_mutex_t *m, const struct timespec *t) {
    struct timespec a;
    return __real_pthread_cond_timedwait(c, m, noyau(t, &a));
}
int __wrap_pthread_mutex_timedlock(pthread_mutex_t *m, const struct timespec *t) {
    struct timespec a;
    return __real_pthread_mutex_timedlock != NULL ? __real_pthread_mutex_timedlock(m, noyau(t, &a)) : ENOSYS;
}

/* ---- demande SNTP ---- */
static uint32_t lire32(const unsigned char *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
/* 0 : écart mesuré (millisecondes) dans *ecart. -1 : pas de réponse, ou réponse refusée. */
static int demander(const char *nom, long long *ecart) {
    struct addrinfo voulu, *h = NULL;
    struct sockaddr_in a;
    unsigned char q[48], r[68];
    struct timespec t;
    long long depart, limite, reste, recu, s;
    uint64_t alea;
    int fd, rc = -1, i;

    memset(&voulu, 0, sizeof(voulu)); voulu.ai_family = AF_INET; voulu.ai_socktype = SOCK_DGRAM;
    if(getaddrinfo(nom, NULL, &voulu, &h) != 0 || h == NULL) return -1;      /* net_ps4.c sur la console */
    memset(&a, 0, sizeof(a)); a.sin_family = AF_INET; a.sin_port = htons(HEURE_PORT);
    a.sin_addr = ((struct sockaddr_in *)h->ai_addr)->sin_addr; freeaddrinfo(h);
    if((fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) return -1;
    /* à la place de notre heure, un nombre quelconque que le serveur doit renvoyer : rien n'est dit de la console */
    __real_clock_gettime(CLOCK_MONOTONIC, &t);
    alea = ((uint64_t)t.tv_sec << 32 ^ (uint64_t)t.tv_nsec ^ (uint64_t)(uintptr_t)&q) * 0x9E3779B97F4A7C15ULL | 1;
    memset(q, 0, sizeof(q)); q[0] = 0x23;           /* version 4, mode client */
    for(i = 0; i < 8; i++) q[40 + i] = alea >> (56 - 8 * i);
    depart = monotone(); limite = depart + HEURE_DELAI_MS;
    if(connect(fd, (struct sockaddr *)&a, sizeof(a)) != 0 || send(fd, q, sizeof(q), 0) != sizeof(q)) goto fin;
    while((reste = limite - monotone()) > 0) {
        struct timeval tv = { reste / 1000, (reste % 1000) * 1000 };
        fd_set f;
        ssize_t n;
        FD_ZERO(&f); FD_SET(fd, &f);
        if(select(fd + 1, &f, NULL, NULL, &tv) <= 0) break;
        if((n = recv(fd, r, sizeof(r), 0)) < 0) break;
        recu = monotone();
        if(n < 48 || memcmp(r + 24, q + 40, 8) != 0) continue;          /* pas la réponse à cette demande */
        if((r[0] & 7) != 4 || r[0] >> 6 == 3 || r[1] < 1 || r[1] > 15 || lire32(r + 40) == 0) break;
        s = (long long)lire32(r + 40) - 2208988800LL;
        if(!(r[40] & 0x80)) s += 0x100000000LL;                          /* après février 2036 */
        if(s < compilation() || s > compilation() + 30 * 365 * 86400LL) break;
        *ecart = s * 1000 + (((long long)lire32(r + 44) * 1000) >> 32) + (recu - depart) / 2 - brut();
        rc = 0;
        break;
    }
fin:
    close(fd);
    return rc;
}

static void appliquer(long long d, int d_ou) {
    if(fige) return;
    origine = d_ou;
    if(d != lireDecalage()) { __atomic_store_n(&decalage, d, __ATOMIC_RELAXED); __atomic_add_fetch(&serie, 1, __ATOMIC_RELEASE); }
}
static void garder(long long d) {
    char t[320], l[64];
    int fd, n;
    if(!fichier[0]) return;
    if(d == 0) { unlink(fichier); return; }
    snprintf(t, sizeof(t), "%s.tmp", fichier);
    n = snprintf(l, sizeof(l), "%lld %lld\n", d, brut() / 1000);
    if((fd = open(t, O_WRONLY | O_CREAT | O_TRUNC, 0666)) < 0) return;
    if(write(fd, l, n) != n) { close(fd); unlink(t); return; }
    close(fd);
    if(rename(t, fichier) != 0) unlink(t);
}
/* Sans réseau : le dernier écart, seulement si l'horloge n'a ni reculé ni trop avancé depuis la mesure. */
static void reprendre(void) {
    char l[64], *fin;
    long long d, mesure, ici;
    int fd = open(fichier, O_RDONLY), n;
    if(fd < 0) return;
    n = read(fd, l, sizeof(l) - 1); close(fd);
    if(n <= 0) return;
    l[n] = 0;
    d = strtoll(l, &fin, 10); mesure = strtoll(fin, NULL, 10); ici = brut() / 1000;
    if(llabs(d) <= SEUIL_MS || ici < mesure - 600 || ici > mesure + PERIME_S || ici + d / 1000 < compilation()) return;
    appliquer(d, 1);
}
static void *demandes(void *x) {
    static const char *const noms[] = { HEURE_SERVEURS };
    static const int pauses[] = { HEURE_PAUSES };
    long long ecart;
    unsigned tour, i;
    (void)x;
    for(tour = 0; tour < sizeof(pauses) / sizeof(*pauses) && !obtenu; tour++) {
        if(pauses[tour]) sleep(pauses[tour]);
        for(i = 0; i < sizeof(noms) / sizeof(*noms); i++) {
            if(demander(noms[i], &ecart) != 0) continue;
            if(llabs(ecart) <= SEUIL_MS) ecart = 0;
            pthread_mutex_lock(&verrou);
            appliquer(ecart, 2); garder(ecart);
            __atomic_store_n(&obtenu, 1, __ATOMIC_RELEASE);
            pthread_mutex_unlock(&verrou);
            printf("heure: %s repond, ecart %+lld s\n", noms[i], ecart / 1000);
            break;
        }
    }
    __atomic_store_n(&en_cours, 0, __ATOMIC_RELEASE);
    return NULL;
}
void heureRelancer(void) {
    pthread_attr_t a;
    pthread_t f;
    pthread_mutex_lock(&verrou);
    if(!obtenu && !en_cours && fichier[0]) {
        pthread_attr_init(&a); pthread_attr_setstacksize(&a, 512 * 1024);
        __atomic_store_n(&en_cours, 1, __ATOMIC_RELEASE);
        if(pthread_create(&f, &a, demandes, NULL) == 0) pthread_detach(f);
        else en_cours = 0;
        pthread_attr_destroy(&a);
    }
    pthread_mutex_unlock(&verrou);
}
void heureDemarrer(const char *dossier) {
    mkdir(dossier, 0777);
    snprintf(fichier, sizeof(fichier), "%s/heure.txt", dossier);
    reprendre();
    heureRelancer();
}
int heureAttendre(int ms) {
    long long limite = monotone() + ms;
    while(!__atomic_load_n(&obtenu, __ATOMIC_ACQUIRE) && __atomic_load_n(&en_cours, __ATOMIC_ACQUIRE) && monotone() < limite)
        usleep(20000);
    return __atomic_load_n(&obtenu, __ATOMIC_ACQUIRE);
}
void heureFiger(void) { pthread_mutex_lock(&verrou); fige = 1; pthread_mutex_unlock(&verrou); }
int heureSerie(void) { return __atomic_load_n(&serie, __ATOMIC_ACQUIRE); }
void heureEtat(char *o, size_t max) {
    static const char *const d_ou[] = { "systeme", "dernier ecart connu", "serveur" };
    char a[32], b[32];
    struct tm tm;
    long long d = lireDecalage();
    time_t s = brut() / 1000, c = s + d / 1000;
    strftime(a, sizeof(a), "%Y-%m-%d %H:%M:%S", gmtime_r(&s, &tm));
    strftime(b, sizeof(b), "%Y-%m-%d %H:%M:%S", gmtime_r(&c, &tm));
    snprintf(o, max, "heure systeme %s UTC, corrigee %s UTC (%+lld s, %s)", a, b, d / 1000, d_ou[origine]);
}
