/* Les réserves de fils de Java (ps4/fils_java) voyagent dans le launcher : la liste des mises à jour est fermée (bascule.h), et un
 * launcher déjà installé refuserait une publication qui nomme un fichier de plus. Écrites à côté des autres jars quand elles changent. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "fils_java.h"
#define JAR(v) __asm__(".section .rodata\n.balign 16\nfils" #v ":\n.incbin \"ps4-fils" #v ".jar\"\nfils" #v "_fin:\n.previous\n"); \
    extern const unsigned char fils##v[] __asm__("fils" #v), fils##v##_fin[] __asm__("fils" #v "_fin");
JAR(17) JAR(21) JAR(25)
int filsJavaPoser(const char *racine, int java, char *f, int max) {
    const unsigned char *d = java == 17 ? fils17 : java == 21 ? fils21 : java == 25 ? fils25 : NULL;
    const unsigned char *fin = java == 17 ? fils17_fin : java == 21 ? fils21_fin : fils25_fin;
    char t[520];
    unsigned char *lu;
    long n, k = -1;
    FILE *h;
    if(d == NULL || snprintf(f, max, "%s/ps4/ps4-fils%d.jar", racine, java) >= max) return -1;
    n = fin - d;
    if((lu = malloc(n + 1)) != NULL && (h = fopen(f, "rb")) != NULL) { k = fread(lu, 1, n + 1, h); fclose(h); }
    if(k == n && memcmp(lu, d, n) == 0) { free(lu); return 0; }
    free(lu);
    snprintf(t, sizeof(t), "%s.nv", f);
    if((h = fopen(t, "wb")) == NULL) return -1;
    k = fwrite(d, 1, n, h);
    if(fclose(h) != 0 || k != n) { unlink(t); return -1; }
    unlink(f);
    return rename(t, f);
}
