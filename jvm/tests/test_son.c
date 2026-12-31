/* Le mélangeur, sur PC : hauteur, volume, côté, distance, boucle, flux sans trou, erreurs. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../ps4/son/son.h"
static int rates;
static void v(int ok, const char *t) { printf("son, %s : %s\n", t, ok ? "PASS" : "FAIL"); rates += !ok; }
static int16_t o[96000 * 2];
static void jouer(int n) { int i; for(i = 0; i < n; i += SON_BLOC) sonMelanger(o + 2 * i, n - i < SON_BLOC ? n - i : SON_BLOC); }
static double force(int voie, double hz, int d, int n) { double a = 0, b = 0; int i; for(i = 0; i < n; i++) { a += o[2 * (d + i) + voie] * cos(6.283185307 * hz * i / SON_HZ); b += o[2 * (d + i) + voie] * sin(6.283185307 * hz * i / SON_HZ); } return 2 * sqrt(a * a + b * b) / n; }
int main(void) {
    static int16_t t[44100 * 2]; static unsigned char t8[22050];
    int s, b[4], i, ok; float p[3] = { 0, 0, 0 }, x;
    double g, d;
    for(i = 0; i < 44100; i++) t[i] = (int16_t)(10000 * sin(6.283185307 * 441 * i / 44100));
    for(i = 0; i < 22050; i++) t8[i] = (unsigned char)(128 + 100 * sin(6.283185307 * 441 * i / 22050));
    sonGenSources(1, &s); sonGenBuffers(4, b); sonBufferData(b[0], 0x1101, t, 88200, 44100); sonBufferData(b[1], 0x1100, t8, 22050, 22050);
    v(sonGetBuffer(b[0], 0x2001) == 44100 && sonGetBuffer(b[1], 0x2002) == 8 && sonErreur() == 0, "tampons");
    sonSourcei(s, 0x1009, b[0]); sonEtat(s, 0x1012); jouer(4800); g = force(0, 441, 0, 4800); d = force(1, 441, 0, 4800);
    v(fabs(g - 7071) < 150 && fabs(d - 7071) < 150, "44,1 kHz vers 48 kHz, meme hauteur, centre");
    x = 2; sonSourcefv(s, 0x1003, &x, 1); jouer(4800); v(force(0, 882, 0, 4800) > 6700 && force(0, 441, 0, 4800) < 100, "hauteur doublee"); x = 1; sonSourcefv(s, 0x1003, &x, 1);
    p[0] = 5; x = 0; sonSourcefv(s, 0x1021, &x, 1); sonSourcefv(s, 0x1004, p, 3); jouer(9600); g = force(0, 441, 4800, 4800); d = force(1, 441, 4800, 4800); v(d > 9500 && g < 1500 && g > 500, "a droite");
    { float o6[6] = { 0, 0, 1, 0, 1, 0 }; sonListener(0x100F, o6); jouer(9600); g = force(0, 441, 4800, 4800); d = force(1, 441, 4800, 4800); v(g > 9500 && d < 1500, "demi-tour : a gauche"); }
    { float o6[6] = { 0, 0, -1, 0, 1, 0 }; sonListener(0x100F, o6); }
    sonEtat(s, 0x1014); p[0] = 0; p[2] = -4; x = 1; sonSourcefv(s, 0x1021, &x, 1); sonSourcefv(s, 0x1004, p, 3); sonEtat(s, 0x1012); jouer(4800); v(fabs(force(0, 441, 0, 4800) - 7071 / 4.) < 60, "distance 4 : quatre fois moins fort");
    sonEtat(s, 0x1014); jouer(480); for(ok = 1, i = 0; i < 960; i++) ok &= o[i] == 0; v(ok && sonGetSource(s, 0x1010) == 0x1014, "arret : silence");
    sonSourcei(s, 0x1009, b[1]); p[2] = 0; sonSourcefv(s, 0x1004, p, 3); sonEtat(s, 0x1012); jouer(4800); v(fabs(force(0, 441, 0, 4800) - 25600 * .7071) < 600, "8 bits 22 kHz");
    jouer(48000); v(sonGetSource(s, 0x1010) == 0x1014, "fin naturelle");
    sonSourcei(s, 0x1007, 1); sonEtat(s, 0x1012); jouer(96000); v(sonGetSource(s, 0x1010) == 0x1012 && force(0, 441, 90000, 4800) > 17000, "boucle"); sonEtat(s, 0x1014); sonSourcei(s, 0x1007, 0); sonSourcei(s, 0x1009, 0);
    /* flux : trois morceaux d'une même onde, défilés pendant la lecture */
    for(i = 1; i < 4; i++) { sonBufferData(b[i], 0x1101, t + (i - 1) * 5000, 10000, 44100); }
    sonQueue(s, 3, b + 1); sonEtat(s, 0x1012); jouer(8000); v(sonGetSource(s, 0x1016) == 1 && sonGetSource(s, 0x1015) == 3 && fabs(sonGetSource(s, 0x1025) - 7350) < 2, "flux : un morceau fini");
    { int saut = 0; for(i = 1; i < 8000; i++) { int e = abs(o[2 * i] - o[2 * i - 2]); if(e > saut) saut = e; } v(saut < 440, "flux : raccord sans claquement"); }
    sonDeleteBuffers(1, b + 1); v(sonErreur() == 0xA004, "tampon en usage protege"); i = 0; sonUnqueue(s, 1, &i); v(i == b[1] && sonGetSource(s, 0x1015) == 2 && fabs(sonGetSource(s, 0x1025) - 2350) < 2, "morceau rendu, position gardee");
    sonBufferData(b[1], 0x1101, t + 15000, 10000, 44100); sonQueue(s, 1, b + 1); jouer(20000); { int n[3]; v(sonGetSource(s, 0x1010) == 0x1014 && sonGetSource(s, 0x1016) == 3, "flux epuise : arret"); sonUnqueue(s, 3, n); }
    v(sonErreur() == 0, "pas d'erreur"); sonDeleteSources(1, &s); sonDeleteBuffers(4, b); v(sonErreur() == 0 && !sonIsSource(s), "tout rendu"); sonSourcei(s, 0x1009, 0); v(sonErreur() == 0xA001, "voix inconnue signalee");
    { int n[SON_VOIX + 1]; sonGenSources(SON_VOIX + 1, n); v(sonErreur() == 0xA005, "trop de voix refuse"); }
    {   /* vingt sons forts ensemble : ni coupure nette, ni silence ; puis le volume revient */
        static int16_t q[48000 * 2]; int f[20], bb, net = 0; double h3;
        for(i = 0; i < 48000; i++) q[i] = (int16_t)(20000 * sin(6.283185307 * 480 * i / 48000));
        sonGenBuffers(1, &bb); sonBufferData(bb, 0x1101, q, 96000, 48000); sonGenSources(20, f);
        for(i = 0; i < 20; i++) { sonSourcei(f[i], 0x1009, bb); sonEtat(f[i], 0x1012); }
        jouer(9600); for(i = 4800; i < 9600; i++) net += abs(o[2 * i]) >= 32767;
        g = force(0, 480, 4800, 4800); h3 = force(0, 1440, 4800, 4800);
        v(net == 0 && g > 28000 && h3 < 300, "vingt sons ensemble sans gresiller");
        for(i = 1; i < 20; i++) sonEtat(f[i], 0x1014);
        jouer(28800); jouer(4800); v(fabs(force(0, 480, 0, 4800) - 14142) < 400, "le volume revient");
    }
    printf(rates ? "ECHEC : %d\n" : "SON OK\n", rates); return rates != 0;
}
