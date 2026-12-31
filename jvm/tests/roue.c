/* Pages « Mods » du menu rapide : lecture d'options.txt et des noms, puis une image. roue DOSSIER SORTIE.ppm */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include "../ps4/gl/roue.h"
uint64_t sceKernelGetProcessTime(void) { static uint64_t t; return t += 1000; }
static unsigned char im[720][1280][3];
static void rect(void *c, int x, int y, int w, int h, unsigned rgb) { int i, j; for(j = y < 0 ? 0 : y; j < y + h && j < 720; j++) for(i = x < 0 ? 0 : x; i < x + w && i < 1280; i++) { im[j][i][0] = rgb >> 16; im[j][i][1] = rgb >> 8; im[j][i][2] = rgb; } }
void roueLangue(int fr);
int main(int n, char **a) {
    int m[2] = { 128, 128 }, haut[2] = { 128, 0 }, rc; RoueChoix c = { 0 }; FILE *f;
    roueLangue(1); roueDossier(a[1]); roueOuvrir(0, 1); roueLire(0, 0x20, m, m, &c); roueLire(0, 0, m, m, &c);
    roueLire(0, 0x800, m, m, &c); roueLire(0, 0, haut, m, &c); roueDessiner(0, 1280, 720, rect, NULL);
    f = fopen(a[2], "wb"); fprintf(f, "P6\n1280 720\n255\n"); fwrite(im, 1, sizeof(im), f); fclose(f);
    rc = roueLire(0, 0x4000, m, m, &c); printf("choix %d : genre %d, touches %d %d, avec %d, refermee %d\n", rc, c.genre, c.code2, c.code3, c.avec, !roueOuverte(0));
    roueOuvrir(0, 1); roueLire(0, 0x20, m, m, &c); roueLire(0, 0, m, m, &c); c.code3 = 0; rc = roueLire(0, 0x4000, m, m, &c); printf("croix droite puis croix : %d, encore la touche %d\n", rc, c.code3); return 0;
}
