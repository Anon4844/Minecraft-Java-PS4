/* Fonctions natives du JDK qui n'ont pas d'équivalent sur PS4, ou dont la
 * version Linux/BSD ne s'applique pas. */
#include "jni.h"

#include <stdio.h>
#include <string.h>

/* ---- java.net.NetworkInterface : la boucle locale, et la carte réseau quand la console a une adresse ---- */
int sceNetCtlInit(void);
int sceNetCtlGetInfo(int code, void *info);
static int carte(int i, unsigned char a[4]) {      /* i : 0 lo0, 1 eth0. 0 : absente */
    union { char ip[16]; char place[512]; } u;
    int v[4], k;
    if(i == 0) { a[0] = 127; a[1] = a[2] = 0; a[3] = 1; return 1; }
    memset(&u, 0, sizeof(u));
    if(i != 1 || sceNetCtlGetInfo(14, &u) != 0 || sscanf(u.ip, "%d.%d.%d.%d", v, v + 1, v + 2, v + 3) != 4) return 0;
    for(k = 0; k < 4; k++) a[k] = v[k];
    return a[0] != 0;
}
static jobject interfaceJava(JNIEnv *e, int i) {
    unsigned char a[4];
    jclass ni, ia, ib;
    jobject o = NULL, adr, lien;
    jbyteArray b;
    jobjectArray t;
    jstring nom;
    if(!carte(i, a) || (*e)->PushLocalFrame(e, 16) != 0) return NULL;
    ni = (*e)->FindClass(e, "java/net/NetworkInterface"); ia = (*e)->FindClass(e, "java/net/InetAddress"); ib = (*e)->FindClass(e, "java/net/InterfaceAddress");
    if(ni == NULL || ia == NULL || ib == NULL) return (*e)->PopLocalFrame(e, NULL);
    b = (*e)->NewByteArray(e, 4); (*e)->SetByteArrayRegion(e, b, 0, 4, (jbyte *)a);
    adr = (*e)->CallStaticObjectMethod(e, ia, (*e)->GetStaticMethodID(e, ia, "getByAddress", "([B)Ljava/net/InetAddress;"), b);
    if((*e)->ExceptionCheck(e)) return (*e)->PopLocalFrame(e, NULL);
    o = (*e)->NewObject(e, ni, (*e)->GetMethodID(e, ni, "<init>", "()V"));
    nom = (*e)->NewStringUTF(e, i == 0 ? "lo0" : "eth0");
    (*e)->SetObjectField(e, o, (*e)->GetFieldID(e, ni, "name", "Ljava/lang/String;"), nom);
    (*e)->SetObjectField(e, o, (*e)->GetFieldID(e, ni, "displayName", "Ljava/lang/String;"), nom);
    (*e)->SetIntField(e, o, (*e)->GetFieldID(e, ni, "index", "I"), i + 1);
    t = (*e)->NewObjectArray(e, 1, ia, adr);
    (*e)->SetObjectField(e, o, (*e)->GetFieldID(e, ni, "addrs", "[Ljava/net/InetAddress;"), t);
    lien = (*e)->NewObject(e, ib, (*e)->GetMethodID(e, ib, "<init>", "()V"));
    (*e)->SetObjectField(e, lien, (*e)->GetFieldID(e, ib, "address", "Ljava/net/InetAddress;"), adr);
    (*e)->SetShortField(e, lien, (*e)->GetFieldID(e, ib, "maskLength", "S"), i == 0 ? 8 : 24);
    (*e)->SetObjectField(e, o, (*e)->GetFieldID(e, ni, "bindings", "[Ljava/net/InterfaceAddress;"), (*e)->NewObjectArray(e, 1, ib, lien));
    (*e)->SetObjectField(e, o, (*e)->GetFieldID(e, ni, "childs", "[Ljava/net/NetworkInterface;"), (*e)->NewObjectArray(e, 0, ni, NULL));
    return (*e)->PopLocalFrame(e, o);
}
static int numero(JNIEnv *e, jobject adresse) {     /* interface qui porte cette adresse, ou -1 */
    jclass ia = (*e)->FindClass(e, "java/net/InetAddress");
    jbyteArray b = adresse == NULL ? NULL : (*e)->CallObjectMethod(e, adresse, (*e)->GetMethodID(e, ia, "getAddress", "()[B"));
    unsigned char a[4], c[4];
    int i;
    if(b == NULL || (*e)->GetArrayLength(e, b) != 4) return -1;
    (*e)->GetByteArrayRegion(e, b, 0, 4, (jbyte *)c);
    for(i = 0; i < 2; i++) if(carte(i, a) && memcmp(a, c, 4) == 0) return i;
    return -1;
}
#define NI(name) JNICALL Java_java_net_NetworkInterface_##name
/* Utilisés aussi par les sockets de libnet. */
jfieldID ni_indexID, ni_addrsID;
JNIEXPORT void NI(init)(JNIEnv *env, jclass c) {
    if(c == NULL && (c = (*env)->FindClass(env, "java/net/NetworkInterface")) == NULL) return;    /* PlainDatagramSocketImpl.init passe 0 */
    ni_indexID = (*env)->GetFieldID(env, c, "index", "I");
    if (ni_indexID != NULL)
        ni_addrsID = (*env)->GetFieldID(env, c, "addrs", "[Ljava/net/InetAddress;");
}
JNIEXPORT jobjectArray NI(getAll)(JNIEnv *env, jclass c) {
    jobject un = interfaceJava(env, 0), deux = (*env)->ExceptionCheck(env) ? NULL : interfaceJava(env, 1);
    jobjectArray t = un == NULL ? NULL : (*env)->NewObjectArray(env, deux != NULL ? 2 : 1, c, un);
    if(t != NULL && deux != NULL) (*env)->SetObjectArrayElement(env, t, 1, deux);
    return t;
}
JNIEXPORT jobject NI(getByName0)(JNIEnv *env, jclass c, jstring n) {
    const char *s = (*env)->GetStringUTFChars(env, n, NULL);
    int i = s == NULL ? -1 : strcmp(s, "lo0") == 0 ? 0 : strcmp(s, "eth0") == 0 ? 1 : -1;
    if(s != NULL) (*env)->ReleaseStringUTFChars(env, n, s);
    return interfaceJava(env, i < 0 ? 9 : i);
}
JNIEXPORT jobject NI(getByIndex0)(JNIEnv *env, jclass c, jint i) { return interfaceJava(env, i > 0 ? i - 1 : 9); }
JNIEXPORT jobject NI(getByInetAddress0)(JNIEnv *env, jclass c, jobject a) { int i = numero(env, a); return i < 0 ? NULL : interfaceJava(env, i); }
JNIEXPORT jboolean NI(boundInetAddress0)(JNIEnv *env, jclass c, jobject a) { return numero(env, a) >= 0; }
JNIEXPORT jboolean NI(isUp0)(JNIEnv *env, jclass c, jstring n, jint i) { unsigned char a[4]; return i > 0 && carte(i - 1, a); }
JNIEXPORT jboolean NI(isLoopback0)(JNIEnv *env, jclass c, jstring n, jint i) { return i == 1; }
JNIEXPORT jboolean NI(supportsMulticast0)(JNIEnv *env, jclass c, jstring n, jint i) { return JNI_FALSE; }
JNIEXPORT jboolean NI(isP2P0)(JNIEnv *env, jclass c, jstring n, jint i) { return JNI_FALSE; }
JNIEXPORT jbyteArray NI(getMacAddr0)(JNIEnv *env, jclass c, jbyteArray a, jstring n, jint i) { return NULL; }
JNIEXPORT jint NI(getMTU0)(JNIEnv *env, jclass c, jstring n, jint i) { return i == 1 ? 16384 : 1500; }

/* ---- sun.nio.fs.LinuxNativeDispatcher : les « disques » (Files.getFileStore) sont ceux de la PS4. Java lit d'abord la
 * longueur des lignes puis revient au début : un faux fichier d'un caractère par disque. ---- */
#include <stdio.h>
#include <string.h>
#define LND(name) JNICALL Java_sun_nio_fs_LinuxNativeDispatcher_##name
static jfieldID disque[4];
JNIEXPORT void LND(init)(JNIEnv *env, jclass c) {
    static const char *const nom[4] = { "name", "dir", "fstype", "opts" };
    jclass e = (*env)->FindClass(env, "sun/nio/fs/UnixMountEntry");
    int i;
    for(i = 0; i < 4 && e != NULL && !(*env)->ExceptionCheck(env); i++) disque[i] = (*env)->GetFieldID(env, e, nom[i], "[B");
}
JNIEXPORT jlong LND(setmntent0)(JNIEnv *env, jclass c, jlong p, jlong m) { return (jlong)(size_t)fmemopen("012", 3, "r"); }
JNIEXPORT jint LND(getmntent0)(JNIEnv *env, jclass c, jlong f, jobject e, jlong b, jint n) {
    static const char *const dossier[3] = { "/", "/data", "/app0" };
    const char *v[4] = { "ps4", NULL, "ufs", "rw" };
    int k = f ? fgetc((FILE *)(size_t)f) - '0' : -1, i;
    if(k < 0 || k > 2 || disque[3] == NULL) return -1;
    v[1] = dossier[k]; if(k == 2) v[3] = "ro";
    for(i = 0; i < 4; i++) {
        jbyteArray o = (*env)->NewByteArray(env, strlen(v[i]));
        if(o == NULL) return -1;
        (*env)->SetByteArrayRegion(env, o, 0, strlen(v[i]), (const jbyte *)v[i]);
        (*env)->SetObjectField(env, e, disque[i], o);
    }
    return 0;
}
JNIEXPORT jint LND(getlinelen)(JNIEnv *env, jclass c, jlong f) { return -1; }
JNIEXPORT void LND(endmntent)(JNIEnv *env, jclass c, jlong f) { if(f) fclose((FILE *)(size_t)f); }

/* ---- sun.management.OperatingSystemImpl (demandé par log4j) : -1 signifie
 * « information indisponible ». ---- */
#include <time.h>
#define OS(name) JNICALL Java_sun_management_OperatingSystemImpl_##name
JNIEXPORT void OS(initialize0)(JNIEnv *env, jclass c) {}
JNIEXPORT jlong OS(getCommittedVirtualMemorySize0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getFreePhysicalMemorySize0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getFreeSwapSpaceSize0)(JNIEnv *env, jobject o) { return 0; }
JNIEXPORT jlong OS(getMaxFileDescriptorCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getOpenFileDescriptorCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getProcessCpuTime0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jdouble OS(getProcessCpuLoad0)(JNIEnv *env, jobject o) { return -1.0; }
JNIEXPORT jdouble OS(getSystemCpuLoad0)(JNIEnv *env, jobject o) { return -1.0; }
JNIEXPORT jdouble OS(getSingleCpuLoad0)(JNIEnv *env, jobject o, jint n) { return -1.0; }
JNIEXPORT jlong OS(getTotalPhysicalMemorySize0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getTotalSwapSpaceSize0)(JNIEnv *env, jobject o) { return 0; }
JNIEXPORT jint OS(getHostConfiguredCpuCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jint OS(getHostOnlineCpuCount0)(JNIEnv *env, jobject o) { return -1; }
JNIEXPORT jlong OS(getHostTotalCpuTicks0)(JNIEnv *env, jobject o) { return -1; }

/* ---- Intégrations de bureau et de système, absentes sur PS4 ---- */
#define FALSE_FN(name) \
    JNIEXPORT jboolean JNICALL Java_##name(JNIEnv *env, jclass c) { return JNI_FALSE; }
#define NULL_FN(name) \
    JNIEXPORT jobject JNICALL Java_##name(JNIEnv *env, jobject o) { return NULL; }
FALSE_FN(java_util_logging_FileHandler_isSetUID)
FALSE_FN(sun_net_spi_DefaultProxySelector_init)
NULL_FN(sun_net_spi_DefaultProxySelector_getSystemProxy)
NULL_FN(sun_net_dns_ResolverConfigurationImpl_localDomain0)
NULL_FN(sun_net_dns_ResolverConfigurationImpl_fallbackDomain0)
FALSE_FN(sun_nio_fs_GnomeFileTypeDetector_initializeGio)
FALSE_FN(sun_nio_fs_GnomeFileTypeDetector_initializeGnomeVfs)
FALSE_FN(sun_nio_fs_MagicFileTypeDetector_initialize0)
FALSE_FN(sun_net_ExtendedOptionsImpl_flowSupported)
FALSE_FN(sun_net_ExtendedOptionsImpl_keepAliveOptionsSupported)
JNIEXPORT void JNICALL Java_sun_net_ExtendedOptionsImpl_init(JNIEnv *env, jclass c) {}
JNIEXPORT jint JNICALL Java_sun_net_PortConfig_getLower0(JNIEnv *env, jclass c) { return -1; }
JNIEXPORT jint JNICALL Java_sun_net_PortConfig_getUpper0(JNIEnv *env, jclass c) { return -1; }
FALSE_FN(jdk_internal_platform_CgroupMetrics_isUseContainerSupport)

/* Pas de processus externes sur PS4 : l'exception prévue par Java. */
JNIEXPORT void JNICALL Java_java_lang_UNIXProcess_init(JNIEnv *env, jclass c) {}
JNIEXPORT jint JNICALL Java_java_lang_UNIXProcess_forkAndExec(JNIEnv *env, jobject o, jint mode, jbyteArray helper,
        jbyteArray prog, jbyteArray args, jint argc, jbyteArray envp, jint envc, jbyteArray dir, jintArray fds, jboolean merge) {
    jclass x = (*env)->FindClass(env, "java/io/IOException");
    if(x != NULL) (*env)->ThrowNew(env, x, "aucun processus externe sur PS4");
    return -1;
}
JNIEXPORT jint JNICALL Java_java_lang_UNIXProcess_waitForProcessExit(JNIEnv *env, jobject o, jint pid) { return -1; }
JNIEXPORT void JNICALL Java_java_lang_UNIXProcess_destroyProcess(JNIEnv *env, jclass c, jint pid, jboolean force) {}

/* ---- java.awt.Font : la classe se charge, mais aucune police n'est fournie ---- */
JNIEXPORT void JNICALL Java_java_awt_Font_initIDs(JNIEnv *env, jclass c) {}

/* ---- Surveillance de fichiers (WatchService) : pas d'inotify sur PS4. Le service s'ouvre et se ferme normalement mais
 * n'annonce aucun changement. Forge 1.13+ s'en sert pour relire ses réglages modifiés pendant la partie. ---- */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
static void ioErreur(JNIEnv *env, const char *m) {
    jclass x = (*env)->FindClass(env, "java/io/IOException");
    if(x != NULL) (*env)->ThrowNew(env, x, m);
}
JNIEXPORT jint JNICALL Java_sun_nio_fs_LinuxWatchService_eventSize(JNIEnv *env, jclass c) { return 16; }
JNIEXPORT jintArray JNICALL Java_sun_nio_fs_LinuxWatchService_eventOffsets(JNIEnv *env, jclass c) {
    static const jint o[5] = { 0, 4, 8, 12, 16 };
    jintArray r = (*env)->NewIntArray(env, 5);
    if(r != NULL) (*env)->SetIntArrayRegion(env, r, 0, 5, o);
    return r;
}
/* Une lecture de ce descripteur attend toujours : l'autre bout reste ouvert et muet. */
JNIEXPORT jint JNICALL Java_sun_nio_fs_LinuxWatchService_inotifyInit(JNIEnv *env, jclass c) {
    int muet[2];        /* un tube par service (dup refuse les sockets de l'émulateur) ; quelques services au plus */
    if(pipe(muet) != 0) { ioErreur(env, "surveillance de fichiers impossible"); return -1; }
    return muet[0];
}
JNIEXPORT jint JNICALL Java_sun_nio_fs_LinuxWatchService_inotifyAddWatch(JNIEnv *env, jclass c, jint fd, jlong chemin, jint masque) {
    static int suivant;
    return __sync_add_and_fetch(&suivant, 1);
}
JNIEXPORT void JNICALL Java_sun_nio_fs_LinuxWatchService_inotifyRmWatch(JNIEnv *env, jclass c, jint fd, jint wd) {}
JNIEXPORT void JNICALL Java_sun_nio_fs_LinuxWatchService_configureBlocking(JNIEnv *env, jclass c, jint fd, jboolean bloquant) {
    int f = fcntl(fd, F_GETFL);
    if(f != -1) fcntl(fd, F_SETFL, bloquant ? f & ~O_NONBLOCK : f | O_NONBLOCK);
}
JNIEXPORT void JNICALL Java_sun_nio_fs_LinuxWatchService_socketpair(JNIEnv *env, jclass c, jintArray sv) {
    int p[2];       /* Java écrit dans sv[1] et lit sv[0] : un tube suffit */
    if(pipe(p) != 0) ioErreur(env, "surveillance de fichiers impossible");
    else (*env)->SetIntArrayRegion(env, sv, 0, 2, (jint *)p);
}
JNIEXPORT jint JNICALL Java_sun_nio_fs_LinuxWatchService_poll(JNIEnv *env, jclass c, jint a, jint b) {
    struct pollfd p[2] = { { .fd = a, .events = POLLIN }, { .fd = b, .events = POLLIN } };
    int n = poll(p, 2, -1);
    if(n < 0) { if(errno == EINTR) return 0; ioErreur(env, "surveillance de fichiers interrompue"); }
    return n;
}
