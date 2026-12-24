/* Fonctions natives de LWJGL qui ne sont pas de l'OpenGL. */
#include <pthread.h>
#include "jni.h"
#include "gl.h"
#include "../gfx/gfx.h"

JNIEXPORT jint JNICALL JNI_OnLoad_lwjgl64(JavaVM *vm, void *reserved) { return 0x00010008; }
JNIEXPORT jint JNICALL Java_org_lwjgl_DefaultSysImplementation_getJNIVersion(JNIEnv *e, jobject o) { return 19; }
JNIEXPORT jint JNICALL Java_org_lwjgl_DefaultSysImplementation_getPointerSize(JNIEnv *e, jobject o) { return 8; }
JNIEXPORT void JNICALL Java_org_lwjgl_DefaultSysImplementation_setDebug(JNIEnv *e, jobject o, jboolean on) {}

/* Le nom n'est pas vérifié : une fonction absente le signale à l'appel. */
JNIEXPORT jlong JNICALL Java_org_lwjgl_opengl_GLContext_ngetFunctionAddress(JNIEnv *e, jclass c, jlong name) { return 1; }
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_GLContext_nLoadOpenGLLibrary(JNIEnv *e, jclass c) {}
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_GLContext_nUnloadOpenGLLibrary(JNIEnv *e, jclass c) {}
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_GLContext_resetNativeStubs(JNIEnv *e, jclass c, jclass k) {}
extern int gl_sans_shaders;
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_Shaders_nSansShaders(JNIEnv *e, jclass c) { gl_sans_shaders = 1; }
JNIEXPORT jstring JNICALL Java_org_lwjgl_opengl_GL11_nglGetString(JNIEnv *e, jclass c, jint name, jlong fp) {
    return (*e)->NewStringUTF(e, gl_GetString(name));
}
void padDrawPointer(int joueur, int x, int width, int height);
static int screen_w, screen_h;

/* Écran partagé, comme sur Bedrock : deux jeux dans la même machine Java, chacun sur son fil. Le premier a tout l'écran ; le
 * second se charge sans se montrer, puis dort. Sa manette le réveille : l'écran se partage. Un seul dessine à la fois et passe
 * la main à la fin de son image. */
static int duo, tour, prets, parti[2], dort, partage;
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t passe = PTHREAD_COND_INITIALIZER;
static void placer(void) {
    int w = partage ? screen_w / 2 : screen_w;
    glZone(partage && tour == 1 ? w : 0, 0, w, screen_h); glCacher(tour == 1 && !partage);
}
static void attendreTour(int j) { while(tour != j) pthread_cond_wait(&passe, &verrou); }
static void donner(int a) { glJoueur(tour, a); tour = a; placer(); pthread_cond_broadcast(&passe); }

JNIEXPORT void JNICALL Java_org_lwjgl_opengl_Partage_nDuo(JNIEnv *e, jclass c) { duo = 1; }
/* Le jeu du joueur 2 s'arrête : le premier garde l'écran. */
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_Partage_nParti(JNIEnv *e, jclass c, jint j) {
    pthread_mutex_lock(&verrou);
    parti[j & 1] = 1; if(j == 1) partage = 0;
    if(tour == j) donner(1 - j);
    pthread_mutex_unlock(&verrou);
}
/* Appelées par le joueur qui a la main, à la fin de son image. */
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_Partage_nDormir(JNIEnv *e, jclass c) {
    pthread_mutex_lock(&verrou); dort = 1; partage = 0; placer(); pthread_mutex_unlock(&verrou);
}
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_Partage_nReveiller(JNIEnv *e, jclass c) {
    pthread_mutex_lock(&verrou); if(!parti[1]) { dort = 0; partage = 1; placer(); } pthread_mutex_unlock(&verrou);
}
/* 0 : le second se charge ; 1 : il dort, prêt ; 2 : écran partagé ; 3 : il est parti. */
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_Partage_nEtat(JNIEnv *e, jclass c) { return parti[1] ? 3 : partage ? 2 : dort; }

JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_LinuxDisplay_nStart(JNIEnv *e, jclass c, jint j, jint w, jint h) {
    static int prete;       /* le plein écran recrée la fenêtre, mais l'état d'OpenGL doit survivre comme sur un PC */
    int rc = 0;
    if(!duo) {
        if(prete && w == screen_w && h == screen_h) return 0;
        screen_w = w; screen_h = h; prete = glStart(w, h) == 0;
        return prete ? 0 : -1;
    }
    pthread_mutex_lock(&verrou);
    attendreTour(j);
    if(!(prets & 1 << j)) {
        if(j == 0) { screen_w = w; screen_h = h; rc = glStart(w, h); } else glNeuf(w, h);
        if(rc == 0) { placer(); prets |= 1 << j; }
    }
    pthread_mutex_unlock(&verrou);
    return rc;
}
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_LinuxContextImplementation_nSwap(JNIEnv *e, jclass c, jint j) {
    int rc = 0;
    if(!duo) { padDrawPointer(j, 0, screen_w, screen_h); return gfxEnd(); }
    pthread_mutex_lock(&verrou);
    if(partage) padDrawPointer(j, j * screen_w / 2, screen_w / 2, screen_h); else if(j == 0) padDrawPointer(0, 0, screen_w, screen_h);
    if(partage ? j == 1 : j == 0) rc = gfxEnd();        /* montre l'image complète */
    if(!parti[1 - j] && !(j == 0 && dort)) { donner(1 - j); attendreTour(j); }
    pthread_mutex_unlock(&verrou);
    return rc;
}
