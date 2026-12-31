/* Le strict nécessaire de JNA. Sans lui, la classe com.sun.jna.Native ne s'initialise pas, et tout ce qui la touche s'arrête sur une
 * NoClassDefFoundError (oshi, donc AsyncParticles, C2ME...). Avec lui, elle s'initialise, et un vrai appel natif lève l'UnsatisfiedLinkError
 * que ces mods savent rattraper. Chargé par System.loadLibrary("jnidispatch"), d'où jna.nosys=false dans le launcher. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "jni.h"

jint JNI_OnLoad_jnidispatch(JavaVM *vm, void *reserved) { (void)vm; (void)reserved; return JNI_VERSION_1_8; }

/* JNA compare ce numéro au sien : lui rendre celui du jar présent, quel qu'il soit. */
JNIEXPORT jstring JNICALL Java_com_sun_jna_Native_getNativeVersion(JNIEnv *env, jclass classe) {
    jclass v = (*env)->FindClass(env, "com/sun/jna/Version");
    jfieldID f = v ? (*env)->GetStaticFieldID(env, v, "VERSION_NATIVE", "Ljava/lang/String;") : NULL;
    jstring s = f ? (jstring)(*env)->GetStaticObjectField(env, v, f) : NULL;
    (void)classe;
    if((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    return s ? s : (*env)->NewStringUTF(env, "7.0.0");
}
JNIEXPORT jint JNICALL Java_com_sun_jna_Native_sizeof(JNIEnv *env, jclass classe, jint type) {
    (void)env; (void)classe;
    switch(type) {
        case 0: return sizeof(void *);
        case 1: return sizeof(long);
        case 2: return sizeof(wchar_t);
        case 3: return sizeof(size_t);
        case 4: return sizeof(_Bool);
        case 5: return sizeof(long double);
    }
    return -1;
}
JNIEXPORT void JNICALL Java_com_sun_jna_Native_initIDs(JNIEnv *env, jclass classe) { (void)env; (void)classe; }

/* oshi ouvre la libc en s'initialisant, sans rattraper l'échec : elle « s'ouvre », vide. Toute fonction cherchée dedans manque, ce qu'il rattrape. */
static void manque(JNIEnv *env, const char *quoi) {
    jclass e = (*env)->FindClass(env, "java/lang/UnsatisfiedLinkError");
    if(e) (*env)->ThrowNew(env, e, quoi);
}
JNIEXPORT jlong JNICALL Java_com_sun_jna_Native_open__Ljava_lang_String_2I(JNIEnv *env, jclass classe, jstring nom, jint options) {
    const char *n = nom ? (*env)->GetStringUTFChars(env, nom, NULL) : NULL; char m[200]; int libc = nom == NULL || (n != NULL && strstr(n, "libc.so") != NULL);
    (void)classe; (void)options;
    snprintf(m, sizeof(m), "%s: bibliotheque non liee dans l'executable", n ? n : "?");
    if(n) (*env)->ReleaseStringUTFChars(env, nom, n);
    if(libc) return 1;
    manque(env, m);
    return 0;
}
JNIEXPORT jlong JNICALL Java_com_sun_jna_Native_findSymbol(JNIEnv *env, jclass classe, jlong biblio, jstring nom) {
    const char *n = nom ? (*env)->GetStringUTFChars(env, nom, NULL) : NULL; char m[200];
    (void)classe; (void)biblio;
    snprintf(m, sizeof(m), "%s: fonction absente", n ? n : "?");
    if(n) (*env)->ReleaseStringUTFChars(env, nom, n);
    manque(env, m);
    return 0;
}
JNIEXPORT void JNICALL Java_com_sun_jna_Native_close(JNIEnv *env, jclass classe, jlong biblio) { (void)env; (void)classe; (void)biblio; }
