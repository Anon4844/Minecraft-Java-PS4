/* Fonctions attendues par les JDK 8 récents et absentes de JamVM 2.0.1. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "jam.h"
#include "jni.h"
#include "jni-internal.h"

/* Unsafe.copySwapMemory (java.nio.Bits) : copie `size` octets en inversant
 * l'ordre des octets de chaque élément. Un objet NULL signifie que l'offset est
 * une adresse. Les deux zones peuvent se recouvrir ; java.nio.Bits a déjà
 * validé les arguments. */
void JVM_CopySwapMemory(JNIEnv *env, jobject src_obj, jlong src_off,
                        jobject dst_obj, jlong dst_off, jlong size,
                        jlong elem_size)
{
    const uint8_t *src = (const uint8_t *)((uintptr_t)REF_TO_OBJ(src_obj)
                                           + (uintptr_t)src_off);
    uint8_t *dst = (uint8_t *)((uintptr_t)REF_TO_OBJ(dst_obj)
                               + (uintptr_t)dst_off);
    size_t n = (size_t)elem_size, count = (size_t)size / n, k, b;
    int backward = dst > src;

    (void)env;
    for (k = 0; k < count; k++) {
        size_t at = (backward ? count - 1 - k : k) * n;
        uint8_t tmp[8];

        memcpy(tmp, src + at, n);
        for (b = 0; b < n; b++)
            dst[at + b] = tmp[n - 1 - b];
    }
}
