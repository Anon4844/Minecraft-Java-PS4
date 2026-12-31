/* Sortie audio de la PS4, et les fonctions natives de LWJGL (org.lwjgl.openal). */
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "jni.h"
#include "son.h"

int sceKernelGetModuleList(int *list, size_t max, size_t *count);
int sceKernelDlsym(int module, const char *name, void **addr);
int sceKernelLoadStartModule(const char *path, size_t n, const void *args, unsigned flags, void *opt, int *res);
const char *sceKernelGetFsSandboxRandomWord(void);
/* chargeur.c : les fonctions liées au programme installé ; vide dans une mise à jour, car le PKG peut ne pas les connaître. */
extern void *const son_lien[3];

uint64_t sceKernelGetProcessTime(void);
static int (*aInit)(void), (*aOpen)(int, int, int, unsigned, unsigned, unsigned), (*aOut)(int, const void *);
static int port = -1;

static void *trouver(const char *nom, int k) {
    int mods[128];
    size_t n = 0, i;
    void *p = k < 3 ? son_lien[k] : NULL;
    if(p != NULL) return p;
    if(sceKernelGetModuleList(mods, 128, &n) != 0) n = 0;
    for(i = 0; i < n; i++) if(sceKernelDlsym(mods[i], nom, &p) == 0 && p != NULL) return p;
    return NULL;
}
static void *sortie(void *a) {
    static int16_t b[2][SON_BLOC * 2] __attribute__((aligned(64)));
    int i, k = 0, dit = 0, rc, trous = 0;
    uint64_t avant = 0, t;
    /* avant tous les fils du jeu : sous une forte charge, le son attendait son tour et se hachait */
    int (*prio)(void *, int) = trouver("scePthreadSetprio", 3);
    rc = prio ? prio((void *)pthread_self(), 300) : -1;
    printf("son: priorite 0x%x\n", rc); fflush(stdout);
    for(;; k ^= 1) {
        sonMelanger(b[k], SON_BLOC);
        if(!dit) for(i = 0; i < SON_BLOC * 2; i++) if(b[k][i] > 200 || b[k][i] < -200) { dit = 1; printf("son: premier son audible\n"); fflush(stdout); break; }
        /* deux blocs d'avance font 21 ms : au-delà, la sortie a manqué de son */
        t = sceKernelGetProcessTime(); if(avant && t - avant > 21000 && ++trous <= 40) { printf("son: trou %d, %d ms\n", trous, (int)((t - avant) / 1000)); fflush(stdout); } avant = t;
        if((rc = aOut(port, b[k])) < 0) { printf("son: sortie perdue 0x%x\n", rc); fflush(stdout); return NULL; }     /* attend la fin du bloc précédent */
    }
}
int sonOuvrir(void) {
    static pthread_mutex_t v = PTHREAD_MUTEX_INITIALIZER;
    pthread_t f;
    char chemin[128];
    int rc = 0;
    pthread_mutex_lock(&v);
    if(port < 0) {
        if(trouver("sceAudioOutOpen", 1) == NULL) {
            snprintf(chemin, sizeof(chemin), "/%s/common/lib/libSceAudioOut.sprx", sceKernelGetFsSandboxRandomWord());
            rc = sceKernelLoadStartModule(chemin, 0, NULL, 0, NULL, NULL);
            printf("son: module charge 0x%x\n", rc);
        }
        aInit = trouver("sceAudioOutInit", 0); aOpen = trouver("sceAudioOutOpen", 1); aOut = trouver("sceAudioOutOutput", 2);
        if(aInit == NULL || aOpen == NULL || aOut == NULL) rc = -1;
        else {
            aInit();                                                    /* erreur si déjà fait : sans suite */
            port = rc = aOpen(0xFF, 0, 0, SON_BLOC, SON_HZ, 1);         /* sortie principale, stéréo 16 bits */
            if(port >= 0 && (rc = pthread_create(&f, NULL, sortie, NULL)) == 0) pthread_detach(f);
        }
        printf("son: ouverture 0x%x\n", port >= 0 ? port : rc); fflush(stdout);
    }
    pthread_mutex_unlock(&v);
    return port >= 0 ? 0 : -1;
}

#define AL(t, n) JNIEXPORT t JNICALL Java_org_lwjgl_openal_AL10_n##n
#define ALC(t, n) JNIEXPORT t JNICALL Java_org_lwjgl_openal_ALC10_n##n
#define E JNIEnv *e, jclass c
#define P(t, x) ((t *)(intptr_t)(x))

JNIEXPORT void JNICALL Java_org_lwjgl_openal_AL_nCreate(E, jstring path) {
    jclass x;
    if(sonOuvrir() != 0 && (x = (*e)->FindClass(e, "org/lwjgl/LWJGLException")) != NULL) (*e)->ThrowNew(e, x, "sortie audio refusee");
}
JNIEXPORT void JNICALL Java_org_lwjgl_openal_AL_nCreateDefault(E) { Java_org_lwjgl_openal_AL_nCreate(e, c, NULL); }
JNIEXPORT void JNICALL Java_org_lwjgl_openal_AL_nDestroy(E) { sonTaire(); }
JNIEXPORT void JNICALL Java_org_lwjgl_openal_AL_resetNativeStubs(E, jclass k) {}
JNIEXPORT void JNICALL Java_org_lwjgl_openal_AL10_initNativeStubs(E) {}
JNIEXPORT void JNICALL Java_org_lwjgl_openal_ALC10_initNativeStubs(E) {}
/* un appareil, un contexte ; version 1.0 : LWJGL ne demande alors ni AL11 ni les effets */
ALC(jlong, alcOpenDevice)(E, jlong nom) { return 1; }
ALC(jboolean, alcCloseDevice)(E, jlong d) { return 1; }
ALC(jlong, alcCreateContext)(E, jlong d, jlong a) { return 1; }
ALC(jint, alcMakeContextCurrent)(E, jlong x) { return 1; }
ALC(void, alcProcessContext)(E, jlong x) {}
ALC(void, alcSuspendContext)(E, jlong x) {}
ALC(jlong, alcGetCurrentContext)(E) { return 1; }
ALC(jlong, alcGetContextsDevice)(E, jlong x) { return 1; }
ALC(void, alcDestroyContext)(E, jlong x) { sonTaire(); }
ALC(jint, alcGetError)(E, jlong d) { return 0; }
ALC(jboolean, alcIsExtensionPresent)(E, jlong d, jlong n) { return 0; }
ALC(jint, alcGetEnumValue)(E, jlong d, jlong n) { return 0; }
ALC(jobject, alcGetString)(E, jlong d, jint q) { static char t[] = "PS4\0"; return (*e)->NewDirectByteBuffer(e, t, sizeof(t)); }
ALC(void, alcGetIntegerv)(E, jlong d, jint q, jint n, jlong v) { if(n > 0) P(int, v)[0] = q == 0x1000 ? 1 : q == 0x1007 ? SON_HZ : 0; }

AL(void, alEnable)(E, jint q) {}
AL(void, alDisable)(E, jint q) {}
AL(jboolean, alIsEnabled)(E, jint q) { return 0; }
AL(jint, alGetError)(E) { return sonErreur(); }
AL(jstring, alGetString)(E, jint q) { return (*e)->NewStringUTF(e, q == 0xB002 ? "1.0" : q == 0xB004 ? "" : "PS4"); }
AL(jboolean, alIsExtensionPresent)(E, jstring s) { return 0; }
AL(void, alDistanceModel)(E, jint m) { sonModele(m); }
AL(void, alDopplerFactor)(E, jfloat f) {}
AL(void, alDopplerVelocity)(E, jfloat f) {}
AL(void, alListenerf)(E, jint q, jfloat v) { sonListener(q, &v); }
AL(void, alListener3f)(E, jint q, jfloat x, jfloat y, jfloat z) { float v[3] = { x, y, z }; if(q != 0x100F) sonListener(q, v); }
AL(void, alListenerfv)(E, jint q, jlong v) { sonListener(q, P(float, v)); }
AL(void, alGenSources)(E, jint n, jlong v) { sonGenSources(n, P(int, v)); }
AL(jint, alGenSources2)(E, jint n) { int i = 0; sonGenSources(1, &i); return i; }
AL(void, alDeleteSources)(E, jint n, jlong v) { sonDeleteSources(n, P(int, v)); }
AL(void, alDeleteSources2)(E, jint n, jint i) { sonDeleteSources(1, &i); }
AL(jboolean, alIsSource)(E, jint i) { return sonIsSource(i); }
AL(void, alSourcei)(E, jint s, jint q, jint v) { sonSourcei(s, q, v); }
AL(void, alSourcef)(E, jint s, jint q, jfloat v) { sonSourcefv(s, q, &v, 1); }
AL(void, alSourcefv)(E, jint s, jint q, jlong v) { sonSourcefv(s, q, P(float, v), q >= 0x1004 && q <= 0x1006 ? 3 : 1); }
AL(void, alSource3f)(E, jint s, jint q, jfloat x, jfloat y, jfloat z) { float v[3] = { x, y, z }; sonSourcefv(s, q, v, 3); }
AL(jint, alGetSourcei)(E, jint s, jint q) { return (jint)sonGetSource(s, q); }
AL(jfloat, alGetSourcef)(E, jint s, jint q) { return sonGetSource(s, q); }
static void chacune(int n, const int *v, int etat) { while(n-- > 0) sonEtat(*v++, etat); }
AL(void, alSourcePlayv)(E, jint n, jlong v) { chacune(n, P(int, v), 0x1012); }
AL(void, alSourcePausev)(E, jint n, jlong v) { chacune(n, P(int, v), 0x1013); }
AL(void, alSourceStopv)(E, jint n, jlong v) { chacune(n, P(int, v), 0x1014); }
AL(void, alSourceRewindv)(E, jint n, jlong v) { chacune(n, P(int, v), 0x1011); }
AL(void, alSourcePlay)(E, jint s) { sonEtat(s, 0x1012); }
AL(void, alSourcePause)(E, jint s) { sonEtat(s, 0x1013); }
AL(void, alSourceStop)(E, jint s) { sonEtat(s, 0x1014); }
AL(void, alSourceRewind)(E, jint s) { sonEtat(s, 0x1011); }
AL(void, alGenBuffers)(E, jint n, jlong v) { sonGenBuffers(n, P(int, v)); }
AL(jint, alGenBuffers2)(E, jint n) { int i = 0; sonGenBuffers(1, &i); return i; }
AL(void, alDeleteBuffers)(E, jint n, jlong v) { sonDeleteBuffers(n, P(int, v)); }
AL(void, alDeleteBuffers2)(E, jint n, jint i) { sonDeleteBuffers(1, &i); }
AL(jboolean, alIsBuffer)(E, jint i) { return sonIsBuffer(i); }
AL(void, alBufferData)(E, jint b, jint f, jlong d, jint n, jint hz) { sonBufferData(b, f, P(void, d), n, hz); }
AL(jint, alGetBufferi)(E, jint b, jint q) { return sonGetBuffer(b, q); }
AL(jfloat, alGetBufferf)(E, jint b, jint q) { return sonGetBuffer(b, q); }
AL(void, alSourceQueueBuffers)(E, jint s, jint n, jlong v) { sonQueue(s, n, P(int, v)); }
AL(void, alSourceQueueBuffers2)(E, jint s, jint n, jint b) { sonQueue(s, 1, &b); }
AL(void, alSourceUnqueueBuffers)(E, jint s, jint n, jlong v) { sonUnqueue(s, n, P(int, v)); }
AL(jint, alSourceUnqueueBuffers2)(E, jint s, jint n) { int b = 0; sonUnqueue(s, 1, &b); return b; }
