/* Réverbération : retard, premiers échos, puis huit lignes à retard bouclées l'une dans l'autre (matrice de Householder).
 * Chaque ligne perd juste ce qu'il faut pour tomber de 60 dB dans la durée demandée, et plus vite dans les aigus. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "salle.h"
#define HZ 48000
#define LIGNES 8
#define L_MAX 4096
#define D_MAX 32768             /* retard d'entrée : 0,4 s au plus */
#define P_MAX 1024
const float salle_bornes[S_NB][3] = {
    { 0, 1, 1 }, { 0, 1, 1 }, { 0, 1, .32f }, { 0, 1, .89f }, { 0, 1, 1 }, { .1f, 20, 1.49f }, { .1f, 2, .83f }, { .1f, 2, 1 }, { 0, 3.16f, .05f }, { 0, .3f, .007f }, { 0, 10, 1.26f }, { 0, .1f, .011f },
    { .075f, .25f, .25f }, { 0, 1, 0 }, { .04f, 4, .25f }, { 0, 1, 0 }, { .892f, 1, .9943f }, { 1000, 20000, 5000 }, { 20, 1000, 250 }, { 0, 10, 0 }, { 0, 1, 1 } };
struct Salle {
    float retard[D_MAX], ligne[LIGNES][L_MAX], passe[4][P_MAX], etat[LIGNES], g[LIGNES], a[LIGNES], entree_a, entree_z, diffusion, premiers, tardif, vieux;
    int t, lon[LIGNES], premiers_n, tardif_n, calme, eteinte;     /* calme : échantillons depuis la dernière entrée ; eteinte : après combien plus rien ne s'entend */
};
Salle *salleNouvelle(void) { Salle *s = calloc(1, sizeof(*s)); if(s) { float v[S_NB]; int i; for(i = 0; i < S_NB; i++) v[i] = salle_bornes[i][2]; salleRegler(s, v); s->calme = s->eteinte; } return s; }

/* filtre d'ordre 1 dont la force vaut g à la fréquence cos = cw */
static float pente(float g, float cw) { float e = g * g, b; if(e > .9998f) return 0; if(e < 1e-5f) e = 1e-5f; b = 1 - e * cw; return (b - sqrtf(b * b - (1 - e) * (1 - e))) / (1 - e); }

void salleRegler(Salle *s, const float *v) {
    static const float secondes[LIGNES] = { .0297f, .0371f, .0411f, .0437f, .0503f, .0571f, .0633f, .0701f };
    float cw = cosf(6.2831853f * fminf(v[S_REFHF], 20000) / HZ), hf = v[S_DUREEHF], perte = 0;
    int i;
    if(v[S_LIMITE] != 0 && v[S_AIR] < 1) {      /* l'air mange les aigus : ils ne peuvent pas durer plus que ça */
        float limite = -6.9078f / (logf(v[S_AIR]) * 343.3f * v[S_DUREE]);
        if(hf > limite) hf = limite < .1f ? .1f : limite;
    }
    for(i = 0; i < LIGNES; i++) {
        int n = (int)(secondes[i] * (.35f + .65f * v[S_DENSITE]) * HZ) | 1;
        float t = (float)n / HZ, g = powf(10, -3 * t / v[S_DUREE]), h = powf(10, -3 * t / (v[S_DUREE] * hf));
        s->lon[i] = n; s->g[i] = g; s->a[i] = hf < 1 ? pente(h / g, cw) : 0; perte += 1 - g * g;
    }
    s->entree_a = pente(v[S_GAINHF], cw); s->diffusion = .65f * v[S_DIFFUSION];
    s->premiers = v[S_GAIN] * v[S_PREMIERS] * .5f;
    s->tardif = v[S_GAIN] * v[S_TARDIF] * sqrtf(perte / LIGNES) * .5f;      /* un son continu ressort aussi fort, que la salle soit courte ou longue */
    s->premiers_n = (int)(v[S_PREMIERS_DELAI] * HZ); s->tardif_n = s->premiers_n + (int)(v[S_TARDIF_DELAI] * HZ);
    s->eteinte = (int)((v[S_DUREE] * 1.2f + .5f) * HZ);
}

void salleMelanger(Salle *s, const float *entree, float *sortie, int n, float volume) {
    static const int echos[4] = { 1, 331, 743, 1201 }, tout[4] = { 142, 107, 379, 277 };
    static const float force[4] = { 1, .75f, .6f, .45f };
    int i, k, t = s->t;
    float vol = s->vieux, pas = (volume - vol) / n;
    if(entree) s->calme = 0;
    else { if(s->calme >= s->eteinte) { s->vieux = volume; return; } s->calme += n; }
    for(i = 0; i < n; i++, t++, vol += pas) {
        float x = entree ? entree[i] : 0, g = 0, d = 0, o[LIGNES], somme = 0, e;
        s->entree_z = x + s->entree_a * (s->entree_z - x); s->retard[t & (D_MAX - 1)] = s->entree_z;
        for(k = 0; k < 4; k++) { float r = s->retard[(t - s->premiers_n - echos[k]) & (D_MAX - 1)] * force[k]; if(k & 1) { d += r; g += r * .4f; } else { g += r; d += r * .4f; } }
        g *= s->premiers; d *= s->premiers;
        e = s->retard[(t - s->tardif_n) & (D_MAX - 1)];
        for(k = 0; k < 4; k++) { float r = s->passe[k][(t - tout[k]) & (P_MAX - 1)], w = e - s->diffusion * r; s->passe[k][t & (P_MAX - 1)] = w; e = r + s->diffusion * w; }
        for(k = 0; k < LIGNES; k++) { float r = s->ligne[k][(t - s->lon[k]) & (L_MAX - 1)] * s->g[k]; o[k] = s->etat[k] = r + s->a[k] * (s->etat[k] - r); somme += o[k]; }
        for(k = 0; k < LIGNES; k++) s->ligne[k][t & (L_MAX - 1)] = o[k] - somme * (2.f / LIGNES) + (k & 1 ? -e : e);
        g += (o[0] + o[2] - o[4] - o[6]) * s->tardif; d += (o[1] + o[3] - o[5] - o[7]) * s->tardif;
        sortie[2 * i] += g * vol; sortie[2 * i + 1] += d * vol;
    }
    s->t = t & 0xFFFFFF; s->vieux = volume;
}
