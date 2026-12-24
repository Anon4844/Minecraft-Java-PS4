#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "son.h"

enum { BOUCLE = 0x1007, TAMPON = 0x1009, INITIAL = 0x1011, JOUE, PAUSE, ARRET, NOM = 0xA001, ENUM, VALEUR, OPERATION, MEMOIRE };
#define FILE_MAX 64
typedef struct { int16_t *d; int n, voies, hz, bits, octets, vivant, usages; } Tampon;     /* n : échantillons par voie */
typedef struct {
    int vivant, etat, boucle, relatif, file[FILE_MAX], nfile, cur;      /* cur : tampon joué ; avant lui, ceux qui sont finis */
    double pos;                                                         /* dans le tampon courant */
    float gain, pitch, gmin, gmax, ref, rolloff, max, p[3], v[3], g, d; /* g, d : volumes du bloc précédent */
    int neuf, propre;                                                   /* propre : modèle de distance de cette voix, + 1 ; 0 : celui de tous */
} Voix;
static Voix voix[SON_VOIX + 1];
static Tampon *tampons; static int ntampons;
static float oreille[3], regard[6] = { 0, 0, -1, 0, 1, 0 }, general = 1;
static int modele_tous = 0xD002, faute;
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
#define PRENDRE pthread_mutex_lock(&verrou)
#define RENDRE pthread_mutex_unlock(&verrou)
static void fauter(int e) { if(faute == 0) faute = e; }

static Voix *voixDe(int id) { if(id > 0 && id <= SON_VOIX && voix[id].vivant) return &voix[id]; fauter(NOM); return NULL; }
static Tampon *tamponDe(int id) { if(id > 0 && id < ntampons && tampons[id].vivant) return &tampons[id]; return NULL; }
int sonErreur(void) { int e; PRENDRE; e = faute; faute = 0; RENDRE; return e; }

static void vider(Voix *s) {
    int i;
    for(i = 0; i < s->nfile; i++) if(s->file[i]) tampons[s->file[i]].usages--;
    s->nfile = s->cur = 0; s->pos = 0;
}
void sonGenSources(int n, int *ids) {
    int i, k = 0;
    PRENDRE;
    for(i = 1; i <= SON_VOIX; i++) k += !voix[i].vivant;
    if(n < 0 || n > k) fauter(n < 0 ? VALEUR : MEMOIRE);
    else for(i = 1, k = 0; k < n; i++) if(!voix[i].vivant) {
        Voix *s = &voix[i];
        memset(s, 0, sizeof(*s));
        s->vivant = 1; s->etat = INITIAL; s->gain = s->pitch = s->gmax = s->ref = s->rolloff = 1; s->max = 3.4e38f;
        ids[k++] = i;
    }
    RENDRE;
}
void sonDeleteSources(int n, const int *ids) {
    int i;
    PRENDRE;
    for(i = 0; i < n; i++) { Voix *s = voixDe(ids[i]); if(s) { vider(s); s->vivant = 0; } }
    RENDRE;
}
int sonIsSource(int id) { return id > 0 && id <= SON_VOIX && voix[id].vivant; }
void sonTaire(void) { int i; PRENDRE; for(i = 1; i <= SON_VOIX; i++) if(voix[i].vivant) { vider(&voix[i]); voix[i].etat = ARRET; } RENDRE; }

void sonGenBuffers(int n, int *ids) {
    int i, k = 0;
    PRENDRE;
    for(i = 1; k < n; i++) {
        if(i >= ntampons) {
            Tampon *t = realloc(tampons, sizeof(Tampon) * (ntampons + 256));
            if(t == NULL) { fauter(MEMOIRE); while(k > 0) tampons[ids[--k]].vivant = 0; break; }
            tampons = t; memset(t + ntampons, 0, sizeof(Tampon) * 256); ntampons += 256;
        }
        if(!tampons[i].vivant) { memset(&tampons[i], 0, sizeof(Tampon)); tampons[i].vivant = 1; tampons[i].voies = 1; tampons[i].bits = 16; ids[k++] = i; }
    }
    RENDRE;
}
void sonDeleteBuffers(int n, const int *ids) {
    int i;
    PRENDRE;
    for(i = 0; i < n; i++) {
        Tampon *t = tamponDe(ids[i]);
        if(ids[i] == 0) continue;
        if(t == NULL) fauter(NOM); else if(t->usages > 0) fauter(OPERATION); else { free(t->d); memset(t, 0, sizeof(*t)); }
    }
    RENDRE;
}
int sonIsBuffer(int id) { int r; PRENDRE; r = id == 0 || tamponDe(id) != NULL; RENDRE; return r; }
void sonBufferData(int id, int format, const void *d, int octets, int hz) {
    int seize = format & 1, voies = format & 2 ? 2 : 1, n = octets / voies / (seize ? 2 : 1), i;
    int16_t *t, *vieux = NULL;
    Tampon *b;
    if(format < 0x1100 || format > 0x1103 || octets < 0 || hz <= 0) { PRENDRE; fauter(format < 0x1100 || format > 0x1103 ? ENUM : VALEUR); RENDRE; return; }
    if((t = malloc((size_t)n * voies * 2 + 2)) == NULL) { PRENDRE; fauter(MEMOIRE); RENDRE; return; }
    if(seize) memcpy(t, d, (size_t)n * voies * 2); else for(i = 0; i < n * voies; i++) t[i] = (int16_t)((((const uint8_t *)d)[i] - 128) * 256);
    PRENDRE;
    if((b = tamponDe(id)) == NULL) { fauter(NOM); vieux = t; }
    else if(b->usages > 0) { fauter(OPERATION); vieux = t; }
    else { vieux = b->d; b->d = t; b->n = n; b->voies = voies; b->hz = hz; b->bits = seize ? 16 : 8; b->octets = octets; }
    RENDRE;
    free(vieux);
}
int sonGetBuffer(int id, int quoi) {
    int r = 0;
    Tampon *b;
    PRENDRE;
    if((b = tamponDe(id)) == NULL) fauter(NOM);
    else switch(quoi) { case 0x2001: r = b->hz; break; case 0x2002: r = b->bits; break; case 0x2003: r = b->voies; break; case 0x2004: r = b->octets; break; default: fauter(ENUM); }
    RENDRE;
    return r;
}

static void placer(Voix *s, double secondes, double ech) {       /* début compté depuis la tête de la file */
    int i;
    for(i = 0; i < s->nfile; i++) {
        Tampon *b = &tampons[s->file[i]];
        double p = secondes >= 0 ? secondes * b->hz : ech;
        if(p < b->n) { s->cur = i; s->pos = p; return; }
        if(secondes >= 0) secondes -= (double)b->n / b->hz; else ech -= b->n;
    }
}
void sonSourcefv(int id, int quoi, const float *v, int n) {
    Voix *s;
    PRENDRE;
    if((s = voixDe(id)) != NULL) switch(quoi) {
        case 0x1003: if(v[0] > 0) s->pitch = v[0]; else fauter(VALEUR); break;
        case 0x1004: if(n == 3) memcpy(s->p, v, 12); break;
        case 0x1006: if(n == 3) memcpy(s->v, v, 12); break;
        case 0x1005: case 0x1001: case 0x1002: case 0x1022: break;      /* cônes : sans effet ici */
        case 0x100A: if(v[0] >= 0) s->gain = v[0]; else fauter(VALEUR); break;
        case 0x100D: s->gmin = v[0]; break;
        case 0x100E: s->gmax = v[0]; break;
        case 0x1020: s->ref = v[0]; break;
        case 0x1021: s->rolloff = v[0]; break;
        case 0x1023: s->max = v[0]; break;
        case 0x1024: placer(s, v[0], 0); break;
        case 0x1025: placer(s, -1, v[0]); break;
        case 0x1026: placer(s, -1, s->nfile ? (int)v[0] / (tampons[s->file[0]].voies * tampons[s->file[0]].bits / 8) : 0); break;
        case 0x202: s->relatif = v[0] != 0; break;
        case BOUCLE: s->boucle = v[0] != 0; break;
        default: fauter(ENUM);
    }
    RENDRE;
}
void sonSourcei(int id, int quoi, int v) {
    Voix *s;
    float f = v;
    if(quoi != TAMPON) { sonSourcefv(id, quoi, &f, 1); return; }
    PRENDRE;
    if((s = voixDe(id)) != NULL) {
        if(s->etat == JOUE || s->etat == PAUSE) fauter(OPERATION);
        else if(v != 0 && tamponDe(v) == NULL) fauter(VALEUR);
        else { vider(s); if(v != 0) { s->file[0] = v; s->nfile = 1; tampons[v].usages++; } }
    }
    RENDRE;
}
float sonGetSource(int id, int quoi) {
    Voix *s;
    float r = 0;
    int i;
    PRENDRE;
    if((s = voixDe(id)) != NULL) switch(quoi) {
        case 0x1010: r = s->etat; break;
        case 0x1015: r = s->nfile; break;
        case 0x1016: r = s->etat == ARRET ? s->nfile : s->boucle || s->etat == INITIAL ? 0 : s->cur; break;
        case TAMPON: r = s->nfile ? s->file[s->cur < s->nfile ? s->cur : s->nfile - 1] : 0; break;
        case 0x1024: case 0x1025: case 0x1026:
            if(s->etat != JOUE && s->etat != PAUSE) break;
            for(i = 0; i <= s->cur && i < s->nfile; i++) {
                Tampon *b = &tampons[s->file[i]];
                double p = i < s->cur ? b->n : (int)s->pos;
                r += quoi == 0x1024 ? p / b->hz : quoi == 0x1025 ? p : p * b->voies * b->bits / 8;
            }
            break;
        case 0x1003: r = s->pitch; break;
        case 0x100A: r = s->gain; break;
        case 0x100D: r = s->gmin; break;
        case 0x100E: r = s->gmax; break;
        case 0x1020: r = s->ref; break;
        case 0x1021: r = s->rolloff; break;
        case 0x1023: r = s->max; break;
        case 0x202: r = s->relatif; break;
        case BOUCLE: r = s->boucle; break;
        default: fauter(ENUM);
    }
    RENDRE;
    return r;
}
void sonEtat(int id, int etat) {
    Voix *s;
    PRENDRE;
    if((s = voixDe(id)) != NULL) switch(etat) {
        case JOUE:
            if(s->etat != PAUSE) { s->cur = 0; if(s->etat != INITIAL) s->pos = 0; s->neuf = 1; }
            s->etat = s->nfile ? JOUE : ARRET; break;
        case PAUSE: if(s->etat == JOUE) s->etat = PAUSE; break;
        case ARRET: if(s->etat != INITIAL) { s->etat = ARRET; s->cur = 0; s->pos = 0; } break;
        case INITIAL: s->etat = INITIAL; s->cur = 0; s->pos = 0; break;
    }
    RENDRE;
}
void sonQueue(int id, int n, const int *b) {
    Voix *s;
    int i;
    PRENDRE;
    if((s = voixDe(id)) != NULL) {
        for(i = 0; i < n; i++) if(tamponDe(b[i]) == NULL) break;
        if(i < n) fauter(NOM); else if(n < 0 || s->nfile + n > FILE_MAX) fauter(OPERATION);
        else for(i = 0; i < n; i++) { if(s->etat == ARRET && s->cur == 0) s->cur = 0; s->file[s->nfile++] = b[i]; tampons[b[i]].usages++; }
    }
    RENDRE;
}
void sonUnqueue(int id, int n, int *b) {
    Voix *s;
    int i, finis;
    PRENDRE;
    if((s = voixDe(id)) != NULL) {
        finis = s->etat == ARRET ? s->nfile : s->etat == INITIAL || s->boucle ? 0 : s->cur;
        if(n < 0 || n > finis) fauter(VALEUR);
        else {
            for(i = 0; i < n; i++) { b[i] = s->file[i]; tampons[b[i]].usages--; }
            memmove(s->file, s->file + n, sizeof(int) * (s->nfile - n)); s->nfile -= n; s->cur = s->cur > n ? s->cur - n : 0;
        }
    }
    RENDRE;
}
void sonListener(int quoi, const float *v) {
    PRENDRE;
    switch(quoi) { case 0x1004: memcpy(oreille, v, 12); break; case 0x100F: memcpy(regard, v, 24); break; case 0x100A: general = v[0]; break; case 0x1006: break; default: fauter(ENUM); }
    RENDRE;
}
void sonModele(int m) { PRENDRE; if(m == 0 || (m >= 0xD001 && m <= 0xD006)) modele_tous = m; else fauter(VALEUR); RENDRE; }

void sonModeleVoix(int id, int m) { Voix *s; PRENDRE; if((s = voixDe(id)) != NULL) s->propre = m + 1; RENDRE; }

/* Volumes gauche et droit d'une voix : distance, puis côté. Un son stéréo n'a pas de place dans l'espace. */
static void volumes(const Voix *s, int voies, float *g, float *d) {
    float x[3], l, k = s->gain, cote = 0;
    int modele = s->propre ? s->propre - 1 : modele_tous;
    int i;
    for(i = 0; i < 3; i++) x[i] = s->p[i] - (s->relatif ? 0 : oreille[i]);
    l = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
    if(voies == 1) {
        float r = l;
        if(modele & 1 ? 0 : 1) { if(r < s->ref) r = s->ref; if(r > s->max) r = s->max; }     /* modèles bornés : 2, 4, 6 */
        if(modele == 0xD001 || modele == 0xD002) { float q = s->ref + s->rolloff * (r - s->ref); if(s->ref > 0 && q > 0) k *= s->ref / q; }
        else if(modele == 0xD003 || modele == 0xD004) { if(s->max > s->ref) { float q = 1 - s->rolloff * (r - s->ref) / (s->max - s->ref); k *= q < 0 ? 0 : q > 1 ? 1 : q; } }
        else if(modele >= 0xD005 && r > 0 && s->ref > 0) k *= powf(r / s->ref, -s->rolloff);
        if(l > 1e-4f) {
            if(s->relatif) cote = x[0] / l;
            else {
                const float *a = regard, *h = regard + 3;
                float dr[3] = { a[1] * h[2] - a[2] * h[1], a[2] * h[0] - a[0] * h[2], a[0] * h[1] - a[1] * h[0] }, n = sqrtf(dr[0] * dr[0] + dr[1] * dr[1] + dr[2] * dr[2]);
                if(n > 1e-6f) cote = (x[0] * dr[0] + x[1] * dr[1] + x[2] * dr[2]) / (n * l);
            }
        }
    }
    if(k < s->gmin) k = s->gmin;
    if(k > s->gmax) k = s->gmax;
    k *= general;
    if(voies == 2) { *g = *d = k; return; }
    cote = (cote * .85f + 1) * .78539816f;      /* jamais tout à fait muet de l'autre côté */
    *g = k * cosf(cote); *d = k * sinf(cote);
}
void sonMelanger(int16_t *sortie, int n) {
    static float m[2 * 4096];
    int i, j;
    if(n > 4096) n = 4096;
    memset(m, 0, sizeof(float) * 2 * n);
    PRENDRE;
    for(i = 1; i <= SON_VOIX; i++) {
        Voix *s = &voix[i];
        float g, d, pg, pd;
        Tampon *b;
        double pas;
        if(!s->vivant || s->etat != JOUE) continue;
        b = &tampons[s->file[s->cur]]; volumes(s, b->voies, &g, &d);
        if(s->neuf) { s->g = g; s->d = d; s->neuf = 0; }
        pg = (g - s->g) / n; pd = (d - s->d) / n;       /* volume qui glisse sur le bloc : pas de claquement */
        pas = (double)b->hz * s->pitch / SON_HZ;
        for(j = 0; j < n; j++) {
            int p, q, a0, a1;
            float f;
            while(s->pos >= b->n) {
                s->pos -= b->n;
                if(++s->cur >= s->nfile) { if(s->boucle) s->cur = 0; else break; }
                b = &tampons[s->file[s->cur]]; pas = (double)b->hz * s->pitch / SON_HZ;
                if(b->n == 0) { s->pos = 0; if(s->boucle) { int k, tot = 0; for(k = 0; k < s->nfile; k++) tot += tampons[s->file[k]].n; if(tot == 0) { s->cur = s->nfile; break; } } }
            }
            if(s->cur >= s->nfile) { s->etat = ARRET; s->cur = 0; s->pos = 0; break; }
            p = (int)s->pos; f = (float)(s->pos - p); a0 = p * b->voies; a1 = a0 + b->voies;
            if(p + 1 < b->n) q = 0;
            else {          /* raccord avec la suite */
                const Tampon *z = s->cur + 1 < s->nfile ? &tampons[s->file[s->cur + 1]] : s->boucle ? &tampons[s->file[0]] : b;
                q = z != b && z->voies == b->voies && z->n > 0; if(z == b) a1 = s->boucle ? 0 : a0;
                if(q) { float x = b->d[a0] + f * (z->d[0] - b->d[a0]), y = b->voies == 2 ? b->d[a0 + 1] + f * (z->d[1] - b->d[a0 + 1]) : x;
                    m[2 * j] += x * s->g; m[2 * j + 1] += y * s->d; }
                else if(z != b) a1 = a0;
            }
            if(!q) {
                float x = b->d[a0] + f * (b->d[a1] - b->d[a0]), y = b->voies == 2 ? b->d[a0 + 1] + f * (b->d[a1 + 1] - b->d[a0 + 1]) : x;
                m[2 * j] += x * s->g; m[2 * j + 1] += y * s->d;
            }
            s->g += pg; s->d += pd; s->pos += pas;
        }
        s->g = g; s->d = d;
    }
    RENDRE;
    for(i = 0; i < 2 * n; i++) { float x = m[i]; sortie[i] = x > 32767 ? 32767 : x < -32768 ? -32768 : (int16_t)lrintf(x); }
}
