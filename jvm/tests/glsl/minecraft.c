/* minecraft DOSSIER(shaders) : traduit chaque programme décrit par core/*.json et program/*.json. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../ps4/glsl/glsl.h"
static const char *D;
static char *lire(const char *f) { FILE *h = fopen(f, "rb"); char *b; if(!h) return NULL; b = calloc(1, 1 << 18); fread(b, 1, (1 << 18) - 1, h); fclose(h); return b; }
static char *source(const char *d, const char *n, const char *ext) {
    char f[1024], *s, *o, *p, *q;
    snprintf(f, sizeof f, "%s/%s/%s.%s", D, d, n, ext);
    if((s = lire(f)) == NULL) return NULL;
    o = calloc(1, 1 << 19);
    for(p = s; *p; p = q) {     /* #moj_import, comme le jeu */
        q = strchr(p, '\n'); q = q ? q + 1 : p + strlen(p);
        if(!strncmp(p, "#moj_import", 11)) { char i[128], *t; sscanf(p, "#moj_import <%127[^>]", i); snprintf(f, sizeof f, "%s/include/%s", D, i); t = lire(f); if(t) { strcat(o, strchr(t, '\n')); strcat(o, "\n"); } }
        else strncat(o, p, q - p);
    }
    return o;
}
static void champ(const char *j, const char *c, char *o) { const char *p = strstr(j, c); *o = 0; if(p) sscanf(p + strlen(c), " : \"%127[^\"]", o); if(p && !*o) sscanf(p + strlen(c), ": \"%127[^\"]", o); }
int main(int argc, char **argv) {
    char l[256], v[128], f[128], log[2048], *j, *vs, *fs; int n = 0, bons = 0; D = argv[1];
    while(fgets(l, sizeof l, stdin)) {
        GlslProgramme p; char *b = strchr(l, '/'); l[strcspn(l, "\n")] = 0; char ch[512]; snprintf(ch, sizeof ch, "%s/%s", D, l);
        j = lire(ch); champ(j, "\"vertex\"", v); champ(j, "\"fragment\"", f); *b = 0;
        vs = source(l, v, "vsh"); fs = source(l, f, "fsh"); n++;
        if(!vs || !fs) { printf("%-45s sources absentes (%s, %s)\n", b + 1, v, f); continue; }
        if(glslLier(vs, fs, NULL, 0, &p, log, sizeof log)) { printf("%-45s ECHEC %s\n", b + 1, log); continue; }
        bons++;
        if(argc > 2 || *log) printf("%-45s vs %4d mots v%-3d s%-3d ps %5d mots v%-3d s%-3d passe %d %s\n", b + 1, p.vs.mots, p.vs.vgpr, p.vs.sgpr, p.ps.mots, p.ps.vgpr, p.ps.sgpr, p.nparam, log);
        glslLiberer(&p); free(j); free(vs); free(fs);
    }
    printf("%d programmes, %d traduits\n", n, bons); return n != bons;
}
