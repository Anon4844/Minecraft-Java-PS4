/* Fonctions natives de la classe Java ps4.Gfx (jvm/ps4/java). */
#include "jni.h"
#include <string.h>
#include "gfx.h"
#ifndef JNI_VERSION_1_8
#define JNI_VERSION_1_8 0x00010008
#endif

JNIEXPORT jint JNICALL Java_ps4_Gfx_init(JNIEnv *env, jclass c, jint w, jint h) { return gfxInit(w, h); }
JNIEXPORT jint JNICALL Java_ps4_Gfx_end(JNIEnv *env, jclass c) { return gfxEnd(); }
JNIEXPORT void JNICALL Java_ps4_Gfx_begin(JNIEnv *env, jclass c, jint rgb) {
    float k[4] = { (rgb >> 16 & 255) / 255.f, (rgb >> 8 & 255) / 255.f, (rgb & 255) / 255.f, 1 };
    GfxState s;
    gfxDefaults(&s);
    gfxClear(&s, k, 1, 1, 1);
}

JNIEXPORT jint JNICALL Java_ps4_Gfx_draw(JNIEnv *env, jclass c, jint prim, jobject buf, jint count,
                                         jfloatArray mvp, jint tex, jint flags, jfloat alpha) {
    const char *v = (*env)->GetDirectBufferAddress(env, buf);
    float m[16];
    GfxVertex *o;
    GfxState s;
    int i;
    if(v == NULL || count <= 0 || (jlong)count * 24 > (*env)->GetDirectBufferCapacity(env, buf)) return -2;
    (*env)->GetFloatArrayRegion(env, mvp, 0, 16, m);
    if((*env)->ExceptionCheck(env)) return -2;
    if((o = gfxReserve(count)) == NULL) return -1;
    for(i = 0; i < count; i++) { memcpy(o + i, v + 24 * i, 24); o[i].u2 = o[i].v2 = 0; }
    gfxDefaults(&s);
    s.tex[0] = tex; s.alpha_ref = alpha; s.linear[0] = s.reduit[0] = (flags & 8) != 0;
    if((s.blend = flags & 1)) { s.src = s.srca = 4; s.dst = s.dsta = 5; }
    s.depth_test = (flags & 2) != 0; s.depth_write = (flags & 4) != 0; s.depth_func = 3;
    return gfxDraw(&s, prim, o, count, m);
}

JNIEXPORT jint JNICALL Java_ps4_Gfx_texture(JNIEnv *env, jclass c, jint w, jint h, jobject rgba) {
    const char *p = (*env)->GetDirectBufferAddress(env, rgba);
    int t, y, pitch;
    if(p == NULL || w <= 0 || h <= 0 || (jlong)w * h * 4 > (*env)->GetDirectBufferCapacity(env, rgba)) return -2;
    if((t = gfxTexCreate(w, h)) >= 0) {
        uint32_t *to = gfxTexPixels(t, &pitch);
        for(y = 0; y < h; y++) memcpy(to + y * pitch, p + y * w * 4, w * 4);
    }
    return t;
}

JNIEXPORT jint JNICALL Java_ps4_Gfx_images(JNIEnv *env, jclass c) { return gfxImages(); }

/* Bibliothèque liée statiquement : System.loadLibrary("gfx") */
JNIEXPORT jint JNICALL JNI_OnLoad_gfx(JavaVM *vm, void *reserved) { return JNI_VERSION_1_8; }
