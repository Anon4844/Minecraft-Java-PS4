/* post DOSSIER(shaders) < liste de program/NOM.json : les shaders de post-traitement d'avant la 1.17 (GLSL 110 et 120),
 * traduits puis exécutés sur la puce simulée. Sa texture rend (u, v, niveau, numéro) : assez pour vérifier par le calcul
 * les programmes du contour lumineux (entity_sobel, blur avec son rayon fixé comme le fait shaders_gl.c, blit).
 * gcc -O1 tests/glsl/post.c tests/glsl/puce.c ps4/glsl/{lecture,calcul,gcn}.c -lm */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "puce.h"
static char *lire(const char *f) { FILE *h = fopen(f, "rb"); char *b; if(!h) return NULL; b = calloc(1, 1 << 18); if(fread(b, 1, (1 << 18) - 1, h) == 0) b[0] = 0; fclose(h); return b; }
static void champ(const char *j, const char *c, char *o) { const char *p = strstr(j, c); *o = 0; if(p) sscanf(p + strlen(c), " : \"%127[^\"]", o); }
static void poser(GlslProgramme *p, float *u, const char *nom, const float *v, int n) {
    int i;
    for(i = 0; i < p->nu; i++) if(!strcmp(p->u[i].nom, nom)) memcpy(u + p->u[i].pos, v, n * 4);
}
/* Le sommet (960, 540) d'une image 1920 x 1080, puis le pixel qui reçoit exactement ses valeurs. */
static int executer(const char *vs, const char *fs, float rayon, float out[4], int *mots) {
    GlslProgramme p; char log[512]; static Puce k; static float u[1024];
    static const float proj[16] = { 2 / 1920.f,0,0,0, 0,2 / 1080.f,0,0, 0,0,-.002f,0, -1,-1,-1,1 }, taille[2] = { 1920, 1080 }, un[4] = { 1, 1, 1, 1 }, dir[2] = { 1, 0 };
    float pos[4] = { 960, 540, 0, 1 };
    int i;
    if(glslLier(vs, fs, NULL, 0, &p, log, sizeof log)) { printf("   %s\n", log); return 1; }
    memset(&k, 0, sizeof k); memset(u, 0, sizeof u);
    poser(&p, u, "ProjMat", proj, 16); poser(&p, u, "InSize", taille, 2); poser(&p, u, "OutSize", taille, 2); poser(&p, u, "AuxSize0", taille, 2);
    poser(&p, u, "ColorModulate", un, 4); poser(&p, u, "BlurDir", dir, 2); poser(&p, u, "Radius", &rayon, 1);
    if(p.na != 1 || strcmp(p.a[0].nom, "Position") || p.mots_u > 1000) { printf("   attribut inattendu\n"); return 1; }
    k.u = u; k.nu = p.mots_u; memcpy(k.attr[p.a[0].pos], pos, 16);
    puce(p.vs.code, &k);
    for(i = 1; i < 33; i++) memcpy(k.passe[i - 1], k.sortie[i], 16);
    memcpy(k.plat, k.passe, sizeof k.plat); memset(k.v0, 0, sizeof k.v0);
    puce(p.ps.code, &k);
    memcpy(out, k.sortie[0], 16); if(mots) *mots = p.ps.mots;
    glslLiberer(&p);
    return 0;
}
int main(int argc, char **argv) {
    char l[256], ch[1024], v[128], f[128], *j, *vs, *fs; int n = 0, rates = 0, i;
    while(fgets(l, sizeof l, stdin)) {
        float o[4], att[4] = { 0 }, rayon = 2; int verif = 0, mots;
        l[strcspn(l, "\n")] = 0;
        snprintf(ch, sizeof ch, "%s/%s", argv[1], l); if((j = lire(ch)) == NULL) continue;
        champ(j, "\"vertex\"", v); champ(j, "\"fragment\"", f);
        snprintf(ch, sizeof ch, "%s/program/%s.vsh", argv[1], v); vs = lire(ch);
        snprintf(ch, sizeof ch, "%s/program/%s.fsh", argv[1], f); fs = lire(ch);
        if(!vs || !fs) { printf("%s : sources absentes\n", l); rates++; continue; }
        if(!strcmp(f, "blit")) verif = 1, att[0] = .5f, att[1] = strcmp(v, "flip") ? .5f : -.5f;     /* flip.vsh retourne v */
        if(!strcmp(f, "entity_sobel")) verif = 1;     /* texture d'alpha nul : noir et transparent */
        if(!strcmp(f, "blur")) {
            char *p = strstr(fs, "-Radius; r <= Radius;"), *s;
            if(p) { s = malloc(strlen(fs) + 64); sprintf(s, "%.*s-%f; r <= %f;%s", (int)(p - fs), fs, rayon, rayon, p + strlen("-Radius; r <= Radius;"));
                if(executer(vs, fs, rayon, o, &mots) || fabsf(o[0] - .5f) > 1e-4f) { printf("%s : ECHEC sans variante (%g)\n", l, o[0]); rates++; } else printf("%s : sans variante %d mots", l, mots);
                fs = s; verif = 1, att[0] = .5f, att[1] = .5f;
            }
        }
        if(!strcmp(f, "blobs2")) { printf("%s : ignoré (boucles imbriquées, pas traduit)\n", l); continue; }
        n++;
        if(executer(vs, fs, rayon, o, &mots)) { printf("%s : ECHEC\n", l); rates++; continue; }
        if(!strcmp(f, "blur")) printf(", avec %d mots\n", mots);
        if(verif) for(i = 0; i < 4; i++) if(fabsf(o[i] - att[i]) > 1e-3f) { printf("%s : obtenu %g %g %g %g, attendu %g %g %g %g\n", l, o[0], o[1], o[2], o[3], att[0], att[1], att[2], att[3]); rates++; break; }
    }
    printf("%d programmes exécutés, %d ratés\n", n, rates);
    return rates != 0;
}
