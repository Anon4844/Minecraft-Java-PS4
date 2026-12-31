/* Essai du chargeur sur PC : la vraie glibc répond à la place de linux.c, sauf pour les fils et les exceptions, que le chargeur doit savoir faire. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../ps4/linux/linux.h"
void *linuxFonction(const char *n) {
    if(!strcmp(n, "__tls_get_addr")) return (void *)soVariable;
    if(!strcmp(n, "_dl_find_object")) return (void *)soObjet;
    if(!strcmp(n, "dl_iterate_phdr")) return (void *)soParcourir;
    if(!strcmp(n, "__cxa_thread_atexit_impl")) return (void *)soDestructeur;
    if(!strcmp(n, "__cxa_atexit") || !strcmp(n, "__cxa_finalize")) return (void *)dlsym(RTLD_DEFAULT, "getpid");
    if(!strncmp(n, "_Z", 2) || !strncmp(n, "__cxa", 5) || !strncmp(n, "_Unwind", 7) || !strncmp(n, "__gxx", 5)) return NULL;
    return dlsym(RTLD_DEFAULT, n);
}
static So *essai;
static void *fil(void *a) { int (*f)(int) = soSymbole(essai, "essai_exception"); int (*v)(void) = soSymbole(essai, "essai_fil"); int i, r = 0; for(i = 0; i < 1000; i++) if(f(i) != i * 2) r = 1; v(); if(v() != 2) r = 1; soFilFini(); (void)a; return (void *)(intptr_t)r; }
int main(int c, char **a) {
    int i; pthread_t t[8]; void *r; long rates = 0;
    for(i = 1; i < c; i++) { So *s = soOuvrir(a[i]); if(s == NULL) { printf("REFUSEE %s : %s\n", a[i], soErreur()); rates++; } else if(strstr(a[i], "essai.so")) essai = s; }
    if(essai != NULL) {
        for(i = 0; i < 8; i++) pthread_create(&t[i], NULL, fil, NULL);
        for(i = 0; i < 8; i++) { pthread_join(t[i], &r); rates += (long)r; }
        int (*n)(void) = soSymbole(essai, "essai_detruits"); int (*m)(void) = soSymbole(essai, "essai_mots");
        printf("exceptions et variables par fil : %s ; objets detruits %d sur 8 ; texte C++ %d\n", rates ? "RATE" : "bon", n(), m());
        if(n() != 8 || m() != 42) rates++;
    }
    printf(rates ? "RATE\n" : "LINUX OK\n"); return rates != 0;
}
