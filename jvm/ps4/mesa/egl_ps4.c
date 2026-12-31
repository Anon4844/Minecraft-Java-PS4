/* Pilote de secours : OpenGL de Mesa (radeonsi) à la place du nôtre, demandé par « -Dps4.gl=mesa ».
 * Mesa ouvre lui-même la sortie vidéo : gfxCeder() lui laisse la place et la mémoire. */
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <EGL/egl.h>
#include "../gfx/gfx.h"
#include "mesa.h"

/* pthread_setspecific plante sur la console : une petite table par fil. Les destructeurs ne sont pas appelés. */
#define NCLE 64
static __thread void *cles[NCLE];
static int ncles;
int mesa_cle_creer(pthread_key_t *k, void (*fin)(void *)) { int n = __sync_fetch_and_add(&ncles, 1); if(n >= NCLE) return 35; *k = n; return 0; }
int mesa_cle_oter(pthread_key_t k) { return 0; }
void *mesa_cle_lire(pthread_key_t k) { return (unsigned)k < NCLE ? cles[k] : NULL; }
int mesa_cle_ecrire(pthread_key_t k, const void *v) { if((unsigned)k >= NCLE) return 22; cles[k] = (void *)v; return 0; }

static volatile int lit;
static EGLDisplay ecran; static EGLSurface surface; static EGLContext contexte;
/* Capture : lue par le fil qui dessine, juste avant de montrer l'image. En BGRA comme la nôtre. */
static uint32_t *volatile demande; static int larg, haut_;
static uint32_t *copier(int *w, int *h) {
    static pthread_mutex_t un = PTHREAD_MUTEX_INITIALIZER;
    uint32_t *c; int i;
    if(!surface || (c = malloc((size_t)larg * haut_ * 4)) == NULL) return NULL;
    pthread_mutex_lock(&un);
    demande = c;
    for(i = 0; i < 4000 && demande != NULL; i++) usleep(500);
    if(demande != NULL && __sync_bool_compare_and_swap(&demande, c, NULL)) { free(c); c = NULL; }
    else for(i = 0; i < 4000 && lit; i++) usleep(500);
    pthread_mutex_unlock(&un);
    *w = larg; *h = haut_;
    return c;
}
static void lireImage(void) {
    static void (*geti)(int, int *), (*fb)(int, int), (*bb)(int, int), (*lire)(int, int, int, int, int, int, void *);
    uint32_t *c = demande, t; int f, b, x, y;
    if(c == NULL) return;
    lit = 1;
    if(!__sync_bool_compare_and_swap(&demande, c, NULL)) { lit = 0; return; }
    if(!geti) { fb = mesaFonction("glBindFramebuffer"); bb = mesaFonction("glBindBuffer"); lire = mesaFonction("glReadPixels"); geti = mesaFonction("glGetIntegerv"); }
    geti(0x8CAA, &f); geti(0x88ED, &b); fb(0x8CA8, 0); bb(0x88EB, 0);
    lire(0, 0, larg, haut_, 0x80E1, 0x8367, c);
    fb(0x8CA8, f); bb(0x88EB, b);
    for(y = 0; y < haut_ / 2; y++) for(x = 0; x < larg; x++) { t = c[y * larg + x]; c[y * larg + x] = c[(haut_ - 1 - y) * larg + x]; c[(haut_ - 1 - y) * larg + x] = t; }
    lit = 0;
}
/* Tant que le jeu ne dessine pas, l'écran garde la dernière image du launcher au lieu d'être noir. */
static void montrerFige(void) {
    void (*gen)(int, unsigned *) = mesaFonction("glGenTextures"), (*lier)(int, unsigned) = mesaFonction("glBindTexture"), (*oter)(int, const unsigned *) = mesaFonction("glDeleteTextures");
    void (*image)(int, int, int, int, int, int, int, int, const void *) = mesaFonction("glTexImage2D"), (*param)(int, int, int) = mesaFonction("glTexParameteri");
    void (*genf)(int, unsigned *) = mesaFonction("glGenFramebuffers"), (*lierf)(int, unsigned) = mesaFonction("glBindFramebuffer"), (*oterf)(int, const unsigned *) = mesaFonction("glDeleteFramebuffers");
    void (*attacher)(int, int, int, unsigned, int) = mesaFonction("glFramebufferTexture2D"), (*copie)(int, int, int, int, int, int, int, int, unsigned, int) = mesaFonction("glBlitFramebuffer");
    unsigned t = 0, f = 0;
    if(gfxFige == NULL || !gen || !image || !genf || !copie) return;
    gen(1, &t); lier(0xDE1, t); param(0xDE1, 0x2801, 0x2600); param(0xDE1, 0x2800, 0x2600);
    image(0xDE1, 0, 0x8058, 1280, 720, 0, 0x80E1, 0x8367, gfxFige);
    genf(1, &f); lierf(0x8CA8, f); attacher(0x8CA8, 0x8CE0, 0xDE1, t, 0);
    copie(0, 0, 1280, 720, 0, haut_, larg, 0, 0x4000, 0x2601);
    lierf(0x8CA8, 0); oterf(1, &f); lier(0xDE1, 0); oter(1, &t);
    eglSwapBuffers(ecran, surface);
    free(gfxFige); gfxFige = NULL;
}
#define ECHEC(q) do { printf("mesa: %s refuse, 0x%x\n", q, (unsigned)eglGetError()); return -1; } while(0)
int sceKernelAvailableDirectMemorySize(off_t de, off_t a, size_t align, off_t *ou, size_t *taille); size_t sceKernelGetDirectMemorySize(void);
int mesa_tas_a_venir = -1;                  /* Mo que le tas de Java n'a pas encore pris */
int mesaOuvrir(int w, int h, int trois) {
    static const EGLint conf[] = { EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_NONE };
    static const EGLint c3[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 2, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE }, c2[] = { EGL_NONE };
    char t[32]; EGLint a = 0, b = 0, n = 0; EGLConfig cf;
    snprintf(t, sizeof(t), "%dx%d", w, h); setenv("ORBIS_EGL_MODE", t, 1);
    if(getenv("ORBIS_ARENA_MIB") == NULL) {       /* 1 Go, et ce que la console a de reste : un gros modpack remplit 1 Go avec ses seules images */
        off_t o = 0; size_t l = 0; int mo = 1024, reste;
        if(sceKernelAvailableDirectMemorySize(0, sceKernelGetDirectMemorySize(), 0x200000, &o, &l) == 0 && mesa_tas_a_venir >= 0) {
            reste = (int)(l >> 20) - mesa_tas_a_venir - 500;       /* 500 Mo pour ce que Java et les mods prennent hors du tas */
            mo = reste < 1024 ? 1024 : reste > 1792 ? 1792 : reste & ~63;
        }
        printf("mesa: %d Mo pour les images (%d Mo libres, le tas de Java peut encore en prendre %d)\n", mo, (int)(l >> 20), mesa_tas_a_venir);
        snprintf(t, sizeof(t), "%d", mo); setenv("ORBIS_ARENA_MIB", t, 1);
    }
    setenv("MESA_LOG", "file", 1); setenv("MESA_LOG_FILE", "/data/mcps4/mesa.txt", 1);
    larg = w; haut_ = h;
    gfxCeder(copier);
    printf("mesa: demarrage\n");
    if((ecran = eglGetDisplay(EGL_DEFAULT_DISPLAY)) == EGL_NO_DISPLAY || !eglInitialize(ecran, &a, &b)) ECHEC("eglInitialize");
    printf("mesa: EGL %d.%d, %s\n", a, b, eglQueryString(ecran, EGL_VENDOR));
    if(!eglBindAPI(EGL_OPENGL_API) || !eglChooseConfig(ecran, conf, &cf, 1, &n) || n < 1) ECHEC("eglChooseConfig");
    if((contexte = eglCreateContext(ecran, cf, EGL_NO_CONTEXT, trois ? c3 : c2)) == EGL_NO_CONTEXT) ECHEC("eglCreateContext");
    if((surface = eglCreateWindowSurface(ecran, cf, (EGLNativeWindowType)1, NULL)) == EGL_NO_SURFACE) ECHEC("eglCreateWindowSurface");
    if(!eglMakeCurrent(ecran, surface, surface, contexte)) ECHEC("eglMakeCurrent");
    { const char *(*s)(int) = (const char *(*)(int))eglGetProcAddress("glGetString"); if(s) printf("mesa: %s, OpenGL %s\n", s(0x1F01), s(0x1F02)); }
    montrerFige();
    eglMakeCurrent(ecran, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);      /* libre : glfwMakeContextCurrent choisit le fil (Ixeris dessine depuis un autre) */
    return 0;
}
int mesaAttacher(int oui) {
    eglBindAPI(EGL_OPENGL_API);                 /* propre à chaque fil */
    if(oui ? eglMakeCurrent(ecran, surface, surface, contexte) : eglMakeCurrent(ecran, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT)) return 0;
    printf("mesa: changement de fil refuse, 0x%x\n", (unsigned)eglGetError());
    return -1;
}
void *mesaFonction(const char *nom) { return (void *)eglGetProcAddress(nom); }

/* pointeur : petits rectangles effacés, seul dessin possible sans toucher aux shaders du jeu */
void mesaMontrer(int px, int py, int voir, int haut) {
    static void (*geti)(int, int *), (*getf)(int, float *), (*getb)(int, unsigned char *), (*cl)(int), (*sc)(int, int, int, int), (*cc)(float, float, float, float), (*en)(int), (*di)(int), (*fb)(int, int), (*cm)(unsigned char, unsigned char, unsigned char, unsigned char);
    if(voir) {
        int s[4], f, m = 0, i, t; float c[4]; unsigned char k[4], e;
        if(!geti) { geti = mesaFonction("glGetIntegerv"); getf = mesaFonction("glGetFloatv"); getb = mesaFonction("glGetBooleanv"); cl = mesaFonction("glClear"); sc = mesaFonction("glScissor"); cc = mesaFonction("glClearColor");
            en = mesaFonction("glEnable"); di = mesaFonction("glDisable"); fb = mesaFonction("glBindFramebuffer"); cm = mesaFonction("glColorMask"); }
        geti(0x0C10, s); geti(0x8CA6, &f); getf(0x0C22, c); getb(0x0C23, k); getb(0x0C11, &e);
        fb(0x8CA9, 0); en(0x0C11); cm(1, 1, 1, 1);
        for(t = 0; t < 2; t++) { cc(t, t, t, 1); for(i = t; i < 17 - t; i++) { m = (i < 12 ? i * 12 / 17 : (16 - i) * 2) + 1 - t; if(m > 0) { sc(px + t, haut - py - i - 1, m, 1); cl(0x4000); } } }
        fb(0x8CA9, f); sc(s[0], s[1], s[2], s[3]); cc(c[0], c[1], c[2], c[3]); cm(k[0], k[1], k[2], k[3]); if(!e) di(0x0C11);
    }
    lireImage();
    rangementImage();
    eglSwapBuffers(ecran, surface);
    gfxEnd();           /* compte et mesure les images */
}
