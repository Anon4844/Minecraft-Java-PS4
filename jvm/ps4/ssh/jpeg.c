/* Petit encodeur JPEG (de base, 4:4:4, tables de l'annexe K) pour les images de « piloter ». */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "jpeg.h"

static const uint8_t ZZ[64] = { 0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,
    35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63 };
static const uint8_t QY[64] = { 16,11,10,16,24,40,51,61, 12,12,14,19,26,58,60,55, 14,13,16,24,40,57,69,56, 14,17,22,29,51,87,80,62,
    18,22,37,56,68,109,103,77, 24,35,55,64,81,104,113,92, 49,64,78,87,103,121,120,101, 72,92,95,98,112,100,103,99 };
static const uint8_t QC[64] = { 17,18,24,47,99,99,99,99, 18,21,26,66,99,99,99,99, 24,26,56,99,99,99,99,99, 47,66,99,99,99,99,99,99,
    99,99,99,99,99,99,99,99, 99,99,99,99,99,99,99,99, 99,99,99,99,99,99,99,99, 99,99,99,99,99,99,99,99 };
/* tables de Huffman : 16 longueurs puis valeurs */
static const uint8_t DC[2][28] = { { 0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0, 0,1,2,3,4,5,6,7,8,9,10,11 }, { 0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0, 0,1,2,3,4,5,6,7,8,9,10,11 } };
static const uint8_t AC[2][178] = { {
    0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,0x7d,
    0x01,0x02,0x03,0x00,0x04,0x11,0x05,0x12,0x21,0x31,0x41,0x06,0x13,0x51,0x61,0x07,0x22,0x71,0x14,0x32,0x81,0x91,0xa1,0x08,0x23,0x42,0xb1,0xc1,0x15,0x52,0xd1,0xf0,
    0x24,0x33,0x62,0x72,0x82,0x09,0x0a,0x16,0x17,0x18,0x19,0x1a,0x25,0x26,0x27,0x28,0x29,0x2a,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,
    0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x83,0x84,0x85,0x86,0x87,0x88,0x89,
    0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,
    0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa }, {
    0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,0x77,
    0x00,0x01,0x02,0x03,0x11,0x04,0x05,0x21,0x31,0x06,0x12,0x41,0x51,0x07,0x61,0x71,0x13,0x22,0x32,0x81,0x08,0x14,0x42,0x91,0xa1,0xb1,0xc1,0x09,0x23,0x33,0x52,0xf0,
    0x15,0x62,0x72,0xd1,0x0a,0x16,0x24,0x34,0xe1,0x25,0xf1,0x17,0x18,0x19,0x1a,0x26,0x27,0x28,0x29,0x2a,0x35,0x36,0x37,0x38,0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,
    0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0x82,0x83,0x84,0x85,0x86,0x87,
    0x88,0x89,0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,
    0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa } };

typedef struct { uint8_t *p; uint64_t bits; int n; } Flux;
typedef struct { uint16_t code[256]; uint8_t len[256]; } Huff;

static void preparer(Huff *h, const uint8_t *t) {
    int i, j, k = 16, c = 0;
    memset(h, 0, sizeof(*h));
    for(i = 0; i < 16; i++, c <<= 1) for(j = 0; j < t[i]; j++, k++) { h->code[t[k]] = c++; h->len[t[k]] = i + 1; }
}
static void mettre(Flux *f, unsigned v, int n) {
    f->bits = f->bits << n | v; f->n += n;
    while(f->n >= 8) { uint8_t b = f->bits >> (f->n -= 8); *f->p++ = b; if(b == 0xFF) *f->p++ = 0; }
}
static void valeur(Flux *f, const Huff *h, int zeros, int v) {
    int a = abs(v), n = 0;
    while(a >> n) n++;
    mettre(f, h->code[zeros << 4 | n], h->len[zeros << 4 | n]);
    if(n) mettre(f, (v < 0 ? v - 1 : v) & ((1 << n) - 1), n);
}
/* DCT à une dimension (AAN) : les facteurs d'échelle sont dans les tables de quantification */
static void dct(float *d, int s) {
    float a0 = d[0] + d[7*s], a7 = d[0] - d[7*s], a1 = d[s] + d[6*s], a6 = d[s] - d[6*s], a2 = d[2*s] + d[5*s], a5 = d[2*s] - d[5*s], a3 = d[3*s] + d[4*s], a4 = d[3*s] - d[4*s];
    float b0 = a0 + a3, b3 = a0 - a3, b1 = a1 + a2, b2 = a1 - a2, z1 = (b2 + b3) * .707106781f, z2, z3, z4, z5, z11, z13;
    d[0] = b0 + b1; d[4*s] = b0 - b1; d[2*s] = b3 + z1; d[6*s] = b3 - z1;
    b0 = a4 + a5; b1 = a5 + a6; b2 = a6 + a7;
    z5 = (b0 - b2) * .382683433f; z2 = b0 * .541196100f + z5; z4 = b2 * 1.306562965f + z5; z3 = b1 * .707106781f;
    z11 = a7 + z3; z13 = a7 - z3;
    d[5*s] = z13 + z2; d[3*s] = z13 - z2; d[s] = z11 + z4; d[7*s] = z11 - z4;
}
static void segment(Flux *f, int marque, int taille) { *f->p++ = 0xFF; *f->p++ = marque; *f->p++ = (taille + 2) >> 8; *f->p++ = taille + 2; }

/* rvb : w x h pixels de 3 octets. out : au moins w * h * 3 + 2048 octets. Renvoie la taille. */
int jpegEcrire(const uint8_t *rvb, int w, int h, int qualite, uint8_t *out) {
    static const float K[8] = { 1, 1.387039845f, 1.306562965f, 1.175875602f, 1, .785694958f, .541196100f, .275899379f };
    Flux f = { out, 0, 0 };
    Huff hd[2], ha[2];
    uint8_t q[2][64];
    float iq[2][64], b[3][64];
    int avant[3] = { 0, 0, 0 }, i, c, x, y, s = qualite < 50 ? 5000 / qualite : 200 - 2 * qualite;
    for(c = 0; c < 2; c++) {
        preparer(&hd[c], DC[c]); preparer(&ha[c], AC[c]);
        for(i = 0; i < 64; i++) {
            int v = ((c ? QC : QY)[i] * s + 50) / 100;
            q[c][i] = v < 1 ? 1 : v > 255 ? 255 : v;
            iq[c][i] = 1 / (q[c][i] * K[i >> 3] * K[i & 7] * 8);
        }
    }
    *f.p++ = 0xFF; *f.p++ = 0xD8;
    segment(&f, 0xE0, 14); memcpy(f.p, "JFIF\0\1\1\0\0\1\0\1\0\0", 14); f.p += 14;
    segment(&f, 0xDB, 130); for(c = 0; c < 2; c++) { *f.p++ = c; for(i = 0; i < 64; i++) *f.p++ = q[c][ZZ[i]]; }
    segment(&f, 0xC0, 15); *f.p++ = 8; *f.p++ = h >> 8; *f.p++ = h; *f.p++ = w >> 8; *f.p++ = w; *f.p++ = 3;
    for(c = 0; c < 3; c++) { *f.p++ = c + 1; *f.p++ = 0x11; *f.p++ = c > 0; }
    segment(&f, 0xC4, 2 * (29 + 179));
    for(c = 0; c < 2; c++) { *f.p++ = c; memcpy(f.p, DC[c], 28); f.p += 28; *f.p++ = 0x10 | c; memcpy(f.p, AC[c], 178); f.p += 178; }
    segment(&f, 0xDA, 10); *f.p++ = 3; for(c = 0; c < 3; c++) { *f.p++ = c + 1; *f.p++ = c ? 0x11 : 0; } *f.p++ = 0; *f.p++ = 63; *f.p++ = 0;

    for(y = 0; y < h; y += 8) for(x = 0; x < w; x += 8) {
        for(i = 0; i < 64; i++) {
            int px = x + (i & 7), py = y + (i >> 3);
            const uint8_t *p = rvb + ((py < h ? py : h - 1) * w + (px < w ? px : w - 1)) * 3;
            b[0][i] = .299f * p[0] + .587f * p[1] + .114f * p[2] - 128;
            b[1][i] = -.168736f * p[0] - .331264f * p[1] + .5f * p[2];
            b[2][i] = .5f * p[0] - .418688f * p[1] - .081312f * p[2];
        }
        for(c = 0; c < 3; c++) {
            int v[64], zeros = 0, fin = 63;
            for(i = 0; i < 8; i++) dct(b[c] + i * 8, 1);
            for(i = 0; i < 8; i++) dct(b[c] + i, 8);
            for(i = 0; i < 64; i++) { float r = b[c][ZZ[i]] * iq[c > 0][ZZ[i]]; v[i] = (int)(r < 0 ? r - .5f : r + .5f); }
            valeur(&f, &hd[c > 0], 0, v[0] - avant[c]); avant[c] = v[0];
            while(fin > 0 && v[fin] == 0) fin--;
            for(i = 1; i <= fin; i++) {
                if(v[i] == 0) { zeros++; continue; }
                for(; zeros > 15; zeros -= 16) mettre(&f, ha[c > 0].code[0xF0], ha[c > 0].len[0xF0]);
                valeur(&f, &ha[c > 0], zeros, v[i]); zeros = 0;
            }
            if(fin < 63) mettre(&f, ha[c > 0].code[0], ha[c > 0].len[0]);
        }
    }
    mettre(&f, 0x7F, 7);
    *f.p++ = 0xFF; *f.p++ = 0xD9;
    return (int)(f.p - out);
}
