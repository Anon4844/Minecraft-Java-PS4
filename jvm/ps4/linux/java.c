/* Les bibliothèques Linux de Java (polices, dessin, agents) chargées à côté du moteur : elles demandent quelques fonctions à libjava et libjvm,
 * qui sont dans notre programme. */
#include <string.h>
#include "linux.h"
#define T(x) { #x, (void *)x }
#define D(x) extern char x[] __attribute__((weak))
__attribute__((weak)) int JDK_Canonicalize(const char *a, char *b, int n) { (void)a; (void)b; (void)n; return -1; }        /* absente de Java 8 */
D(JNU_CallMethodByName); D(JNU_CallStaticMethodByName); D(JNU_GetEnv); D(JNU_NewStringPlatform); D(JNU_ThrowArrayIndexOutOfBoundsException);
D(JNU_ThrowInternalError); D(JNU_ThrowNullPointerException); D(JNU_ThrowOutOfMemoryError);
__attribute__((weak)) unsigned char JVM_PrintWarningAtDynamicAgentLoad(void) { return 0; }        /* seulement depuis Java 21, qui a la sienne */
D(JNU_ThrowByName); D(JNU_ThrowIOException); D(JNU_GetStringPlatformChars); D(JNU_ReleaseStringPlatformChars); D(JNU_ThrowIllegalArgumentException);
static unsigned char lie(void) { return 0; }        /* aux yeux de ces bibliothèques, Java est en morceaux : elles cherchent leurs voisines */
static const struct { const char *nom; void *f; } liste[] = {
    T(JDK_Canonicalize), T(JNU_CallMethodByName), T(JNU_CallStaticMethodByName), T(JNU_GetEnv), T(JNU_NewStringPlatform), T(JNU_ThrowArrayIndexOutOfBoundsException),
    T(JNU_ThrowInternalError), T(JNU_ThrowNullPointerException), T(JNU_ThrowOutOfMemoryError), { "JVM_IsStaticallyLinked", (void *)lie }, T(JVM_PrintWarningAtDynamicAgentLoad),
    T(JNU_ThrowByName), T(JNU_ThrowIOException), T(JNU_GetStringPlatformChars), T(JNU_ReleaseStringPlatformChars), T(JNU_ThrowIllegalArgumentException) };
int linuxDessin;        /* -Dps4.awt=1 : le vrai dessin de Java à la place de nos bouchons (Modern UI) */
void *linuxJava(const char *nom) {
    unsigned i;
    if(nom[0] != 'J') return NULL;
    for(i = 0; i < sizeof(liste) / sizeof(*liste); i++) if(strcmp(liste[i].nom, nom) == 0) return liste[i].f;
    return NULL;
}
