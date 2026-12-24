/* Fonctions natives que des sources du JDK 17 appellent avant de les définir : javah écrivait ces lignes (gen_headers17.sh
 * ne garde que les constantes). Inclus avant chaque source native du JDK. */
#ifndef PS4_PROTOS_H
#define PS4_PROTOS_H
#include "jni.h"
#ifdef __cplusplus
extern "C" {
#endif
JNIEXPORT jboolean JNICALL Java_java_net_Inet4AddressImpl_isReachable0(JNIEnv *, jobject, jbyteArray, jint, jbyteArray, jint);
JNIEXPORT jobject JNICALL Java_java_net_NetworkInterface_getByInetAddress0(JNIEnv *, jclass, jobject);
JNIEXPORT jobject JNICALL Java_java_net_NetworkInterface_getByIndex0(JNIEnv *, jclass, jint);
JNIEXPORT void JNICALL Java_java_net_PlainDatagramSocketImpl_setTimeToLive(JNIEnv *, jobject, jint);
JNIEXPORT jint JNICALL Java_java_net_PlainDatagramSocketImpl_getTimeToLive(JNIEnv *, jobject);
JNIEXPORT void JNICALL Java_sun_java2d_pipe_SpanClipRenderer_eraseTile(JNIEnv *, jobject, jobject, jbyteArray, jint, jint, jintArray);
JNIEXPORT jobject JNICALL Java_jdk_internal_jimage_NativeImageBuffer_getNativeMap(JNIEnv *, jclass, jstring);
#ifdef __cplusplus
}
#endif
/* constantes héritées de sun.nio.ch.FileDispatcher */
#define sun_nio_ch_UnixFileDispatcherImpl_NO_LOCK -1
#define sun_nio_ch_UnixFileDispatcherImpl_LOCKED 0
#define sun_nio_ch_UnixFileDispatcherImpl_RET_EX_LOCK 1
#define sun_nio_ch_UnixFileDispatcherImpl_INTERRUPTED 2
#endif
