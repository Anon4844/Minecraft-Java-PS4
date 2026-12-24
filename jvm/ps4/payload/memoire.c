/* Allocateur minimal : le payload vit dans un processus qui n'est pas le sien,
 * il ne touche donc ni à son tas ni à une libc initialisée par un autre. */
#include <pthread.h>
#include <string.h>
#include <sys/mman.h>
#include "commun.h"

typedef struct Bloc { size_t taille; struct Bloc *suivant; } Bloc;     /* taille : en-tête compris */
static Bloc *libres;                    /* triés par adresse, voisins fusionnés */
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
#define ARENE (1UL << 20)

static void rendre(Bloc *b) {           /* verrou tenu */
    Bloc **p = &libres, *avant = NULL;
    while(*p != NULL && *p < b) { avant = *p; p = &(*p)->suivant; }
    b->suivant = *p; *p = b;
    if(b->suivant != NULL && (char *)b + b->taille == (char *)b->suivant) { b->taille += b->suivant->taille; b->suivant = b->suivant->suivant; }
    if(avant != NULL && (char *)avant + avant->taille == (char *)b) { avant->taille += b->taille; avant->suivant = b->suivant; }
}

void *memAllouer(size_t n) {
    Bloc **p, *b = NULL;
    size_t t;
    int essai;
    if(n > (1UL << 30)) return NULL;
    t = (n + sizeof(Bloc) + 15) & ~15UL;
    pthread_mutex_lock(&verrou);
    for(essai = 0; essai < 2 && b == NULL; essai++) {
        for(p = &libres; *p != NULL; p = &(*p)->suivant) if((*p)->taille >= t) break;
        if(*p != NULL) {
            b = *p;
            if(b->taille >= t + 64) {
                Bloc *reste = (Bloc *)((char *)b + t);
                reste->taille = b->taille - t; reste->suivant = b->suivant;
                b->taille = t; *p = reste;
            } else *p = b->suivant;
        } else {
            size_t a = (t + ARENE - 1) & ~(ARENE - 1);
            Bloc *neuf = mmap(NULL, a, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
            if(neuf == MAP_FAILED) break;
            neuf->taille = a;
            rendre(neuf);
        }
    }
    pthread_mutex_unlock(&verrou);
    return b != NULL ? b + 1 : NULL;
}

void memRendre(void *p) {
    if(p == NULL) return;
    pthread_mutex_lock(&verrou);
    rendre((Bloc *)p - 1);
    pthread_mutex_unlock(&verrou);
}

void *memRetailler(void *p, size_t n) {
    void *q;
    size_t vieux;
    if(p == NULL) return memAllouer(n);
    vieux = ((Bloc *)p - 1)->taille - sizeof(Bloc);
    if(n <= vieux) return p;
    if((q = memAllouer(n)) != NULL) { memcpy(q, p, vieux); memRendre(p); }
    return q;
}
