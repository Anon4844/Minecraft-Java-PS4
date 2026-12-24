/* Essai sur PC : la même logique SSH (serveur.c, commandes.c, memoire.c) sous Linux, sur 127.0.0.1. */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "../commun.h"

void journal(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt); vfprintf(stderr, fmt, ap); va_end(ap);
}
int ps4Seed(unsigned char *out, unsigned int n) { return getrandom(out, n, 0) == (ssize_t)n ? 0 : -1; }
void sysNotifier(const char *t) { journal("notification : %s\n", t); }
void sysEtat(char *out, size_t n) { snprintf(out, n, "essai sur PC, pid %d\n", (int)getpid()); }
int sysLancer(const char *t, char *out, size_t n) { snprintf(out, n, "pas de lancement sur PC (%s)", t); return 1; }
int sysTourne(const char *t) { return -1; }
void sysPreparerSocket(int fd) { }       /* PC : SIGPIPE est ignoré dans main (la PS4 pose SO_NOSIGPIPE) */
long sysMaintenant(void) { return time(NULL); }

int main(void) {
    signal(SIGPIPE, SIG_IGN);
    mkdir(DOSSIER, 0700);
    if(serveurOuvrir() != 0) { journal(errno == EADDRINUSE ? "deja en marche\n" : "demarrage impossible\n"); return 1; }
    journal("pret\n");
    serveurTourner();
    return 0;
}
