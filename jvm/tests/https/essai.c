/* essai [-f FILS] URL... : ce que https.c répond ; avec -f, FILS threads demandent chacun toutes les adresses. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "https.h"
int ps4Seed(unsigned char *o, unsigned n) { FILE *f = fopen("/dev/urandom", "rb"); int ok = f && fread(o, 1, n, f) == n; if(f) fclose(f); return ok ? 0 : -1; }
static char **urls;
static int nurls, rates;
typedef struct { long octets; unsigned somme; } Recu;
static int recevoir(void *q, const void *d, int n) {
    Recu *r = q; const unsigned char *p = d; int i;
    r->octets += n;
    for(i = 0; i < n; i++) r->somme = r->somme * 31 + p[i];
    return 0;
}
static void *fil(void *a) {
    Connexion *c = httpsOuvrir(); int i;
    for(i = 0; i < nurls; i++) {
        Recu r = { 0 };
        int code = httpsDemander(c, urls[i], NULL, NULL, recevoir, &r);
        if(code == 200) printf("200 %ld %08x\n", r.octets, r.somme);
        else { printf("%d %s\n", code, https_erreur); __sync_fetch_and_add(&rates, 1); }
    }
    httpsFermer(c);
    return a;
}
int main(int c, char **a) {
    pthread_t f[16]; int i, n = 1, d = 1;
    struct timespec t0, t1, u;
    if(c > 2 && !strcmp(a[1], "-f")) { n = atoi(a[2]); d = 3; }
    if(n < 1 || n > 16 || httpsInit() != 0) return 2;
    urls = a + d; nurls = c - d;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for(i = 0; i < n; i++) pthread_create(&f[i], NULL, fil, NULL);
    for(i = 0; i < n; i++) pthread_join(f[i], NULL);
    clock_gettime(CLOCK_MONOTONIC, &t1); clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &u);
    fprintf(stderr, "%.2f s, processeur %.2f s\n", t1.tv_sec - t0.tv_sec + (t1.tv_nsec - t0.tv_nsec) / 1e9, u.tv_sec + u.tv_nsec / 1e9);
    return rates != 0;
}
