/* Points d'entrée des bibliothèques Java liées statiquement. Leur présence dans
 * la table indique au JDK que la bibliothèque est intégrée ; la norme JNI exige
 * alors une version 1.8 au moins. */
#include "jni.h"

jint JNI_OnLoad_impl_net_util(JavaVM *vm, void *reserved);
jint JNI_OnLoad_impl_management(JavaVM *vm, void *reserved);

#define SIMPLE(lib) \
    jint JNI_OnLoad_##lib(JavaVM *vm, void *reserved) { return JNI_VERSION_1_8; }
SIMPLE(java)
SIMPLE(verify)
SIMPLE(zip)
SIMPLE(nio)
SIMPLE(sunec)

jint JNI_OnLoad_net(JavaVM *vm, void *reserved) {
    return JNI_OnLoad_impl_net_util(vm, reserved) < 0 ? -1 : JNI_VERSION_1_8;
}

jint JNI_OnLoad_management(JavaVM *vm, void *reserved) {
    return JNI_OnLoad_impl_management(vm, reserved) < 0 ? -1 : JNI_VERSION_1_8;
}

/* libawt sans écran : awt_LoadLibrary.c chercherait un .so. */
JavaVM *jvm;
jint JNI_OnLoad_awt(JavaVM *vm, void *reserved) { jvm = vm; return JNI_VERSION_1_8; }
