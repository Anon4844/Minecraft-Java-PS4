/* OpenAL 1.1 vu par LWJGL 3, sur le mélangeur de ps4/son. */
#include <string.h>
#include "lwjgl3.h"
#include "../son/son.h"
#include "duo.h"
static int est(const char *s, const char *t) { return s && strcmp(s, t) == 0; }
static void ouvrir(int64_t c) { static int ouvert; if(c && !__sync_lock_test_and_set(&ouvert, 1)) sonOuvrir(); }
L3(int64_t, alcOpenDevice)(const char *nom) { return l3_moi ? 0 : 1; }      /* le son vient du joueur 1 */
L3(uint8_t, alcCloseDevice)(int64_t d) { return 1; }
L3(int64_t, alcCreateContext)(int64_t d, const int *a) { return sonContexte(); }
L3(uint8_t, alcMakeContextCurrent)(int64_t c) { ouvrir(c); return sonChoisir((int)c, 0); }
L3(uint8_t, alcSetThreadContext)(int64_t c) { ouvrir(c); return sonChoisir((int)c, 1); }
L3(int64_t, alcGetThreadContext)(void) { return sonCourant(1); }
L3(int64_t, alcGetCurrentContext)(void) { return sonCourant(0); }
L3(int64_t, alcGetContextsDevice)(int64_t c) { return 1; }
L3(void, alcProcessContext)(int64_t c) { }
L3(void, alcSuspendContext)(int64_t c) { }
L3(void, alcDestroyContext)(int64_t c) { sonFinContexte((int)c); }
L3(int, alcGetError)(int64_t d) { return 0; }
L3(uint8_t, alcIsExtensionPresent)(int64_t d, const char *n) { return est(n, "ALC_EXT_EFX") || est(n, "ALC_EXT_thread_local_context"); }
L3(const char *, alcGetString)(int64_t d, int q) { return q == 0x1006 ? "ALC_EXT_EFX ALC_EXT_thread_local_context" : q == 0 ? "" : "PS4\0"; }
L3(void, alcGetIntegerv)(int64_t d, int q, int n, int *v) {
    static const int attributs[] = { 0x1007, SON_HZ, 0x1010, SON_VOIX - 8, 0x1011, 8, 0 };
    int i;
    if(n <= 0 || v == NULL) return;
    if(q == 0x1003) { for(i = 0; i < 7 && i < n; i++) v[i] = attributs[i]; return; }
    v[0] = q == 0x1000 || q == 0x1001 ? 1 : q == 0x1002 ? 7 : q == 0x1007 ? SON_HZ : q == 0x1010 ? SON_VOIX - 8 : q == 0x1011 ? 8 : q == 0x313 || q == 0x20001 ? 1 : q == 0x20003 ? 4 : 0;
}
L3(int, alGetError)(void) { return sonErreur(); }
L3(const char *, alGetString)(int q) { return q == 0xB002 ? "1.1" : q == 0xB004 ? "AL_EXT_LINEAR_DISTANCE AL_EXT_source_distance_model" : "PS4"; }
L3(uint8_t, alIsExtensionPresent)(const char *s) { return est(s, "AL_EXT_LINEAR_DISTANCE") || est(s, "AL_EXT_source_distance_model"); }
L3(int, alGetEnumValue)(const char *s) { return 0; }
L3(void *, alGetProcAddress)(const char *s) { return l3Fonction(s); }
L3(void *, alcGetProcAddress)(int64_t d, const char *s) { return l3Fonction(s); }
L3(void, alEnable)(int q) { }
L3(void, alDisable)(int q) { }
L3(uint8_t, alIsEnabled)(int q) { return 0; }
L3(int, alGetInteger)(int q) { return 0; }
L3(float, alGetFloat)(int q) { return 0; }
L3(void, alDistanceModel)(int m) { sonModele(m); }
L3(void, alDopplerFactor)(float f) { }
L3(void, alDopplerVelocity)(float f) { }
L3(void, alSpeedOfSound)(float f) { }
L3(void, alListenerf)(int q, float v) { sonListener(q, &v); }
L3(void, alListener3f)(int q, float x, float y, float z) { float v[3] = { x, y, z }; if(q != 0x100F) sonListener(q, v); }
L3(void, alListenerfv)(int q, const float *v) { sonListener(q, v); }
L3(void, alGenSources)(int n, int *v) { sonGenSources(n, v); }
L3(void, alDeleteSources)(int n, const int *v) { sonDeleteSources(n, v); }
L3(uint8_t, alIsSource)(int s) { return sonIsSource(s); }
/* 0xD000 : modèle de distance par source ; Minecraft y met toujours le modèle linéaire (0xD003), ou aucun. */
L3(void, alSourcei)(int s, int q, int v) { if(q == 0xD000) sonModeleVoix(s, v); else sonSourcei(s, q, v); }
L3(void, alSourcef)(int s, int q, float v) { sonSourcefv(s, q, &v, 1); }
L3(void, alSource3f)(int s, int q, float x, float y, float z) { float v[3] = { x, y, z }; sonSourcefv(s, q, v, 3); }
L3(void, alSourcefv)(int s, int q, const float *v) { sonSourcefv(s, q, v, q >= 0x1004 && q <= 0x1006 ? 3 : 1); }
L3(void, alGetSourcei)(int s, int q, int *v) { *v = (int)sonGetSource(s, q); }
L3(void, alGetSourcef)(int s, int q, float *v) { *v = sonGetSource(s, q); }
L3(void, alSourcePlay)(int s) { sonEtat(s, 0x1012); }
L3(void, alSourcePause)(int s) { sonEtat(s, 0x1013); }
L3(void, alSourceStop)(int s) { sonEtat(s, 0x1014); }
L3(void, alSourceRewind)(int s) { sonEtat(s, 0x1011); }
L3(void, alSourceQueueBuffers)(int s, int n, const int *b) { sonQueue(s, n, b); }
L3(void, alSourceUnqueueBuffers)(int s, int n, int *b) { sonUnqueue(s, n, b); }
L3(void, alGenBuffers)(int n, int *v) { sonGenBuffers(n, v); }
L3(void, alDeleteBuffers)(int n, const int *v) { sonDeleteBuffers(n, v); }
L3(uint8_t, alIsBuffer)(int b) { return sonIsBuffer(b); }
L3(void, alBufferData)(int b, int f, const void *d, int n, int hz) { sonBufferData(b, f, d, n, hz); }
L3(void, alGetBufferi)(int b, int q, int *v) { *v = sonGetBuffer(b, q); }
L3(void, alSource3i)(int s, int q, int x, int y, int z) { if(q == 0x20006) sonEnvoi(s, x, y, z); else { float v[3] = { x, y, z }; sonSourcefv(s, q, v, 3); } }
L3(void, alSourceiv)(int s, int q, const int *v) { if(q == 0x20006) sonEnvoi(s, v[0], v[1], v[2]); else if(q >= 0x1004 && q <= 0x1006) { float f[3] = { v[0], v[1], v[2] }; sonSourcefv(s, q, f, 3); } else l3_alSourcei(s, q, *v); }
/* Extension EFX : trois sortes d'objets, mêmes fonctions. Toutes doivent exister, sinon LWJGL les refuse toutes. */
#define EFX(nom, genre) \
L3(void, alGen##nom##s)(int n, int *v) { sonGenEfx(genre, n, v); } \
L3(void, alDelete##nom##s)(int n, const int *v) { sonDeleteEfx(genre, n, v); } \
L3(uint8_t, alIs##nom)(int i) { return sonIsEfx(genre, i); } \
L3(void, al##nom##i)(int i, int q, int v) { sonEfx(genre, i, q, v); } \
L3(void, al##nom##iv)(int i, int q, const int *v) { sonEfx(genre, i, q, *v); } \
L3(void, al##nom##f)(int i, int q, float v) { sonEfx(genre, i, q, v); } \
L3(void, al##nom##fv)(int i, int q, const float *v) { sonEfx(genre, i, q, *v); } \
L3(void, alGet##nom##i)(int i, int q, int *v) { *v = (int)sonGetEfx(genre, i, q); } \
L3(void, alGet##nom##iv)(int i, int q, int *v) { *v = (int)sonGetEfx(genre, i, q); } \
L3(void, alGet##nom##f)(int i, int q, float *v) { *v = sonGetEfx(genre, i, q); } \
L3(void, alGet##nom##fv)(int i, int q, float *v) { *v = sonGetEfx(genre, i, q); }
EFX(Effect, SON_EFFET)
EFX(Filter, SON_FILTRE)
EFX(AuxiliaryEffectSlot, SON_PIECE)
