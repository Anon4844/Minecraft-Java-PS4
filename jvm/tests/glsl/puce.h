#include <stdint.h>
#include "../../ps4/glsl/glsl.h"
typedef struct { uint32_t v0[8]; const float *u; int nu; uint32_t attr[16][4]; float passe[33][4], plat[33][4]; /* résultats : */ float sortie[33][4], demi[256][2]; int garde, instr; } Puce;
void puce(const uint32_t *code, Puce *k);
