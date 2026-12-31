/* Lecture des manettes par scePad, et pointeur des menus. */
#include <stdio.h>
#include <string.h>
#include "jni.h"
#include <pthread.h>
#include "../gfx/gfx.h"
#include "distant.h"
#include "clavier.h"

int sceUserServiceInitialize(void *params);
int sceUserServiceGetInitialUser(int *user);
int sceUserServiceGetLoginUserIdList(int liste[4]);
int scePadInit(void);
int scePadClose(int handle);
uint64_t sceKernelGetProcessTime(void);
int scePadOpen(int user, int type, int index, void *param);
int scePadGetHandle(int user, unsigned int type, unsigned int index);
int scePadReadState(int handle, void *data);
int sceKernelLoadStartModule(const char *, size_t, const void *, unsigned, void *, int *); int sceKernelDlsym(int, const char *, void **); const char *sceKernelGetFsSandboxRandomWord(void);

/* Début de ScePadData ; la suite n'est pas employée. */
typedef union {
    struct {
        unsigned int buttons;
        unsigned char lx, ly, rx, ry, l2, r2, pad[2];
        float quat[4], vel[3], acc[3];
        unsigned char touch[24], connected;
    } d;
    unsigned char room[1024];
} PadData;

/* Joueur 0 : celui qui a lancé l'application. Joueur 1 : l'autre utilisateur connecté, dès que sa manette l'est. */
static int utilisateurs[2] = { -1, -1 };
int padUtilisateur(int joueur) { return utilisateurs[joueur & 1]; }
static int openPad(int joueur) {
    int user = -1, liste[4] = { -1, -1, -1, -1 }, h, rc, i;
    sceUserServiceInitialize(NULL);         /* erreur si déjà fait : sans suite */
    if((rc = sceUserServiceGetInitialUser(&user)) != 0) { if(joueur == 0) printf("manette: utilisateur absent 0x%x\n", rc); return -1; }
    if(joueur > 0) {
        if(sceUserServiceGetLoginUserIdList(liste) != 0) return -1;
        for(i = 0; i < 4 && (liste[i] == -1 || liste[i] == user); i++) ;
        if(i == 4) return -1;
        user = liste[i];
    }
    utilisateurs[joueur] = user;
    scePadInit();
    if((h = scePadOpen(user, 0, 0, NULL)) < 0) {
        rc = h;
        if((h = scePadGetHandle(user, 0, 0)) < 0) printf("manette: joueur %d, ouverture refusee 0x%x\n", joueur + 1, rc);
    }
    if(h >= 0 && joueur > 0) printf("manette: joueur %d, ouverte\n", joueur + 1);
    return h;
}

static void *fonctionPad(const char *nom) {
    char f[128]; int h, r = 0; void *a = NULL;
    snprintf(f, sizeof(f), "/%s/common/lib/libScePad.sprx", sceKernelGetFsSandboxRandomWord());
    if((h = sceKernelLoadStartModule(f, 0, NULL, 0, NULL, &r)) < 0) h = sceKernelLoadStartModule("/system/common/lib/libScePad.sprx", 0, NULL, 0, NULL, &r);
    if(h < 0 || sceKernelDlsym(h, nom, &a) != 0) { printf("manette: %s absente\n", nom); return NULL; }
    return a;
}
static int px[2], py[2], shown[2];
static int poignees[2] = { -2, -2 };
/* le joueur vient de changer de compte : sa manette est à rouvrir */
void padRelire(int joueur) { if(poignees[joueur] >= 0) scePadClose(poignees[joueur]); poignees[joueur] = -2; }
/* boutons, puis les sticks gauche x y et droit x y. 1 : branchée. */
int padLireJoueur(int joueur, int v[5]) {
    static uint64_t essai;
    int handle = poignees[joueur];
    PadData p;
    int i, n, passes = 0;
    static unsigned char h[32][120];         /* ScePadData sans marge ; scePadRead n'est pas dans la liste du premier paquet publié : cherchée à l'exécution */
    static int (*historique)(int, void *, int); static int cherche;
    /* le second joueur peut arriver plus tard : un essai toutes les deux secondes */
    if(handle == -2 || (joueur > 0 && handle < 0 && sceKernelGetProcessTime() - essai > 2000000)) {
        if(joueur > 0) essai = sceKernelGetProcessTime();
        handle = poignees[joueur] = openPad(joueur);
    }
    if(handle < 0) return 0;
    /* tout ce qui s'est passé depuis la dernière lecture : un appui plus court qu'une image compte aussi */
    if(!cherche) { cherche = 1; historique = fonctionPad("scePadRead"); }
    n = historique ? historique(handle, h, 32) : 0;
    for(i = 0; i < n && i < 32; i++) { unsigned b; memcpy(&b, h[i], 4); if(h[i][76] && !(b >> 31)) passes |= b; }
    memset(&p, 0, sizeof(p));
    if(scePadReadState(handle, &p) != 0) {      /* utilisateur déconnecté : on cherchera le suivant */
        if(joueur > 0) { scePadClose(handle); poignees[joueur] = -1; }
        return 0;
    }
    /* bit 31 : boutons gardés par le système (menu PS, clavier à l'écran) */
    if(!p.d.connected || p.d.buttons >> 31) return 0;
    v[0] = p.d.buttons | passes; v[1] = p.d.lx; v[2] = p.d.ly; v[3] = p.d.rx; v[4] = p.d.ry;
    return 1;
}
int padLire(int v[5]) { return padLireJoueur(0, v); }       /* sert aussi au launcher */
#ifndef PUBLIC
/* Une vraie partie, gardée pour les essais (version Debug seulement, et si /data/mcps4/enregistrer existe) : ce que fait la manette et la durée des
 * images, dans /data/mcps4/partie_N.txt. « M ms boutons gx gy dx dy menu » à chaque changement ; « S ms images moyenne pire menu » chaque seconde.
 * Rien d'autre : ni compte, ni texte saisi. Un scénario la rejoue par « rejouer FICHIER ». */
int gfxNumero(void);
void padPartie(int branchee, const int v[5], int menu) {
    static FILE *f; static int etat, avant[6], images, numero; static uint64_t debut, derniere, seconde, vidage, pire;
    uint64_t t = sceKernelGetProcessTime(), d; int i, x[6]; char nom[64];
    if(etat < 0) return;
    if(etat == 0) {
        FILE *o = fopen("/data/mcps4/enregistrer", "r");
        etat = -1; if(o == NULL) return;
        fclose(o);
        for(i = 1; i < 1000; i++) { snprintf(nom, sizeof(nom), "/data/mcps4/partie_%d.txt", i); if((o = fopen(nom, "r")) == NULL) break; fclose(o); }
        if((f = fopen(nom, "w")) == NULL) return;
        printf("manette: partie enregistree dans %s\n", nom);
        etat = 1; debut = derniere = seconde = vidage = t; avant[0] = -1;
    }
    if(gfxNumero() != numero) { numero = gfxNumero(); d = t - derniere; derniere = t; images++; if(d > pire) pire = d; }      /* le jeu lit la manette plusieurs fois par image */
    x[0] = branchee ? v[0] : 0; for(i = 1; i < 5; i++) x[i] = branchee ? v[i] & ~3 : 128;      /* un stick au repos tremble */
    x[5] = menu;
    if(memcmp(x, avant, sizeof(x)) != 0) { fprintf(f, "M %u %d %d %d %d %d %d\n", (unsigned)((t - debut) / 1000), x[0], x[1], x[2], x[3], x[4], x[5]); memcpy(avant, x, sizeof(x)); }
    if(t - seconde >= 1000000 && images > 0) { fprintf(f, "S %u %d %.1f %.1f %d\n", (unsigned)((t - debut) / 1000), images, (t - seconde) / 1e3 / images, pire / 1e3, x[5]); seconde = t; images = 0; pire = 0; }
    if(t - vidage >= 5000000) { fflush(f); vidage = t; }
}
#endif
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_Manette_nLire(JNIEnv *e, jclass c, jint player, jintArray out) {
    int v[5];
    int ok = player >= 0 && player <= 1 && padLireJoueur(player, v);
#ifndef PUBLIC
    if(player == 0) padPartie(ok, v, shown[0]);
#endif
    if(!ok) return 0;
    (*e)->SetIntArrayRegion(e, out, 0, 5, v);
    return 1;
}

void padPointeurDe(int j, int x, int y, int visible) { px[j & 1] = x; py[j & 1] = y; shown[j & 1] = visible; }
void padPointeur(int x, int y, int visible) { padPointeurDe(0, x, y, visible); }
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_Manette_nPointeur(JNIEnv *e, jclass c, jint j, jint x, jint y, jboolean on) {
    px[j & 1] = x; py[j & 1] = y; shown[j & 1] = on;
}
int padMenu(void) { return shown[0]; }

/* Rectangles du clavier à l'écran, envoyés par paquets. */
typedef struct { GfxState s; float m[16]; GfxVertex v[1024]; int n; } Lot;
static void vider(Lot *l) { if(l->n) gfxDraw(&l->s, GFX_QUADS, l->v, l->n, l->m); l->n = 0; }
static void rectangle(void *ctx, int x, int y, int w, int h, unsigned int rgb) {
    Lot *l = ctx;
    int i;
    if(l->n == 1024) vider(l);
    for(i = 0; i < 4; i++) {
        GfxVertex *q = &l->v[l->n++];
        memset(q, 0, sizeof(*q));
        q->x = x + (i == 1 || i == 2 ? w : 0); q->y = y + (i > 1 ? h : 0);
        q->c[0] = rgb >> 16; q->c[1] = rgb >> 8; q->c[2] = rgb; q->c[3] = 255;
    }
}

/* Flèche blanche bordée de noir, par-dessus l'image terminée, dans la zone de ce joueur (x0 : son bord gauche). */
#include "roue.h"
/* Une ligne pour le joueur 1, en bas de son écran ; NULL : plus rien. Le texte doit rester en place. */
static const char *message;
void padMessage(const char *t) { message = t; }
static void ligne(int x0, int width, int height, const float *m) {
    static Lot lot; int n = 0, e = width / 640, l; const char *p;
    for(p = message; *p; p++) n += (*p & 0xC0) != 0x80;
    if(e < 1) e = 1;
    if(n * 6 * (e + 1) < width - 40) e++;
    l = n * 6 * e;
    gfxDefaults(&lot.s); lot.s.vp[0] = x0; lot.s.vp[1] = 0; lot.s.vp[2] = width; lot.s.vp[3] = height; lot.s.decoupe = 1; memcpy(lot.s.sc, lot.s.vp, sizeof(lot.s.sc));
    memcpy(lot.m, m, sizeof(lot.m));
    rectangle(&lot, width / 2 - l / 2 - 10, height * 3 / 4 - 7 * e, l + 20, 14 * e, 0x202028);
    clavierTexte(rectangle, &lot, width / 2, height * 3 / 4, e, message, 0xFFFFFF); vider(&lot);
}
void padDrawPointer(int joueur, int x0, int width, int height) {
    static const float shape[9][2] = { {0,0},{0,17},{12,12}, {3,12},{6.5f,20},{9.5f,18.7f}, {3,12},{9.5f,18.7f},{6.5f,11} };
    static const float around[5][2] = { {-1.3f,-1.3f},{1.3f,-1.3f},{-1.3f,1.3f},{1.3f,1.3f},{0,0} };
    const float m[16] = { 2.f/width,0,0,0, 0,-2.f/height,0,0, 0,0,1,0, -1,1,0,1 };
    float k = height / 720.f * 1.4f;
    GfxVertex v[45];
    GfxState s;
    int i, j;
    if(message && joueur == 0) ligne(x0, width, height, m);
    if(clavierOuvert(joueur) || roueOuverte(joueur)) {       /* le clavier ou le menu rapide remplace la flèche */
        static Lot lot;
        gfxDefaults(&lot.s);
        lot.s.vp[0] = x0; lot.s.vp[1] = 0; lot.s.vp[2] = width; lot.s.vp[3] = height; lot.s.decoupe = 1; memcpy(lot.s.sc, lot.s.vp, sizeof(lot.s.sc));
        memcpy(lot.m, m, sizeof(m));
        if(clavierOuvert(joueur)) clavierDessiner(joueur, width, height, rectangle, &lot); else roueDessiner(joueur, width, height, rectangle, &lot);
        vider(&lot);
        return;
    }
    if(!shown[joueur]) return;
    memset(v, 0, sizeof(v));
    for(i = 0; i < 5; i++) for(j = 0; j < 9; j++) {
        GfxVertex *q = &v[i * 9 + j];
        q->x = px[joueur] + (shape[j][0] + around[i][0]) * k; q->y = py[joueur] + (shape[j][1] + around[i][1]) * k;
        memset(q->c, i == 4 ? 255 : 0, 3); q->c[3] = 255;
    }
    gfxDefaults(&s);
    s.vp[0] = x0; s.vp[1] = 0; s.vp[2] = width; s.vp[3] = height; s.decoupe = 1; memcpy(s.sc, s.vp, sizeof(s.sc));
    gfxDraw(&s, GFX_TRIANGLES, v, 45, m);
}

/* ---- Joueur à distance : la dernière tranche reste tenue jusqu'à l'ordre suivant,
 * 2 s au plus ; ensuite la manette reprend la main. ---- */
static pthread_mutex_t dverrou = PTHREAD_MUTEX_INITIALIZER;
static Ordre ordre;
static uint64_t depuis;             /* 0 : aucun ordre */
static int faits;                   /* tranches de souris déjà données */

void distantOrdre(const Ordre *o) {
    pthread_mutex_lock(&dverrou);
    ordre = *o; depuis = sceKernelGetProcessTime(); faits = 0;
    pthread_mutex_unlock(&dverrou);
}

/* dx, dy, molette, puis 8 touches. 1 : quelqu'un joue à distance. */
int distantLire(int v[11]) {
    int i, n, ok;
    memset(v, 0, 11 * sizeof(int));
    pthread_mutex_lock(&dverrou);
    ok = depuis != 0 && sceKernelGetProcessTime() - depuis < 2000000;
    if(ok) {
        n = (int)((sceKernelGetProcessTime() - depuis) / 33333) + 1;
        if(n > 6) n = 6;
        v[0] = ordre.dx * n / 6 - ordre.dx * faits / 6;
        v[1] = ordre.dy * n / 6 - ordre.dy * faits / 6;
        if(faits == 0) v[2] = ordre.molette;
        faits = n;
        for(i = 0; i < 8; i++) v[3 + i] = ordre.touches[n - 1][i];
    }
    pthread_mutex_unlock(&dverrou);
    return ok;
}
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_Manette_nDistant(JNIEnv *e, jclass c, jintArray out) {
    jint v[11];
    int ok = distantLire(v);
    if(ok) (*e)->SetIntArrayRegion(e, out, 0, 11, v);
    return ok;
}
