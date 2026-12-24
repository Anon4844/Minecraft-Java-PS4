/* Java 21 : fonctions natives du JDK sans équivalent sur PS4, en plus de celles de jdk_ps4.c. */
#include <pthread.h>
#include "jni.h"

/* ---- com.sun.management : -1 signifie « information indisponible » ---- */
#define OS(name) JNICALL Java_com_sun_management_internal_OperatingSystemImpl_##name
JNIEXPORT void OS(initialize0)(JNIEnv *env, jclass c) {}
JNIEXPORT jlong OS(getCommittedVirtualMemorySize0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getFreeMemorySize0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getTotalMemorySize0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getFreeSwapSpaceSize0)(JNIEnv *env, jobject o) { return 0; }
JNIEXPORT jlong OS(getTotalSwapSpaceSize0)(JNIEnv *env, jobject o) { return 0; }
JNIEXPORT jlong OS(getMaxFileDescriptorCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getOpenFileDescriptorCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getProcessCpuTime0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jdouble OS(getProcessCpuLoad0)(JNIEnv *env, jobject o) { return -1.0; }
JNIEXPORT jdouble OS(getCpuLoad0)(JNIEnv *env, jobject o) { return -1.0; }
JNIEXPORT jdouble OS(getSingleCpuLoad0)(JNIEnv *env, jobject o, jint n) { return -1.0; }
JNIEXPORT jint OS(getHostConfiguredCpuCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jint OS(getHostOnlineCpuCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getHostTotalCpuTicks0)(JNIEnv *env, jobject o) { return -1; }

/* ---- Processus : seulement le nôtre ---- */
int getpid(void);
#define PH(name) JNICALL Java_java_lang_ProcessHandleImpl_##name
JNIEXPORT void PH(initNative)(JNIEnv *env, jclass c) {}
JNIEXPORT void PH(00024Info_initIDs)(JNIEnv *env, jclass c) {}
JNIEXPORT void PH(00024Info_info0)(JNIEnv *env, jobject o, jlong pid) {}
JNIEXPORT jlong PH(getCurrentPid0)(JNIEnv *env, jclass c) { return getpid(); }
JNIEXPORT jlong PH(isAlive0)(JNIEnv *env, jobject o, jlong pid) { return pid == getpid() ? 0 : -1; }
JNIEXPORT jlong PH(parent0)(JNIEnv *env, jobject o, jlong pid, jlong debut) { return -1; }
JNIEXPORT jint PH(waitForProcessExit0)(JNIEnv *env, jclass c, jlong pid, jboolean rendre) { return -1; }
JNIEXPORT jboolean PH(destroy0)(JNIEnv *env, jclass c, jlong pid, jlong debut, jboolean force) { return JNI_FALSE; }
JNIEXPORT jint PH(getProcessPids0)(JNIEnv *env, jclass c, jlong pid, jlongArray p, jlongArray pp, jlongArray d) { return 0; }
JNIEXPORT void JNICALL Java_java_lang_ProcessImpl_init(JNIEnv *env, jclass c) {}
JNIEXPORT jint JNICALL Java_java_lang_ProcessImpl_forkAndExec(JNIEnv *env, jobject o, jint mode, jbyteArray helper,
        jbyteArray prog, jbyteArray args, jint argc, jbyteArray envp, jint envc, jbyteArray dir, jintArray fds, jboolean merge) {
    jclass x = (*env)->FindClass(env, "java/io/IOException");
    if(x != NULL) (*env)->ThrowNew(env, x, "aucun processus externe sur PS4");
    return -1;
}

/* ---- Limites de conteneur Linux et options de prise réseau : absentes ---- */
JNIEXPORT jlong JNICALL Java_jdk_internal_platform_CgroupMetrics_getTotalMemorySize0(JNIEnv *env, jclass c) { return -1; }
JNIEXPORT jlong JNICALL Java_jdk_internal_platform_CgroupMetrics_getTotalSwapSize0(JNIEnv *env, jclass c) { return -1; }
#define LSO(name) JNIEXPORT jboolean JNICALL Java_jdk_net_LinuxSocketOptions_##name(JNIEnv *env, jobject o) { return JNI_FALSE; }
LSO(quickAckSupported0)
LSO(keepAliveOptionsSupported0)
LSO(incomingNapiIdSupported0)
JNIEXPORT jobject JNICALL Java_sun_net_spi_DefaultProxySelector_getSystemProxies(JNIEnv *env, jclass c, jstring p, jstring h) { return NULL; }

/* ---- Bibliothèques chargées par leur nom et liées ici (voir jni_onload.c) ---- */
jint JNI_OnLoad_impl_management_ext(JavaVM *vm, void *reserved);
jint JNI_OnLoad_management_ext(JavaVM *vm, void *reserved) { return JNI_OnLoad_impl_management_ext(vm, reserved) < 0 ? -1 : JNI_VERSION_1_8; }
jint JNI_OnLoad_extnet(JavaVM *vm, void *reserved) { return JNI_VERSION_1_8; }
jint JNI_OnLoad_jimage(JavaVM *vm, void *reserved) { return JNI_VERSION_1_8; }

/* ---- Copies faites par le noyau de Linux : « non pris en charge » (-4), Java copie alors lui-même ---- */
JNIEXPORT void JNICALL Java_sun_nio_ch_FileDispatcherImpl_init0(JNIEnv *env, jclass c) {}
JNIEXPORT jlong JNICALL Java_sun_nio_ch_FileDispatcherImpl_transferTo0(JNIEnv *env, jclass c, jobject de, jlong pos, jlong n, jobject vers, jboolean ajout) { return -4; }
JNIEXPORT jlong JNICALL Java_sun_nio_ch_FileDispatcherImpl_transferFrom0(JNIEnv *env, jclass c, jobject de, jobject vers, jlong pos, jlong n, jboolean ajout) { return -4; }
JNIEXPORT jint JNICALL Java_sun_nio_fs_LinuxNativeDispatcher_directCopy0(JNIEnv *env, jclass c, jint vers, jint de, jlong annuler) { return -4; }

/* Rappels de code natif vers Java par java.lang.foreign (inemployés ici) : HotSpot voudrait détacher le thread à sa fin. */
int __cxa_thread_atexit_impl(void (*f)(void *), void *o, void *d) { return 0; }
JNIEXPORT jboolean JNICALL Java_jdk_internal_platform_CgroupMetrics_isContainerized0(JNIEnv *env, jclass c) { return JNI_FALSE; }
JNIEXPORT jint JNICALL Java_sun_nio_fs_LinuxNativeDispatcher_posix_1fadvise(JNIEnv *env, jclass c, jint fd, jlong pos, jlong n, jint conseil) { return 0; }
JNIEXPORT void JNICALL Java_jdk_net_LinuxSocketOptions_setIpDontFragment0(JNIEnv *env, jobject o, jint fd, jboolean oui, jboolean v6) {}
JNIEXPORT jboolean JNICALL Java_jdk_net_LinuxSocketOptions_getIpDontFragment0(JNIEnv *env, jobject o, jint fd, jboolean v6) { return JNI_FALSE; }
