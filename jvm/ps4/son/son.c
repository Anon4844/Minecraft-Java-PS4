#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <xmmintrin.h>
#include "son.h"
#include "salle.h"

enum { BOUCLE = 0x1007, TAMPON = 0x1009, INITIAL = 0x1011, JOUE, PAUSE, ARRET, NOM = 0xA001, ENUM, VALEUR, OPERATION, MEMOIRE };
#define FILE_MAX 64
typedef struct { int16_t *d; int n, voies, hz, bits, octets, vivant, usages; } Tampon;     /* n : échantillons par voie */
#define ENVOIS 4
#define SALLES 8
#define OBJETS 256
typedef struct {
    int vivant, etat, boucle, relatif, file[FILE_MAX], nfile, cur;      /* cur : tampon joué ; avant lui, ceux qui sont finis */
    double pos;                                                         /* dans le tampon courant */
    float gain, pitch, gmin, gmax, ref, rolloff, max, p[3], v[3], g, d; /* g, d : volumes du bloc précédent */
    float air, loin, fg, fa, fz[2];                                     /* absorption de l'air ; filtre direct : volume, réglage des aigus, mémoire */
    float dgain, dhf; struct { int salle; float gain, hf, g, a, z; } envoi[ENVOIS];     /* filtres posés sur la voix (copiés, comme le veut OpenAL) ; g, a, z : bloc précédent */
    int contexte, neuf, propre;                                                   /* propre : modèle de distance de cette voix, + 1 ; 0 : celui de tous */
} Voix;
static Voix voix[SON_VOIX + 1];
static Tampon *tampons; static int ntampons;
/* Contextes : le jeu a le sien ; un mod de discussion vocale en ouvre un autre, dans son fil, avec sa propre écoute. 0 : quand personne n'en a ouvert. */
#define CONTEXTES 9
typedef struct { int vivant, modele, faute; float oreille[3], regard[6], general; } Contexte;
#define NEUF { 1, 0xD002, 0, { 0, 0, 0 }, { 0, 0, -1, 0, 1, 0 }, 1 }
static Contexte contextes[CONTEXTES] = { NEUF };
static int commun; static __thread int du_fil;      /* celui de tous ; celui du fil, s'il en a un */
#define ICI (&contextes[du_fil ? du_fil : commun])
typedef struct { int vivant, type; float v[S_NB]; } Effet;              /* type 1 : réverbération, 0x8000 : la même avec tous ses réglages */
typedef struct { int vivant, type; float gain, hf; } Filtre;            /* type 1 : passe-bas, le seul */
typedef struct { int vivant, effet, seul, pret, utile; float gain, duree, loin; Salle *s; } Piece;
static Effet effets[OBJETS]; static Filtre filtres[OBJETS]; static Piece pieces[SALLES + 1];
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
#define PRENDRE pthread_mutex_lock(&verrou)
#define RENDRE pthread_mutex_unlock(&verrou)
static void fauter(int e) { if(ICI->faute == 0) ICI->faute = e; }

static Voix *voixDe(int id) { if(id > 0 && id <= SON_VOIX && voix[id].vivant) return &voix[id]; fauter(NOM); return NULL; }
static Tampon *tamponDe(int id) { if(id > 0 && id < ntampons && tampons[id].vivant) return &tampons[id]; return NULL; }
int sonErreur(void) { int e; PRENDRE; e = ICI->faute; ICI->faute = 0; RENDRE; return e; }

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
        s->vivant = 1; s->contexte = du_fil ? du_fil : commun; s->etat = INITIAL; s->gain = s->pitch = s->gmax = s->ref = s->rolloff = 1; s->max = 3.4e38f; s->dgain = s->dhf = 1;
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

int sonContexte(void) {
    static const Contexte neuf = NEUF;
    int i;
    PRENDRE;
    for(i = 1; i < CONTEXTES && contextes[i].vivant; i++);
    if(i < CONTEXTES) contextes[i] = neuf; else i = 0;
    RENDRE;
    return i;
}
void sonFinContexte(int c) {
    int i;
    if(c <= 0 || c >= CONTEXTES) return;
    PRENDRE;
    for(i = 1; i <= SON_VOIX; i++) if(voix[i].vivant && voix[i].contexte == c) { vider(&voix[i]); voix[i].vivant = 0; }
    contextes[c].vivant = 0; if(commun == c) commun = 0;
    if(du_fil == c) du_fil = 0;
    RENDRE;
}
int sonChoisir(int c, int fil) {        /* fil : pour ce fil seulement ; 0 : plus aucun */
    int bon;
    PRENDRE;
    bon = c >= 0 && c < CONTEXTES && contextes[c].vivant;
    if(bon) { if(fil) du_fil = c; else { commun = c; du_fil = 0; } }
    RENDRE;
    return bon;
}
int sonCourant(int fil) { return fil || du_fil ? du_fil : commun; }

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
        case 0x20005: { int f = (int)v[0]; if(f == 0) s->dgain = s->dhf = 1; else if(f > 0 && f < OBJETS && filtres[f].vivant) { Filtre *q = &filtres[f]; s->dgain = q->type ? q->gain : 1; s->dhf = q->type ? q->hf : 1; } else fauter(VALEUR); break; }
        case 0x20007: if(v[0] >= 0 && v[0] <= 10) s->air = v[0]; else fauter(VALEUR); break;
        case 0x20008: if(v[0] >= 0 && v[0] <= 10) s->loin = v[0]; else fauter(VALEUR); break;
        case 0x20009: case 0x2000A: case 0x2000B: case 0x2000C: break;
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
        case 0x20007: r = s->air; break;
        case 0x20008: r = s->loin; break;
        case 0x20009: case 0x2000A: case 0x2000B: case 0x2000C: r = 1; break;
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
    switch(quoi) { case 0x1004: memcpy(ICI->oreille, v, 12); break; case 0x100F: memcpy(ICI->regard, v, 24); break; case 0x100A: ICI->general = v[0]; break; case 0x1006: break; default: fauter(ENUM); }
    RENDRE;
}
void sonModele(int m) { PRENDRE; if(m == 0 || (m >= 0xD001 && m <= 0xD006)) ICI->modele = m; else fauter(VALEUR); RENDRE; }

void sonModeleVoix(int id, int m) { Voix *s; PRENDRE; if((s = voixDe(id)) != NULL) s->propre = m + 1; RENDRE; }

/* Extension EFX : filtres, effets, pièces. Chaque voix peut envoyer une part de son son dans quatre pièces, chacune avec sa réverbération. */
void sonEnvoi(int id, int piece, int envoi, int filtre) {
    Voix *s;
    PRENDRE;
    if((s = voixDe(id)) != NULL) {
        if(envoi < 0 || envoi >= ENVOIS || piece < 0 || piece > SALLES || (piece && !pieces[piece].vivant) || filtre < 0 || filtre >= OBJETS || (filtre && !filtres[filtre].vivant)) fauter(VALEUR);
        else { Filtre *q = &filtres[filtre]; int vrai = filtre && q->type;
            s->envoi[envoi].salle = piece; s->envoi[envoi].gain = vrai ? q->gain : 1; s->envoi[envoi].hf = vrai ? q->hf : 1; }
    }
    RENDRE;
}
void sonGenEfx(int genre, int n, int *ids) {
    int i, k = 0, max = genre == SON_PIECE ? SALLES + 1 : OBJETS;
    PRENDRE;
#define VIVANT(i) (genre == SON_PIECE ? &pieces[i].vivant : genre == SON_EFFET ? &effets[i].vivant : &filtres[i].vivant)
    for(i = 1; i < max; i++) k += !*VIVANT(i);
    if(n < 0 || n > k) fauter(n < 0 ? VALEUR : MEMOIRE);
    else for(i = 1, k = 0; k < n; i++) if(!*VIVANT(i)) {
        if(genre == SON_PIECE) { Salle *g = pieces[i].s; memset(&pieces[i], 0, sizeof(Piece)); pieces[i].s = g; pieces[i].gain = 1; pieces[i].seul = 1; }
        else if(genre == SON_EFFET) memset(&effets[i], 0, sizeof(Effet)); else { memset(&filtres[i], 0, sizeof(Filtre)); filtres[i].gain = filtres[i].hf = 1; }
        *VIVANT(i) = 1; ids[k++] = i;
    }
    RENDRE;
}
int sonIsEfx(int genre, int i) { return i > 0 && i < (genre == SON_PIECE ? SALLES + 1 : OBJETS) && *VIVANT(i); }
void sonDeleteEfx(int genre, int n, const int *ids) {
    int i, j, k;
    PRENDRE;
    for(i = 0; i < n; i++) {
        if(ids[i] == 0) continue;
        if(!sonIsEfx(genre, ids[i])) { fauter(NOM); continue; }
        if(genre == SON_PIECE) {
            for(j = 1, k = 0; j <= SON_VOIX; j++) { int m; for(m = 0; m < ENVOIS; m++) k += voix[j].vivant && voix[j].envoi[m].salle == ids[i]; }
            if(k) { fauter(OPERATION); continue; } }
        *VIVANT(ids[i]) = 0;
    }
    RENDRE;
}
static const signed char simple[14] = { -1, S_DENSITE, S_DIFFUSION, S_GAIN, S_GAINHF, S_DUREE, S_DUREEHF, S_PREMIERS, S_PREMIERS_DELAI, S_TARDIF, S_TARDIF_DELAI, S_AIR, S_LOIN, S_LIMITE };
static const signed char complet[24] = { -1, S_DENSITE, S_DIFFUSION, S_GAIN, S_GAINHF, S_GAINLF, S_DUREE, S_DUREEHF, S_DUREELF, S_PREMIERS, S_PREMIERS_DELAI, -2, S_TARDIF, S_TARDIF_DELAI, -2,
    S_ECHO, S_ECHO_FORCE, S_MODULATION, S_MODULATION_FORCE, S_AIR, S_REFHF, S_REFLF, S_LOIN, S_LIMITE };
static int reglage(const Effet *e, int q) { return q <= 0 ? -1 : e->type == 1 && q < 14 ? simple[q] : e->type == 0x8000 && q < 24 ? complet[q] : -1; }
void sonEfx(int genre, int id, int quoi, float v) {
    int k;
    PRENDRE;
    if(!sonIsEfx(genre, id)) fauter(NOM);
    else if(genre == SON_FILTRE) {
        Filtre *f = &filtres[id];
        if(quoi == 0x8001) { if(v == 0 || v == 1) { f->type = (int)v; f->gain = f->hf = 1; } else fauter(VALEUR); }
        else if(f->type != 1 || (quoi != 1 && quoi != 2)) fauter(ENUM);
        else if(!(v >= 0 && v <= 1)) fauter(VALEUR);
        else if(quoi == 1) f->gain = v; else f->hf = v;
    } else if(genre == SON_EFFET) {
        Effet *e = &effets[id];
        if(quoi == 0x8001) { if(v == 0 || v == 1 || v == 0x8000) { e->type = (int)v; for(k = 0; k < S_NB; k++) e->v[k] = salle_bornes[k][2]; } else fauter(VALEUR); }
        else if((k = reglage(e, quoi)) == -1) fauter(ENUM);
        else if(k >= 0) { if(v >= salle_bornes[k][0] && v <= salle_bornes[k][1]) e->v[k] = v; else fauter(VALEUR); }
    } else {
        Piece *p = &pieces[id];
        if(quoi == 2) { if(v >= 0 && v <= 1) p->gain = v; else fauter(VALEUR); }
        else if(quoi == 3) p->seul = v != 0;
        else if(quoi != 1) fauter(ENUM);
        else if(v == 0) p->effet = p->pret = 0;
        else if(!sonIsEfx(SON_EFFET, (int)v)) fauter(VALEUR);
        else if(p->s == NULL && (p->s = salleNouvelle()) == NULL) fauter(MEMOIRE);
        else { const Effet *e = &effets[(int)v]; p->effet = (int)v; p->pret = e->type != 0; if(p->pret) { salleRegler(p->s, e->v); p->duree = e->v[S_DUREE]; p->loin = e->v[S_LOIN]; } }
    }
    RENDRE;
}
float sonGetEfx(int genre, int id, int quoi) {
    float r = 0;
    int k;
    PRENDRE;
    if(!sonIsEfx(genre, id)) fauter(NOM);
    else if(genre == SON_FILTRE) { Filtre *f = &filtres[id]; if(quoi == 0x8001) r = f->type; else if(f->type == 1 && (quoi == 1 || quoi == 2)) r = quoi == 1 ? f->gain : f->hf; else fauter(ENUM); }
    else if(genre == SON_EFFET) { Effet *e = &effets[id]; if(quoi == 0x8001) r = e->type; else if((k = reglage(e, quoi)) == -1) fauter(ENUM); else if(k >= 0) r = e->v[k]; }
    else { Piece *p = &pieces[id]; if(quoi == 1) r = p->effet; else if(quoi == 2) r = p->gain; else if(quoi == 3) r = p->seul; else fauter(ENUM); }
    RENDRE;
    return r;
}

/* Volumes gauche et droit d'une voix : distance, puis côté. Un son stéréo n'a pas de place dans l'espace. */
static void volumes(const Voix *s, int voies, float *g, float *d, float *loin) {
    float x[3], l, k = s->gain, cote = 0;
    const Contexte *c = &contextes[s->contexte];
    int modele = s->propre ? s->propre - 1 : c->modele;
    int i;
    for(i = 0; i < 3; i++) x[i] = s->p[i] - (s->relatif ? 0 : c->oreille[i]);
    l = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]); *loin = voies == 1 ? l : 0;
    if(voies == 1) {
        float r = l;
        if(modele & 1 ? 0 : 1) { if(r < s->ref) r = s->ref; if(r > s->max) r = s->max; }     /* modèles bornés : 2, 4, 6 */
        if(modele == 0xD001 || modele == 0xD002) { float q = s->ref + s->rolloff * (r - s->ref); if(s->ref > 0 && q > 0) k *= s->ref / q; }
        else if(modele == 0xD003 || modele == 0xD004) { if(s->max > s->ref) { float q = 1 - s->rolloff * (r - s->ref) / (s->max - s->ref); k *= q < 0 ? 0 : q > 1 ? 1 : q; } }
        else if(modele >= 0xD005 && r > 0 && s->ref > 0) k *= powf(r / s->ref, -s->rolloff);
        if(l > 1e-4f) {
            if(s->relatif) cote = x[0] / l;
            else {
                const float *a = c->regard, *h = c->regard + 3;
                float dr[3] = { a[1] * h[2] - a[2] * h[1], a[2] * h[0] - a[0] * h[2], a[0] * h[1] - a[1] * h[0] }, n = sqrtf(dr[0] * dr[0] + dr[1] * dr[1] + dr[2] * dr[2]);
                if(n > 1e-6f) cote = (x[0] * dr[0] + x[1] * dr[1] + x[2] * dr[2]) / (n * l);
            }
        }
    }
    if(k < s->gmin) k = s->gmin;
    if(k > s->gmax) k = s->gmax;
    k *= c->general;
    if(voies == 2) { *g = *d = k; return; }
    cote = (cote * .85f + 1) * .78539816f;      /* jamais tout à fait muet de l'autre côté */
    *g = k * cosf(cote); *d = k * sinf(cote);
}
/* passage à 48 000 Hz par une courbe à travers quatre points : une droite entre deux rend les aigus sales */
static inline float quatre(const int16_t *d, int v, float f) {
    float a = d[-v], b = d[0], c = d[v], e = d[2 * v];
    return b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a)));
}
/* Beaucoup de sons à la fois (explosions) dépassent ce que la sortie sait dire. Au lieu de couper net, ce qui grésille,
 * le volume baisse juste assez, tout de suite, puis revient en une demi-seconde. */
static void limiter(const float *m, int16_t *sortie, int n) {
    static float niveau = 1;
    float pic = 0, but, g = niveau;
    int i, v, court = n < 64 ? n : 64;
    for(i = 0; i < 2 * n; i++) { float a = fabsf(m[i]); if(a > pic) pic = a; }
    but = pic > 31000 ? 31000 / pic : 1;
    if(but > niveau) but = fminf(but, niveau + (float)n / (SON_HZ / 2));
    for(i = 0; i < n; i++) {
        g = but < niveau ? (i < court ? niveau + (but - niveau) * (i + 1) / court : but) : niveau + (but - niveau) * (i + 1) / n;
        for(v = 0; v < 2; v++) { float x = m[2 * i + v] * g; sortie[2 * i + v] = x > 32767 ? 32767 : x < -32768 ? -32768 : (int16_t)lrintf(x); }
    }
    niveau = but;
}
/* force des aigus (à 5 000 Hz) -> réglage d'un filtre d'ordre 1 */
static float aigus(float hf) { float e = hf * hf, b; if(e > .9998f) return 0; if(e < 1e-5f) e = 1e-5f; b = 1 - e * .7933533f; return (b - sqrtf(b * b - (1 - e) * (1 - e))) / (1 - e); }
/* Voix filtrée ou envoyée dans des pièces : seul contient son son tel quel, n échantillons stéréo. */
static float envois[SALLES + 1][4096];
static void envoyer(Voix *s, const float *seul, float *m, int n, int voies, float g, float d, float loin, int neuf) {
    float r = loin < s->ref ? s->ref : loin > s->max ? s->max : loin, hf = s->dhf, a, fg = s->dgain, k, pa, pf, pg, pd;
    int i, e;
    if(s->air > 0) hf *= powf(.9943f, s->air * (r - s->ref));
    a = aigus(hf);
    if(neuf) { s->fa = a; s->fg = fg; s->fz[0] = s->fz[1] = 0; }
    pa = (a - s->fa) / n; pf = (fg - s->fg) / n; pg = (g - s->g) / n; pd = (d - s->d) / n;
    for(i = 0; i < n; i++) {
        float x = seul[2 * i], y = seul[2 * i + 1], b = s->fa + pa * i, v = s->fg + pf * i;
        s->fz[0] = x + b * (s->fz[0] - x); s->fz[1] = y + b * (s->fz[1] - y);
        m[2 * i] += s->fz[0] * v * (s->g + pg * i); m[2 * i + 1] += s->fz[1] * v * (s->d + pd * i);
    }
    s->fa = a; s->fg = fg;
    for(e = 0; e < ENVOIS; e++) {
        Piece *p = &pieces[s->envoi[e].salle];
        float z = s->envoi[e].z, *o = envois[s->envoi[e].salle], q, v, ea, ev;
        if(s->envoi[e].salle == 0 || !p->vivant || !p->pret) { s->envoi[e].g = 0; continue; }
        k = s->gain * contextes[s->contexte].general * s->envoi[e].gain;
        q = s->ref + (p->seul ? s->loin + p->loin : s->rolloff) * (r - s->ref); if(s->ref > 0 && q > 0) k *= s->ref / q;
        if(p->seul && r > s->ref) k *= powf(10, -3 * (r - s->ref) / (p->duree * 343.3f));       /* la salle est déjà un peu éteinte quand le son nous arrive */
        a = aigus(s->envoi[e].hf);
        if(neuf) { s->envoi[e].g = k; s->envoi[e].a = a; z = 0; }
        v = s->envoi[e].g; ev = (k - v) / n; ea = (a - s->envoi[e].a) / n; q = s->envoi[e].a;
        if(!p->utile) { memset(o, 0, sizeof(float) * n); p->utile = 1; }
        for(i = 0; i < n; i++, v += ev, q += ea) { float x = voies == 2 ? .5f * (seul[2 * i] + seul[2 * i + 1]) : seul[2 * i]; z = x + q * (z - x); o[i] += z * v; }
        s->envoi[e].g = k; s->envoi[e].a = a; s->envoi[e].z = z;
    }
}
void sonMelanger(int16_t *sortie, int n) {
    static float m[2 * 4096], seul[2 * 4096];
    unsigned mode = _mm_getcsr();
    int i, j;
    if(n > 4096) n = 4096;
    _mm_setcsr(mode | 0x8040);      /* une réverbération qui s'éteint finit en nombres minuscules, très lents à calculer */
    memset(m, 0, sizeof(float) * 2 * n);
    PRENDRE;
    for(i = 1; i <= SON_VOIX; i++) {
        Voix *s = &voix[i];
        float g, d, pg, pd, loin, *o = m, vg = 0, vd = 0;
        int neuf = s->neuf, voies, e, filtree = s->dgain != 1 || s->dhf != 1 || s->air > 0 || s->fa > 0 || (s->fg != 1 && s->fg != 0);
        Tampon *b;
        double pas;
        if(!s->vivant || s->etat != JOUE) continue;
        b = &tampons[s->file[s->cur]]; volumes(s, b->voies, &g, &d, &loin); voies = b->voies;
        for(e = 0; e < ENVOIS; e++) filtree |= s->envoi[e].salle;
        if(s->neuf) { s->g = g; s->d = d; s->neuf = 0; }
        pg = (g - s->g) / n; pd = (d - s->d) / n;       /* volume qui glisse sur le bloc : pas de claquement */
        if(filtree) { o = seul; memset(seul, 0, sizeof(float) * 2 * n); vg = s->g; vd = s->d; s->g = s->d = 1; pg = pd = 0; }     /* d'abord seule, sans volume */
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
                    o[2 * j] += x * s->g; o[2 * j + 1] += y * s->d; }
                else if(z != b) a1 = a0;
            }
            if(!q) {
                float x, y;
                if(p > 0 && p + 2 < b->n) { x = quatre(b->d + a0, b->voies, f); y = b->voies == 2 ? quatre(b->d + a0 + 1, 2, f) : x; }
                else { x = b->d[a0] + f * (b->d[a1] - b->d[a0]); y = b->voies == 2 ? b->d[a0 + 1] + f * (b->d[a1 + 1] - b->d[a0 + 1]) : x; }
                o[2 * j] += x * s->g; o[2 * j + 1] += y * s->d;
            }
            s->g += pg; s->d += pd; s->pos += pas;
        }
        if(filtree) { s->g = vg; s->d = vd; envoyer(s, seul, m, n, voies, g, d, loin, neuf); }
        s->g = g; s->d = d;
    }
    for(i = 1; i <= SALLES; i++) { Piece *p = &pieces[i]; if(p->vivant && p->pret) salleMelanger(p->s, p->utile ? envois[i] : NULL, m, n, p->gain); p->utile = 0; }
    RENDRE;
    _mm_setcsr(mode);
    limiter(m, sortie, n);
}
