/* Chaque expression est calculée deux fois : par la puce simulée (valeurs inconnues d'avance) et par le traducteur
 * (valeurs écrites en clair), et comparée au résultat attendu. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "puce.h"
static const struct { const char *avant, *corps; float r[4]; } T[] = {
#include "cas.h"
};
int main(int argc, char **argv) {
    static const char *noms[] = { "a", "b", "c", "d", "i", "j", "k", "v", "w", "m", "n", "oui", "nn" };
    const float val[] = { 2.5f, -1.25f, .75f, 8 };
    int t, etape, rates = 0, n = sizeof(T) / sizeof(*T), seul = argc > 1 ? atoi(argv[1]) : -1;
    (void)noms; (void)val;
    for(t = 0; t < n; t++) if(seul < 0 || seul == t) for(etape = 0; etape < 3; etape++) {
        char s[8192], v[8192], log[2048]; GlslProgramme p; static Puce k; float u[256]; int i, j, x;
        static const char *decl[] = {   /* constantes, connues d'avance, attributs passés tels quels */
            "uniform float a, b, c, d; uniform int i, j, k; uniform vec4 v; uniform vec3 w; uniform mat4 m; uniform mat2 n; uniform bool oui, nn; uniform sampler2D T0, T1; uniform uint e;",
            "const float a = 2.5, b = -1.25, c = 0.75, d = 8.0; const int i = 7, j = -3, k = 2; const vec4 v = vec4(1, 2, 3, 4); const vec3 w = vec3(.5, -1.5, 2); const uint e = 4000000000u;"
            "const mat4 m = mat4(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,17); const mat2 n = mat2(1,2,3,5); const bool oui = true, nn = false; uniform sampler2D T0, T1;",
            "in float a, b, c, d; flat in int i, j, k; in vec4 v; in vec3 w; uniform mat4 m; uniform mat2 n; uniform bool oui, nn; uniform sampler2D T0, T1; flat in uint e;" };
        snprintf(s, sizeof(s), "#version 150\n%s\nout vec4 r;\n%s\nvoid main() { %s }\n", decl[etape], T[t].avant, T[t].corps);
        snprintf(v, sizeof(v), "#version 150\nin vec4 q; out float a, b, c, d; flat out int i, j, k; out vec4 v; out vec3 w; flat out uint e; void main() { gl_Position = q; a = 2.5; b = -1.25; c = 0.75; d = 8.0; i = 7; j = -3; k = 2; v = vec4(1,2,3,4); w = vec3(.5,-1.5,2); e = 4000000000u; }");
        if(glslLier(v, s, NULL, 0, &p, log, sizeof(log))) { printf("cas %d, passage %d : %s\n   %s\n", t, etape, T[t].corps, log); rates++; continue; }
        memset(&k, 0, sizeof(k)); memset(u, 0, sizeof(u));
        for(i = 0; i < p.nu; i++) {
            float *q = u + p.u[i].pos; const char *o = p.u[i].nom; int e;
            if(!o[1]) switch(o[0]) {
                case 'a': *q = 2.5f; break; case 'b': *q = -1.25f; break; case 'c': *q = .75f; break; case 'd': *q = 8; break;
                case 'i': e = 7; memcpy(q, &e, 4); break; case 'j': e = -3; memcpy(q, &e, 4); break; case 'k': e = 2; memcpy(q, &e, 4); break; case 'e': e = (int)4000000000u; memcpy(q, &e, 4); break;
                case 'v': for(j = 0; j < 4; j++) q[j] = j + 1; break; case 'w': q[0] = .5f; q[1] = -1.5f; q[2] = 2; break;
                case 'm': for(j = 0; j < 16; j++) q[j] = j < 15 ? j + 1 : 17; break; case 'n': q[0] = 1; q[1] = 2; q[2] = 3; q[3] = 5; break;
            } else if(!strcmp(o, "oui")) { e = 1; memcpy(q, &e, 4); }
        }
        k.u = u; k.nu = p.mots_u;
        puce(p.vs.code, &k);
        for(i = 1; i < 33; i++) memcpy(k.passe[i - 1], k.sortie[i], 16); memcpy(k.plat, k.passe, sizeof(k.plat));
        memset(k.v0, 0, sizeof(k.v0));
        { float f[4] = { 10.5f, 20.5f, .25f, 2 }; memcpy(k.v0 + 2, f, 16); }
        puce(p.ps.code, &k); x = k.instr;
        for(i = 0; i < 4; i++) { float d = fabsf(k.sortie[0][i] - T[t].r[i]); if(!(d <= 2e-5f * (1 + fabsf(T[t].r[i]))) && !(k.garde == 0 && T[t].r[i] == -999)) { printf("cas %d, passage %d : %s\n   obtenu %g %g %g %g (garde %d), attendu %g %g %g %g\n", t, etape, T[t].corps, k.sortie[0][0], k.sortie[0][1], k.sortie[0][2], k.sortie[0][3], k.garde, T[t].r[0], T[t].r[1], T[t].r[2], T[t].r[3]); rates++; break; } }
        if(T[t].r[0] != -999 && k.garde == 0) { printf("cas %d : pixel abandonne a tort\n", t); rates++; }
        if(seul >= 0) printf("passage %d : %d instructions, v%d s%d\n", etape, x, p.ps.vgpr, p.ps.sgpr);
        glslLiberer(&p);
    }
    printf("%d cas x 3, %d rates\n", n, rates);
    return rates != 0;
}
