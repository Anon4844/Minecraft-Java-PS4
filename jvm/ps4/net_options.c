/* Options de prises : la table de Java (SocketOptionRegistry) est fabriquée sur le PC, avec les numéros de Linux ; la console attend ceux de BSD.
 * Tout échouait sauf TCP_NODELAY : « Invalid argument » à chaque connexion d'Apache HttpClient, donc des mods qui vont sur Internet.
 * Compilé à la place de Net.c, qu'il contient (voir build_ps4.sh). */
#define Java_sun_nio_ch_Net_setIntOption0 ps4SetIntOption0
#define Java_sun_nio_ch_Net_getIntOption0 ps4GetIntOption0
#include "Net.c"
#undef Java_sun_nio_ch_Net_setIntOption0
#undef Java_sun_nio_ch_Net_getIntOption0

static void ps4Option(jint *niveau, jint *option) {
    static const short prise[][2] = { { 2, 0x0004 }, { 6, 0x0020 }, { 7, 0x1001 }, { 8, 0x1002 }, { 9, 0x0008 }, { 10, 0x0100 }, { 13, 0x0080 }, { 15, 0x0200 } };      /* REUSEADDR BROADCAST SNDBUF RCVBUF KEEPALIVE OOBINLINE LINGER REUSEPORT */
    static const short ip[][2] = { { 1, 3 }, { 2, 4 }, { 32, 9 }, { 33, 10 }, { 34, 11 } }, ip6[][2] = { { 67, 61 }, { 17, 9 }, { 18, 10 }, { 19, 11 }, { 26, 27 } };       /* TOS TTL MULTICAST_IF _TTL _LOOP */
    const short (*t)[2]; size_t n, i;
    if(*niveau == 1) { t = prise; n = sizeof(prise) / sizeof(*prise); *niveau = 0xffff; }
    else if(*niveau == 0) { t = ip; n = sizeof(ip) / sizeof(*ip); }
    else if(*niveau == 41) { t = ip6; n = sizeof(ip6) / sizeof(*ip6); }
    else return;
    for(i = 0; i < n; i++) if(t[i][0] == *option) { *option = t[i][1]; return; }
}

JNIEXPORT jint JNICALL Java_sun_nio_ch_Net_getIntOption0(JNIEnv *env, jclass c, jobject fdo, jboolean conv, jint niveau, jint option) {
    ps4Option(&niveau, &option);
    return ps4GetIntOption0(env, c, fdo, conv, niveau, option);
}

JNIEXPORT void JNICALL Java_sun_nio_ch_Net_setIntOption0(JNIEnv *env, jclass c, jobject fdo, jboolean conv, jint niveau, jint option, jint v, jboolean v6) {
    ps4Option(&niveau, &option);
    ps4SetIntOption0(env, c, fdo, conv, niveau, option, v, v6);
}
