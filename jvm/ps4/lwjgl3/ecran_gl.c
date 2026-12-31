/* Ce que LWJGL 3 demande d'OpenGL en plus de gl.c.
 * Minecraft dessine dans un tampon d'image puis le recopie à l'écran : le tampon principal, c'est directement
 * l'écran, et la recopie n'est pas faite. Les autres tampons (effets à shaders, absents) ne reçoivent rien. */
#include <string.h>
#include "lwjgl3.h"
#include "duo.h"
int gl3Programme(void); int gl3Vao(void);
#define NFB 256
static struct { char pris; int couleur; } fb[NFB];
DUO
static int lie, ecran_fb, ecran_tex, larg, haut;
DUO_FIN

void l3Taille(int w, int h) { larg = w; haut = h; }
void l3Ecran(int t[2]) { t[0] = larg; t[1] = haut; }
static void suivre(void) { gl_muet = lie != 0 && lie != ecran_fb; }
L3(const char *, glGetString)(int q) {
    if(gl_trois) return q == 0x1F02 ? "3.2 PS4" : q == 0x8B8C ? "1.50" : q == 0x1F03 ? "" : gl_GetString(q);
    if(q == 0x1F02) return "2.1 PS4";
    if(q == 0x8B8C) return "1.20";
    if(q == 0x1F03) return "GL_EXT_blend_func_separate GL_ARB_multitexture GL_ARB_framebuffer_object";
    return gl_GetString(q);
}
L3(void, glGetIntegerv)(int p, int64_t out) {
    if(gl_trois) switch(p) {     /* 3.2, sans extension, profil sans fonctions fixes */
        case 0x821B: *(int *)out = 3; return; case 0x821C: *(int *)out = 2; return; case 0x821D: case 0x821E: *(int *)out = 0; return; case 0x9126: *(int *)out = 1; return;
        case 0x84E2: case 0x8872: case 0x8B4D: *(int *)out = 16; return; case 0x8B4A: case 0x8B49: *(int *)out = 1024; return;
        case 0x8B8D: *(int *)out = gl3Programme(); return; case 0x85B5: *(int *)out = gl3Vao(); return;
    }
    if(p == 0x821B || p == 0x821C || p == 0x821D) { *(int *)out = 0; return; }      /* version 3 : non */
    if(p == 0x8CA6 || p == 0x8CAA) { *(int *)out = lie; return; }
    gl_GetIntegerv(p, out);
}
L3(void, glGenFramebuffers)(int n, int64_t out) {
    int i, *o = (int *)out;
    for(i = 1; i < NFB && n > 0; i++) if(!fb[i].pris) { fb[i].pris = 1; fb[i].couleur = 0; *o++ = i; n--; }
    while(n-- > 0) *o++ = 0;
}
L3(void, glDeleteFramebuffers)(int n, int64_t in) {
    const int *v = (const int *)in;
    for(; n > 0; n--, v++) if(*v > 0 && *v < NFB) {
        fb[*v].pris = 0;
        if(*v == ecran_fb) ecran_fb = gl_tex_ecran = 0;
        if(*v == lie) lie = 0;
    }
    suivre();
}
L3(uint8_t, glIsFramebuffer)(int f) { return f > 0 && f < NFB && fb[f].pris; }
L3(void, glBindFramebuffer)(int cible, int f) { if(cible != 0x8CA8 && f >= 0 && f < NFB) lie = f; suivre(); }
L3(int, glCheckFramebufferStatus)(int cible) { return 0x8CD5; }
L3(void, glFramebufferTexture2D)(int cible, int point, int ct, int tex, int niveau) {
    if(point != 0x8CE0 || lie == 0) return;
    fb[lie].couleur = tex;
    if(ecran_fb == 0 && glTexTaille(tex, larg, haut)) { ecran_fb = lie; gl_tex_ecran = tex; }
    suivre();
}
L3(void, glBlitFramebuffer)(int a, int b, int c, int d, int e, int f, int g, int h, int masque, int filtre) { }

/* Position dans le tampon de sommets lié, ou adresse. */
static int tampon(void) { int b; gl_GetIntegerv(0x8894, (int64_t)&b); return b; }
L3(void, glVertexPointer)(int n, int t, int pas, int64_t p) { if(tampon()) gl_VertexPointerBO(n, t, pas, p); else gl_VertexPointer(n, t, pas, p); }
L3(void, glColorPointer)(int n, int t, int pas, int64_t p) { if(tampon()) gl_ColorPointerBO(n, t, pas, p); else gl_ColorPointer(n, t, pas, p); }
L3(void, glTexCoordPointer)(int n, int t, int pas, int64_t p) { if(tampon()) gl_TexCoordPointerBO(n, t, pas, p); else gl_TexCoordPointer(n, t, pas, p); }
L3(void, glNormalPointer)(int t, int pas, int64_t p) { if(tampon()) gl_NormalPointerBO(t, pas, p); else gl_NormalPointer(t, pas, p); }

/* 1.14 et 1.15 rangent la profondeur dans un tampon à part : c'est celle de l'écran. */
L3(void, glGenRenderbuffers)(int n, int64_t out) { static int suite; int *o = (int *)out; while(n-- > 0) *o++ = ++suite; }
L3(void, glDeleteRenderbuffers)(int n, int64_t in) { }
L3(void, glBindRenderbuffer)(int cible, int r) { }
L3(void, glRenderbufferStorage)(int cible, int format, int w, int h) { }
L3(void, glFramebufferRenderbuffer)(int cible, int point, int ct, int r) { }
