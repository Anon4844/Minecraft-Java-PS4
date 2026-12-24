/* recents DOSSIER(shaders) : vérifie un par un les shaders de Minecraft 1.21.2 et plus (core, post), include compris. */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../ps4/glsl/glsl.h"
static const char *D;
static char *lire(const char *f) { FILE *h = fopen(f, "rb"); char *b; if(!h) return NULL; b = calloc(1, 1 << 18); fread(b, 1, (1 << 18) - 1, h); fclose(h); return b; }
static char vus[4096];
static void mettre(char *o, const char *s) {
    const char *p, *q;
    for(p = s; *p; p = q) {
        q = strchr(p, '\n'); q = q ? q + 1 : p + strlen(p);
        if(strncmp(p, "#moj_import", 11) == 0) {
            char i[128] = "", f[1024], *t, *n; sscanf(p, "#moj_import <%127[^>]", i); n = strchr(i, ':'); n = n ? n + 1 : i;
            snprintf(f, sizeof f, "|%s|", n); if(strstr(vus, f)) continue; strcat(vus, f);
            snprintf(f, sizeof f, "%s/include/%s", D, n); t = lire(f); if(t) { char *v = strstr(t, "#version"); mettre(o, v ? strchr(v, '\n') : t); strcat(o, "\n"); } else printf("import absent : %s\n", n);
        } else strncat(o, p, q - p);
    }
}
int main(int argc, char **argv) {
    static const char *const dossiers[] = { "core", "post", "program" }; int i, bons = 0, faux = 0;
    D = argv[1];
    for(i = 0; i < 3; i++) {
        char f[1024], log[2000], *s, *o; DIR *d; struct dirent *e;
        snprintf(f, sizeof f, "%s/%s", D, dossiers[i]); if((d = opendir(f)) == NULL) continue;
        while((e = readdir(d)) != NULL) {
            char *x = strrchr(e->d_name, '.');
            if(!x || (strcmp(x, ".vsh") && strcmp(x, ".fsh"))) continue;
            snprintf(f, sizeof f, "%s/%s/%s", D, dossiers[i], e->d_name); s = lire(f); o = calloc(1, 1 << 20); vus[0] = 0; mettre(o, s);
            if(glslVerifier(x[1] == 'v' ? GLSL_VS : GLSL_PS, o, log, sizeof log) == 0) bons++;
            else { faux++; printf("REFUS %s/%s : %s\n", dossiers[i], e->d_name, log); }
            free(s); free(o);
        }
        closedir(d);
    }
    printf("%d traduits, %d refuses\n", bons, faux); return faux != 0;
}
