/* Le rangement des textures sur un vrai OpenGL, sans fenêtre : ce que le jeu relit doit être ce qu'il a écrit. */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../../ps4/mesa/mesa.h"
void *mesaFonction(const char *n) { return (void *)eglGetProcAddress(n); }
int ps4_images_mo(int *s) { *s = 100; return 90; }
#define G(r, n, a) r (*n) a = rangementFonction(#n)
#define N 60
int main(void) {
    PFNEGLGETPLATFORMDISPLAYEXTPROC gp = (void *)eglGetProcAddress("eglGetPlatformDisplayEXT"); EGLDisplay d = gp(0x31DD, NULL, NULL); int a, b, i, k, f, fautes = 0; unsigned t[N], fb;
    static const int c3[] = { EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_NONE };
    if(!eglInitialize(d, &a, &b) || !eglBindAPI(EGL_OPENGL_API)) return puts("EGL absent"), 2;
    EGLContext c = eglCreateContext(d, EGL_NO_CONFIG_KHR, 0, c3); if(!eglMakeCurrent(d, 0, 0, c)) return puts("contexte"), 2;
    G(void, glGenTextures, (int, unsigned *)); G(void, glBindTexture, (int, unsigned)); G(void, glTexImage2D, (int, int, int, int, int, int, int, int, const void *)); G(void, glTexSubImage2D, (int, int, int, int, int, int, int, int, const void *));
    G(void, glGetTexImage, (int, int, int, int, void *)); G(void, glActiveTexture, (int)); G(void, glDeleteTextures, (int, const unsigned *)); G(void, glPixelStorei, (int, int)); G(int, glGetError, (void)); G(void, glGetIntegerv, (int, int *));
    G(void, glBindTextureUnit, (unsigned, unsigned)); G(void, glGetTextureImage, (unsigned, int, int, int, int, void *)); G(void, glGetTexLevelParameteriv, (int, int, int, int *)); G(void, glGenFramebuffers, (int, unsigned *)); G(void, glBindFramebuffer, (int, unsigned)); G(void, glFramebufferTexture2D, (int, int, int, unsigned, int)); G(const char *, glGetString, (int));
    int w = 512, h = 256, n = w * h; unsigned *p = malloc(n * 4), *q = malloc(n * 4 + 64);
    printf("%s\n", glGetString(0x1F01)); glGenTextures(N, t);
    #define COUL(i, k) ((i) % 7 == 6 ? (unsigned)((k) * 2654435761u ^ (i) * 40503u) * 2246822519u : (unsigned)((i) * 65537 + (k) / 97 * 3))
    for(i = 0; i < N; i++) { glBindTexture(0xDE1, t[i]); glTexImage2D(0xDE1, 0, i & 1 ? 0x1908 : 0x8058, w, h, 0, 0x1908, 0x1401, NULL); for(k = 0; k < n; k++) p[k] = COUL(i, k); glTexSubImage2D(0xDE1, 0, 0, 0, w, h, 0x1908, 0x1401, p); }
    glGenFramebuffers(1, &fb); glBindFramebuffer(0x8D40, fb); glFramebufferTexture2D(0x8D40, 0x8CE0, 0xDE1, t[3], 0);
    glActiveTexture(0x84C5); glBindTexture(0xDE1, t[4]); glActiveTexture(0x84C0); glBindTexture(0xDE1, t[5]);
    glPixelStorei(0x0CF2, 77); glPixelStorei(0x0D02, 0);
    for(f = 0; f < 900; f++) { rangementImage(); usleep(2000); if(f == 700) { glBindTexture(0xDE1, t[10]); p[0] = 0x12345678; glPixelStorei(0x0CF2, 0); glTexSubImage2D(0xDE1, 0, 0, 0, 1, 1, 0x1908, 0x1401, p); glPixelStorei(0x0CF2, 77); glBindTexture(0xDE1, t[5]); } }
    glGetIntegerv(0x0CF2, &a); if(a != 77) fautes++, puts("reglage du jeu perdu"); glGetIntegerv(0x8069, &a); if(a != (int)t[5]) fautes++, puts("liaison perdue");
    glGetIntegerv(0x84E0, &a); if(a != 0x84C0) fautes++, puts("unite perdue");
    for(i = 0; i < N; i++) {
        memset(q, 0, n * 4);
        if(i % 3 == 0) glGetTextureImage(t[i], 0, 0x1908, 0x1401, n * 4, q); else if(i % 3 == 1) { glBindTextureUnit(2, t[i]); glActiveTexture(0x84C2); glGetTexImage(0xDE1, 0, 0x1908, 0x1401, q); glActiveTexture(0x84C0); } else { glBindTexture(0xDE1, t[i]); glGetTexImage(0xDE1, 0, 0x1908, 0x1401, q); }
        for(k = 0; k < n; k++) if(q[k] != (i == 10 && k == 0 ? 0x12345678u : COUL(i, k))) { printf("texture %d differente au point %d\n", i, k); fautes++; break; }
    }
    glDeleteTextures(N, t); if((a = glGetError())) fautes++, printf("erreur GL 0x%x\n", a);
    printf(fautes ? "RANGEMENT : %d fautes\n" : "RANGEMENT OK\n", fautes); return fautes != 0;
}
