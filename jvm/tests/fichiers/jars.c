/* Réserve de jars (ps4/fichiers_ps4.c) : bien plus de jars ouverts que de places, lus par plusieurs fils à la fois. */
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/resource.h>
#include <sys/uio.h>
#include <unistd.h>
#include "../../ps4/fichiers.h"
int __real_open(const char *, int, ...); int __real_close(int);
int __wrap_open(const char *p, int f, ...) { int r; do r = __real_open(p, f, 0644); while(r < 0 && errno == EMFILE && jarPlace() == 0); return jarOuvrir(r, p, f); }
int __wrap_close(int fd) { int r = jarFermer(fd); return r ? (r < 0 ? -1 : 0) : __real_close(fd); }
#define N 600
static int fd[N], fautes; static char d[300];
#define OUI(c) do { if(!(c)) { printf("faute ligne %d (%s)\n", __LINE__, strerror(errno)); __sync_add_and_fetch(&fautes, 1); } } while(0)
static unsigned char oct(int i, long o) { return (unsigned char)(i * 31 + o * 7 + (o >> 8)); }
static void *lire(void *a) {
    unsigned g = (long)a * 7919 + 1; int k, j; unsigned char b[300];
    for(k = 0; k < 40000; k++) { int i = rand_r(&g) % N; long o = rand_r(&g) % 9000; ssize_t n = pread(fd[i], b, 300, o); OUI(n == 300); for(j = 0; j < n; j += 37) if(b[j] != oct(i, o + j)) { OUI(0); break; } }
    return NULL;
}
int main(int c, char **v) {
    char p[400]; unsigned char b[10000]; int i, j; struct stat s; pthread_t t[8]; struct rlimit r = { 60, 60 };
    snprintf(d, sizeof(d), "%s", v[1]);
    for(i = 0; i < N; i++) { FILE *f; snprintf(p, sizeof(p), "%s/%d.jar", d, i); f = fopen(p, "wb"); for(j = 0; j < 10000; j++) b[j] = oct(i, j); fwrite(b, 1, 10000, f); fclose(f); }
    setrlimit(RLIMIT_NOFILE, &r);
    for(i = 0; i < N; i++) { snprintf(p, sizeof(p), "%s/%d.jar", d, i); fd[i] = open(p, O_RDONLY); OUI(fd[i] >= 0x4000); }
    for(i = 0; i < N; i++) { OUI(fstat(fd[i], &s) == 0 && s.st_size == 10000); OUI(lseek(fd[i], -10, SEEK_END) == 9990); OUI(read(fd[i], b, 100) == 10 && b[3] == oct(i, 9993)); OUI(read(fd[i], b, 100) == 0);
        OUI(lseek(fd[i], 100, SEEK_SET) == 100); { struct iovec w[2] = { { b, 5 }, { b + 5, 7 } }; OUI(readv(fd[i], w, 2) == 12 && b[11] == oct(i, 111)); } OUI(lseek(fd[i], 0, SEEK_CUR) == 112); }
    for(i = 0; i < 8; i++) pthread_create(&t[i], NULL, lire, (void *)(long)i);
    for(i = 0; i < 8; i++) pthread_join(t[i], NULL);
    snprintf(p, sizeof(p), "%s/ecrit.jar", d); j = open(p, O_RDWR | O_CREAT); OUI(j >= 0 && j < 0x4000); close(j);     /* écriture : vrai fichier */
    for(i = 0; i < 55; i++) { snprintf(p, sizeof(p), "%s/ecrit.jar", d); b[0] = i; j = dup(0); if(j < 0) break; }        /* plus de place du tout : un jar cède la sienne */
    j = open("/dev/null", O_RDONLY); OUI(j >= 0); close(j);
    for(i = 0; i < N; i++) OUI(close(fd[i]) == 0);
    OUI(close(fd[3]) == -1); OUI(pread(fd[3], b, 1, 0) == -1);
    snprintf(p, sizeof(p), "%s/5.jar", d); i = open(p, O_RDONLY); OUI(i == 0x4000); close(i);
    printf("%d faute(s)\n", fautes); return fautes != 0;
}
