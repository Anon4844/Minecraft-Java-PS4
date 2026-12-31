/* Fonctions C fabriquées à la demande qui rappellent du Java (dyncall chez LWJGL), et recherche des fonctions par nom.
 * Les entrées existent d'avance : aucun code écrit pendant l'exécution. */
#include "../linux/linux.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "common_tools.h"
#include "lwjgl3.h"
#include "duo.h"
#include "../mesa/mesa.h"
#include "dyncall_callback.h"

#define NB 1024
#define PAS 16
struct DCArgs { int64_t entier[6]; double reel[8]; int64_t *pile; int i, f; };
static struct { DCCallbackHandler *appel; void *objet; } rappel[NB];
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;

/* Mémoire propre à chaque fil pour common_tools.c (sa seule clé) : sur console, pthread_setspecific plante
 * dans nos fils. Même solution que pour HotSpot (systeme.c). */
static __thread void *donnees_fil __attribute__((tls_model("local-exec")));
int l3_cle_creer(pthread_key_t *k, void (*fin)(void *)) { *k = 1; return 0; }
int l3_cle_oter(pthread_key_t k) { return 0; }
void *l3_cle_lire(pthread_key_t k) { return donnees_fil; }
int l3_cle_ecrire(pthread_key_t k, const void *v) { donnees_fil = (void *)v; return 0; }

/* Entrée n : empile n, puis suite commune qui range les arguments (x86-64 System V). */
__asm__(
    ".text\n.p2align 4\n.globl l3_entrees\nl3_entrees:\n"
    ".set l3_n, 0\n.rept 1024\n.p2align 4\n.byte 0x68\n.long l3_n\njmp l3_commun\n.set l3_n, l3_n + 1\n.endr\n"
    ".p2align 4\nl3_commun:\n"
    "subq $144, %rsp\n"
    "movq %rdi, 0(%rsp)\nmovq %rsi, 8(%rsp)\nmovq %rdx, 16(%rsp)\nmovq %rcx, 24(%rsp)\nmovq %r8, 32(%rsp)\nmovq %r9, 40(%rsp)\n"
    "movsd %xmm0, 48(%rsp)\nmovsd %xmm1, 56(%rsp)\nmovsd %xmm2, 64(%rsp)\nmovsd %xmm3, 72(%rsp)\n"
    "movsd %xmm4, 80(%rsp)\nmovsd %xmm5, 88(%rsp)\nmovsd %xmm6, 96(%rsp)\nmovsd %xmm7, 104(%rsp)\n"
    "leaq 160(%rsp), %rax\nmovq %rax, 112(%rsp)\nmovq $0, 120(%rsp)\n"
    "movq 144(%rsp), %rdi\nmovq %rsp, %rsi\ncall l3_rappeler\n"
    "movq %rax, %xmm0\naddq $152, %rsp\nret\n");
extern char l3_entrees[] __attribute__((visibility("hidden")));

__attribute__((visibility("hidden"), used)) int64_t l3_rappeler(int64_t n, DCArgs *a) {
    union { DCValue v; int64_t brut; } r;
    r.brut = 0;
    if(rappel[n].appel) rappel[n].appel((DCCallback *)(l3_entrees + n * PAS), a, &r.v, rappel[n].objet);
    return r.brut;
}
static int numero(DCCallback *c) { intptr_t d = (char *)c - l3_entrees; return d >= 0 && d < NB * PAS ? (int)(d / PAS) : -1; }
DCCallback *dcbNewCallback(const char *signature, DCCallbackHandler *f, void *objet) {
    int i;
    pthread_mutex_lock(&verrou);
    for(i = 0; i < NB && rappel[i].appel; i++) ;
    if(i < NB) { rappel[i].appel = f; rappel[i].objet = objet; }
    pthread_mutex_unlock(&verrou);
    if(i == NB) { printf("lwjgl3: plus de place pour un rappel\n"); return NULL; }
    return (DCCallback *)(l3_entrees + i * PAS);
}
void dcbInitCallback(DCCallback *c, const char *signature, DCCallbackHandler *f, void *objet) { int n = numero(c); if(n >= 0) { rappel[n].appel = f; rappel[n].objet = objet; } }
void dcbFreeCallback(DCCallback *c) { int n = numero(c); if(n >= 0) { rappel[n].appel = NULL; rappel[n].objet = NULL; } }
void *dcbGetUserData(DCCallback *c) { int n = numero(c); return n >= 0 ? rappel[n].objet : NULL; }

static int64_t entier(DCArgs *a) { return a->i < 6 ? a->entier[a->i++] : *a->pile++; }
DCbool dcbArgBool(DCArgs *a) { return (int)entier(a) != 0; }
DCchar dcbArgChar(DCArgs *a) { return (DCchar)entier(a); }
DCshort dcbArgShort(DCArgs *a) { return (DCshort)entier(a); }
DCint dcbArgInt(DCArgs *a) { return (DCint)entier(a); }
DClong dcbArgLong(DCArgs *a) { return (DClong)entier(a); }
DClonglong dcbArgLongLong(DCArgs *a) { return entier(a); }
DCuchar dcbArgUChar(DCArgs *a) { return (DCuchar)entier(a); }
DCushort dcbArgUShort(DCArgs *a) { return (DCushort)entier(a); }
DCuint dcbArgUInt(DCArgs *a) { return (DCuint)entier(a); }
DCulong dcbArgULong(DCArgs *a) { return (DCulong)entier(a); }
DCulonglong dcbArgULongLong(DCArgs *a) { return (DCulonglong)entier(a); }
DCpointer dcbArgPointer(DCArgs *a) { return (DCpointer)entier(a); }
DCdouble dcbArgDouble(DCArgs *a) { double d; if(a->f < 8) return a->reel[a->f++]; memcpy(&d, a->pile++, 8); return d; }
DCfloat dcbArgFloat(DCArgs *a) { float f; if(a->f < 8) memcpy(&f, &a->reel[a->f++], 4); else memcpy(&f, a->pile++, 4); return f; }

/* ---- « bibliothèques » : une seule table pour toutes ---- */
#define DL(type, nom) JNIEXPORT type JNICALL Java_org_lwjgl_system_linux_DynamicLinkLoader_##nom
DL(jlong, ndlopen)(JNIEnv *e, jclass c, jlong nom, jint mode) {
    const char *s = (const char *)(intptr_t)nom;
    if(s == NULL || strstr(s, "GL") || strstr(s, "glfw") || strstr(s, "openal")) return 1;
    return (jlong)(intptr_t)soOuvrir(s);        /* celle d'un mod, ou le système (libc.so.6) */
}
DL(jlong, ndlerror)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)(soErreur()[0] ? soErreur() : "bibliotheque absente sur PS4"); }
DL(jint, ndlclose)(JNIEnv *e, jclass c, jlong h) { return 0; }
static int comparer(const void *a, const void *b) { return strcmp((const char *)a, ((const L3Nom *)b)->nom); }
void *l3Fonction(const char *nom) {
#ifdef PS4_MESA      /* tout OpenGL vient de Mesa */
    if(nom[0] == 'g' && nom[1] == 'l' && nom[2] >= 'A' && nom[2] <= 'Z') return rangementFonction(nom);
#endif
    const L3Nom *t = bsearch(nom, l3_table, l3_table_n, sizeof(*t), comparer);
    return t ? t->f : NULL;
}
DL(jlong, ndlsym)(JNIEnv *e, jclass c, jlong h, jlong nom) { { const char *n = (const char *)(intptr_t)nom; return (jlong)(intptr_t)(soEst((void *)(intptr_t)h) ? soSymbole((So *)(intptr_t)h, n) : l3Fonction(n)); } }
jint JNI_OnLoad_impl_lwjgl3(JavaVM *vm, void *r);
JNIEXPORT jint JNICALL JNI_OnLoad_lwjgl(JavaVM *vm, void *r) { duoPret(); JNI_OnLoad_impl_lwjgl3(vm, r); return 0x00010008; }
JNIEXPORT jint JNICALL JNI_OnLoad_lwjgl_opengl(JavaVM *vm, void *r) { return 0x00010008; }
JNIEXPORT jint JNICALL JNI_OnLoad_lwjgl_stb(JavaVM *vm, void *r) { return 0x00010008; }
/* Seul reste de dynload : LWJGL demande le chemin de la bibliothèque ouverte, pour son journal. */
JNIEXPORT jint JNICALL Java_org_lwjgl_system_dyncall_DynLoad_ndlGetLibraryPath(JNIEnv *e, jclass c, jlong lib, jlong sortie, jint max) {
    return snprintf((char *)(intptr_t)sortie, max, "PS4") + 1;
}
/* tinyfd : les boîtes de message du système, que la console n'a pas. Le texte va au journal. Une boîte à un seul bouton répond OK ;
 * devant un choix, la réponse est toujours « annuler » : pour memorysettings (Prominence II), « OK » veut dire quitter le jeu. */
JNIEXPORT jint JNICALL JNI_OnLoad_lwjgl_tinyfd(JavaVM *vm, void *r) { return 0x00010008; }
#define TF(type, nom) JNIEXPORT type JNICALL Java_org_lwjgl_util_tinyfd_TinyFileDialogs_##nom
static int tf_nombres[4]; static char tf_nom[] = "ps4", tf_vide[] = "";
static const char *tf(jlong t) { return t ? (const char *)(intptr_t)t : ""; }
TF(jint, ntinyfd_1messageBox)(JNIEnv *e, jclass c, jlong titre, jlong texte, jlong genre, jlong icone, jint defaut) {
    printf("message du jeu : %.200s : %.900s\n", tf(titre), tf(texte)); fflush(stdout);
    return strcmp(tf(genre), "ok") == 0;
}
TF(jint, ntinyfd_1notifyPopup)(JNIEnv *e, jclass c, jlong titre, jlong texte, jlong icone) { printf("message du jeu : %.200s : %.900s\n", tf(titre), tf(texte)); return 1; }
TF(void, tinyfd_1beep)(JNIEnv *e, jclass c) { }
TF(jlong, ntinyfd_1inputBox)(JNIEnv *e, jclass c, jlong a, jlong b, jlong d) { return 0; }
TF(jlong, ntinyfd_1saveFileDialog)(JNIEnv *e, jclass c, jlong a, jlong b, jint n, jlong d, jlong f) { return 0; }
TF(jlong, ntinyfd_1openFileDialog)(JNIEnv *e, jclass c, jlong a, jlong b, jint n, jlong d, jlong f, jint m) { return 0; }
TF(jlong, ntinyfd_1selectFolderDialog)(JNIEnv *e, jclass c, jlong a, jlong b) { return 0; }
TF(jlong, ntinyfd_1colorChooser)(JNIEnv *e, jclass c, jlong a, jlong b, jlong d, jlong f) { return 0; }
TF(jlong, ntinyfd_1getGlobalChar)(JNIEnv *e, jclass c, jlong nom) { return (jlong)(intptr_t)tf_nom; }
TF(jint, ntinyfd_1getGlobalInt)(JNIEnv *e, jclass c, jlong nom) { return 0; }
TF(jint, ntinyfd_1setGlobalInt)(JNIEnv *e, jclass c, jlong nom, jint v) { return 0; }
/* LWJGL 3.2 */
TF(jlong, ntinyfd_1version)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)tf_nom; }
TF(jlong, ntinyfd_1needs)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)tf_vide; }
TF(jlong, ntinyfd_1response)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)tf_vide; }
TF(jlong, ntinyfd_1verbose)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)&tf_nombres[0]; }
TF(jlong, ntinyfd_1silent)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)&tf_nombres[1]; }
TF(jlong, ntinyfd_1forceConsole)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)&tf_nombres[2]; }
TF(jlong, ntinyfd_1winUtf8)(JNIEnv *e, jclass c) { return (jlong)(intptr_t)&tf_nombres[3]; }
