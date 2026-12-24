/* Aléa de la variante PUBLIC, même source que l'atelier (ssh_ps4.c). libSceRandom n'est pas chargée d'office sur la
 * console : on demande au noyau. Sans hasard de qualité, pas de connexion sûre. */
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

int sysctl(const int *name, unsigned int n, void *old, size_t *oldlen, const void *new, size_t newlen);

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
        if(sysctl(name, 2, out, &k, NULL, 0) != 0 || k == 0) { printf("https: pas de source de hasard\n"); return -1; }
        out += k; n -= k;
    }
    return 0;
}
