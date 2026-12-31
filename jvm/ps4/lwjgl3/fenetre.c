/* GLFW vu par LWJGL 3 : une fenêtre plein écran, et la manette présentée comme un clavier et une souris.
 * Mêmes commandes que Manette.java (LWJGL 2) ; ici le pointeur part d'en haut à gauche. */
#include <pthread.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lwjgl3.h"
#include "../gfx/gfx.h"
#include "../mesa/mesa.h"
#include "../gl/clavier.h"
#include "../gl/ime.h"
#include "../gl/roue.h"
#include "duo.h"
void roueLangue(int fr);
void imeSimuler(const char *texte); int padLireJoueur(int j, int v[5]); int distantLire(int v[11]); void padPointeurDe(int j, int x, int y, int visible); void padDrawPointer(int joueur, int x, int w, int h);
void l3Taille(int w, int h); uint64_t sceKernelGetProcessTime(void); int sceKernelUsleep(unsigned us);

static uint64_t debut;
DUO      /* tout ce qui suit existe une fois par joueur, voir duo.h */
enum { L3B = 2, R3B = 4, OPTIONS = 8, HAUT = 0x10, DROITE = 0x20, BAS = 0x40, GAUCHE = 0x80, L2 = 0x100, R2 = 0x200, L1 = 0x400, R1 = 0x800,
       TRIANGLE = 0x1000, ROND = 0x2000, CROIX = 0x4000, CARRE = 0x8000, PAVE = 0x100000 };
enum { K_ESPACE = 32, K_ESC = 256, K_TAB = 258, K_F3 = 292, K_F5 = 294, K_MAJ = 340, K_CTRL = 341, NK = 349 };
/* codes de LWJGL 2 (scénarios, joueur à distance) vers GLFW */
static const short depuis2[256] = { [1] = 256, [2] = 49, 50, 51, 52, 53, 54, 55, 56, 57, 48, 45, 61, 259, 258,
    [16] = 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', 91, 93, 257, 341, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 59, 39, 96, 340, 92,
    'Z', 'X', 'C', 'V', 'B', 'N', 'M', 44, 46, 47, 344, 332, 342, 32, 280, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299,
    [87] = 300, 301, [156] = 335, 345, [184] = 346, [199] = 268, 265, 266, [203] = 263, [205] = 262, [207] = 269, 264, 267, 260, 261 };

typedef void (*Taille)(int64_t, int, int); typedef void (*Pos)(int64_t, double, double);
typedef void (*Touche)(int64_t, int, int, int, int); typedef void (*Car)(int64_t, int); typedef void (*CarMods)(int64_t, int, int); typedef void (*Bouton)(int64_t, int, int, int); typedef void (*Focus)(int64_t, int);
static Taille cb_taille, cb_tampon, cb_place; static Pos cb_pos, cb_roue; static Touche cb_touche; static Bouton cb_bouton; static Focus cb_focus, cb_entree;
static void *cb_autres[3]; static Car cb_car; static CarMods cb_car_mods;
static int W = 1280, H = 720, ouverte;

static char touches[NK], avantT[NK], clics[3], avantC[3], tenues[259], bloquees[259];
static int jeu, dernierLoin, accroupi, branchee, bloques, avant, brut[5];
static float x, y; static double vx, vy;       /* pointeur des menus ; position sans bornes en partie */
static JNIEnv *env(void) { JNIEnv *e = NULL; return l3_jvm && (*l3_jvm)->GetEnv(l3_jvm, (void **)&e, 0x00010006) == 0 ? e : NULL; }
static int64_t derniere, croix_suite, molette_suite, chat_demande;
/* Comme Controlify : un appui court ou long sur une même touche, un déplacement qui saute de bouton en bouton, un pointeur qui se pose sur les cases. */
#define LONG 400000
static int64_t appui[24], tenu[24];     /* début de l'appui en cours ; jusqu'à quand un appui bref reste donné au jeu (il ne regarde que 20 fois par seconde) */
static int sc_fini = -1;                 /* -1 : pas encore cherché ; 0 : un parcours d'essai joue */
static int genre_ecran, pas_menu, libre, bougeait, marche; static int64_t genre_quand, pas_suite;
static int combo_a, combo_b; static int64_t combo_debut;       /* une touche, ou deux ensemble (F3 et G) */
static const char *commande;            /* triche choisie dans le menu rapide, à taper quand la discussion s'ouvre */
static int64_t champ_demande; static float champ_x, champ_y;      /* un clic vient de partir : était-ce un champ de texte ? */
static int maison;               /* -Dps4.clavier=maison : toujours notre clavier */
static int mod_tiers;          /* -Dps4.manette.mod=1 : un mod lit la manette, notre émulation se tait */
static float sensibilite = 1, courbe = 2, inverser = 1;
static int course; static float arret;      /* sprint : reste tant qu'on avance */

#define CB(type, var) { void *a = (void *)var; var = (type)f; return a; }
L3(void *, glfwSetWindowSizeCallback)(int64_t w, void *f) CB(Taille, cb_taille)
L3(void *, glfwSetFramebufferSizeCallback)(int64_t w, void *f) CB(Taille, cb_tampon)
L3(void *, glfwSetWindowPosCallback)(int64_t w, void *f) CB(Taille, cb_place)
L3(void *, glfwSetCursorPosCallback)(int64_t w, void *f) CB(Pos, cb_pos)
L3(void *, glfwSetScrollCallback)(int64_t w, void *f) CB(Pos, cb_roue)
L3(void *, glfwSetKeyCallback)(int64_t w, void *f) CB(Touche, cb_touche)
L3(void *, glfwSetMouseButtonCallback)(int64_t w, void *f) CB(Bouton, cb_bouton)
L3(void *, glfwSetWindowFocusCallback)(int64_t w, void *f) CB(Focus, cb_focus)
L3(void *, glfwSetCursorEnterCallback)(int64_t w, void *f) CB(Focus, cb_entree)
L3(void *, glfwSetCharModsCallback)(int64_t w, void *f) CB(CarMods, cb_car_mods)
L3(void *, glfwSetCharCallback)(int64_t w, void *f) CB(Car, cb_car)
L3(void *, glfwSetDropCallback)(int64_t w, void *f) CB(void *, cb_autres[0])
L3(void *, glfwSetErrorCallback)(void *f) { void *a; duoEntrer(); a = cb_autres[1]; cb_autres[1] = f; return a; }      /* premier appel du jeu, avant glfwInit */
L3(void *, glfwSetMonitorCallback)(void *f) CB(void *, cb_autres[2])

/* ---- fenêtre ---- */
typedef struct { int w, h, r, v, b, hz; } Mode;
static Mode mode = { 1280, 720, 8, 8, 8, 60 };
static int64_t ecrans[1] = { 1 };
L3(int, glfwInit)(void) { if(!debut) debut = sceKernelGetProcessTime(); duoEntrer(); return 1; }
static int detruite;
L3(int64_t, glfwCreateWindow)(int w, int h, int64_t titre, int64_t ecran, int64_t partage) {
    if(ouverte) { if(!detruite) return 0; detruite = 0; return 1; }      /* ModernUI ouvre une fenêtre d'essai, la détruit, puis ouvre la vraie : la même sert */
    (void)w; (void)h;       /* toujours tout l'écran : Forge 1.13+ demande d'abord une petite fenêtre de chargement */
    if(duoFenetre()) W = duoLargeur(); else {
#ifdef PS4_MESA
    { JNIEnv *e = env(); jclass c = e ? (*e)->FindClass(e, "java/lang/Runtime") : NULL; extern int mesa_tas_a_venir;
      if(c) { jobject r = (*e)->CallStaticObjectMethod(e, c, (*e)->GetStaticMethodID(e, c, "getRuntime", "()Ljava/lang/Runtime;"));
          mesa_tas_a_venir = (int)(((*e)->CallLongMethod(e, r, (*e)->GetMethodID(e, c, "maxMemory", "()J")) - (*e)->CallLongMethod(e, r, (*e)->GetMethodID(e, c, "totalMemory", "()J"))) >> 20); } }
    if(mesaOuvrir(W, H, gl_trois) != 0) return 0;
#else
    if(glStart(W, H) != 0) { printf("lwjgl3: affichage refuse\n"); return 0; }
#endif
    }
    l3Taille(W, H); mode.w = W; mode.h = H; x = W / 2; y = H / 2; ouverte = 1;
    return 1;
}
L3(void, glfwDestroyWindow)(int64_t w) { if(w == 1) detruite = 1; }
static pthread_t fil_dessin; static int fil_pris;       /* un seul contexte : le fil qui le tient */
L3(int64_t, glfwGetCurrentContext)(void) { return fil_pris && pthread_equal(fil_dessin, pthread_self()); }
#ifdef PS4_MESA
/* le clavier à l'écran avec Mesa : un effacement découpé par rectangle */
static void (*gl_sc)(int, int, int, int), (*gl_cc)(float, float, float, float), (*gl_cl)(unsigned int);
static void rectMesa(void *ctx, int px, int py, int w, int h, unsigned int rgb) {
    gl_cc((rgb >> 16 & 255) / 255.f, (rgb >> 8 & 255) / 255.f, (rgb & 255) / 255.f, 1);
    gl_sc(px, H - py - h, w, h); gl_cl(0x4000);
}
static void clavierMesa(void) {
    static void (*geti)(int, int *), (*getf)(int, float *), (*getb)(int, unsigned char *), (*en)(int), (*di)(int), (*fb)(int, int), (*cm)(unsigned char, unsigned char, unsigned char, unsigned char);
    int s[4], f; float c[4]; unsigned char k[4], e;
    if(!geti) { geti = mesaFonction("glGetIntegerv"); getf = mesaFonction("glGetFloatv"); getb = mesaFonction("glGetBooleanv"); gl_cl = mesaFonction("glClear"); gl_sc = mesaFonction("glScissor");
        gl_cc = mesaFonction("glClearColor"); en = mesaFonction("glEnable"); di = mesaFonction("glDisable"); fb = mesaFonction("glBindFramebuffer"); cm = mesaFonction("glColorMask"); }
    geti(0x0C10, s); geti(0x8CA6, &f); getf(0x0C22, c); getb(0x0C23, k); getb(0x0C11, &e);
    fb(0x8CA9, 0); en(0x0C11); cm(1, 1, 1, 1);
    if(clavierOuvert(l3_moi)) clavierDessiner(l3_moi, W, H, rectMesa, NULL); else roueDessiner(l3_moi, W, H, rectMesa, NULL);
    fb(0x8CA9, f); gl_sc(s[0], s[1], s[2], s[3]); gl_cc(c[0], c[1], c[2], c[3]); cm(k[0], k[1], k[2], k[3]); if(!e) di(0x0C11);
}
L3(void, glfwSwapBuffers)(int64_t w) {
    if(clavierOuvert(l3_moi) || roueOuverte(l3_moi)) clavierMesa();
    mesaMontrer((int)x, (int)y, (branchee || dernierLoin) && !jeu && !clavierOuvert(l3_moi), H);
}
#else
L3(void, glfwSwapBuffers)(int64_t w) { if(duoMontrer()) return; padDrawPointer(0, 0, W, H); gfxEnd(); }
#endif
L3(int, glfwWindowShouldClose)(int64_t w) { return 0; }
L3(double, glfwGetTime)(void) { return (sceKernelGetProcessTime() - debut) / 1e6; }
L3(int64_t *, glfwGetMonitors)(int *n) { *n = 1; return ecrans; }
L3(int64_t, glfwGetPrimaryMonitor)(void) { return 1; }
L3(int64_t, glfwGetWindowMonitor)(int64_t w) { return 0; }
L3(void, glfwGetMonitorPos)(int64_t m, int *px, int *py) { if(px) *px = 0; if(py) *py = 0; }
L3(void, glfwGetWindowPos)(int64_t m, int *px, int *py) { if(px) *px = 0; if(py) *py = 0; }
L3(Mode *, glfwGetVideoMode)(int64_t m) { return &mode; }
L3(Mode *, glfwGetVideoModes)(int64_t m, int *n) { *n = 1; return &mode; }
L3(void, glfwGetWindowSize)(int64_t w, int *a, int *b) { if(a) *a = W; if(b) *b = H; }
L3(void, glfwGetFramebufferSize)(int64_t w, int *a, int *b) { if(a) *a = W; if(b) *b = H; }
L3(void, glfwGetWindowContentScale)(int64_t w, float *a, float *b) { if(a) *a = 1; if(b) *b = 1; }
/* Demandées par les fenêtres d'outils des mods (Axiom, Flashback : Dear ImGui). Une réponse vide donnait une image de 0 x 0 et le jeu plantait. */
L3(void, glfwGetMonitorContentScale)(int64_t m, float *a, float *b) { if(a) *a = 1; if(b) *b = 1; }
L3(void, glfwGetMonitorWorkarea)(int64_t m, int *a, int *b, int *c, int *d) { if(a) *a = 0; if(b) *b = 0; if(c) *c = W; if(d) *d = H; }
L3(void, glfwGetMonitorPhysicalSize)(int64_t m, int *a, int *b) { if(a) *a = 960; if(b) *b = 540; }
L3(const char *, glfwGetMonitorName)(int64_t m) { return "PlayStation 4"; }
L3(void, glfwGetWindowFrameSize)(int64_t w, int *a, int *b, int *c, int *d) { if(a) *a = 0; if(b) *b = 0; if(c) *c = 0; if(d) *d = 0; }
L3(float, glfwGetWindowOpacity)(int64_t w) { return 1; }
L3(int64_t, glfwGetTimerFrequency)(void) { return 1000000; }
L3(int64_t, glfwGetTimerValue)(void) { return sceKernelGetProcessTime() - debut; }
/* un seul dessin de pointeur : les autres formes sont acceptées, sans effet */
L3(int64_t, glfwCreateStandardCursor)(int f) { return f; }
L3(int64_t, glfwCreateCursor)(void *i, int a, int b) { return 1; }
L3(void, glfwSetCursor)(int64_t w, int64_t c) { }
L3(void, glfwDestroyCursor)(int64_t c) { }
L3(void, glfwFocusWindow)(int64_t w) { }
L3(void, glfwShowWindow)(int64_t w) { }
L3(int, glfwJoystickPresent)(int j) { return 0; }
L3(int, glfwJoystickIsGamepad)(int j) { return 0; }
L3(int, glfwGetGamepadState)(int j, void *e) { return 0; }
L3(int, glfwRawMouseMotionSupported)(void) { return 0; }
L3(int, glfwGetInputMode)(int64_t w, int q) { return q == 0x33001 ? (jeu ? 0x34003 : 0x34001) : 0; }
L3(int, glfwGetWindowAttrib)(int64_t w, int q) { return q == 0x20001 || q == 0x20004; }
L3(const char *, glfwGetVersionString)(void) { return "3.3.0 PS4"; }
L3(void, glfwGetVersion)(int *a, int *b, int *c) { if(a) *a = 3; if(b) *b = 3; if(c) *c = 0; }
L3(const char *, glfwGetKeyName)(int k, int code) {
    static char nom[96][2];
    if(k <= 32 || k > 96) return NULL;
    nom[k - 32][0] = tolower(k); return nom[k - 32];
}
L3(int, glfwGetKeyScancode)(int k) { return k; }
L3(int, glfwGetKey)(int64_t w, int k) { return k >= 0 && k < NK && touches[k]; }
L3(int, glfwGetMouseButton)(int64_t w, int b) { return b >= 0 && b < 3 && clics[b]; }
L3(void, glfwGetCursorPos)(int64_t w, double *a, double *b) { if(a) *a = jeu ? vx : x; if(b) *b = jeu ? vy : y; }
L3(void, glfwSetCursorPos)(int64_t w, double a, double b) { if(jeu) { vx = a; vy = b; } else { x = a; y = b; } }

/* ---- événements ---- */
static int mods(void) { return (touches[K_MAJ] ? 1 : 0) | (touches[K_CTRL] ? 2 : 0); }
/* Un changement de mode survient au milieu d'un changement d'écran : comme le vrai GLFW, on n'appelle alors pas le jeu, les événements
 * attendent le prochain glfwPollEvents (sinon un mod trouve un écran à moitié ouvert et le jeu s'arrête). */
static struct { char quoi, on; short k; } plus_tard[NK + 8];
static int n_tard, differer;
static void tard(int quoi, int k, int on) { if(n_tard < NK + 8) { plus_tard[n_tard].quoi = quoi; plus_tard[n_tard].k = k; plus_tard[n_tard++].on = on; } }
static void touche(int k, int on) { if(differer) tard(0, k, on); else if(cb_touche) cb_touche(1, k, k, on, mods()); }
static void bouton(int b, int on) { if(differer) tard(1, b, on); else if(cb_bouton) cb_bouton(1, b, on, mods()); }
static void bouger(void) { if(differer) tard(2, 0, 0); else if(cb_pos) { if(jeu) cb_pos(1, vx, vy); else cb_pos(1, x, y); } }
static void rattraper(void) {
    int i;
    for(i = 0; i < n_tard; i++) { int k = plus_tard[i].k, on = plus_tard[i].on; if(plus_tard[i].quoi == 0) touche(k, on); else if(plus_tard[i].quoi == 1) bouton(k, on); else bouger(); }
    n_tard = 0;
}
static void roue(double n) { if(cb_roue) cb_roue(1, 0, n); }

static void saisieFinie(void);
/* 0x34003 : curseur capturé, on joue */
L3(void, glfwSetInputMode)(int64_t w, int q, int v) {
    int i, g = v == 0x34003;
    if(q != 0x33001 || g == jeu) return;
    differer = 1;
    /* tout est relâché ; les boutons encore enfoncés ne comptent pas dans l'autre mode */
    for(i = 0; i < NK; i++) if(touches[i]) { touches[i] = 0; touche(i, 0); }
    for(i = 0; i < 3; i++) if(clics[i]) { clics[i] = 0; bouton(i, 0); }
    if(g) { vx = x; vy = y; } else { x = W / 2; y = H / 2; }
    memcpy(bloquees, tenues, sizeof(tenues));
    jeu = g; bloques |= brut[0]; avant = 0; libre = 0; genre_quand = 0; pas_menu = 0; bougeait = 0; marche = 0; memset(tenu, 0, sizeof(tenu));      /* accroupi et sprint survivent à un tour dans l'inventaire */
    roueOuvrir(l3_moi, 0); combo_a = combo_b = 0;
    if(g) { clavierOuvrir(l3_moi, 0); chat_demande = 0; commande = NULL; }
    saisieFinie();
    if(!g) bouger();
    differer = 0;
}

static float axe(int v) {               /* -1 à 1, sans la zone de repos */
    float f = (v - 127.5f) / 127.5f, a = fabsf(f);
    if(a < .2f) return 0;
    a = (a - .2f) / .75f; if(a > 1) a = 1;
    return f < 0 ? -a : a;
}
/* Stick du regard, réglages de Controlify : zone de repos ronde de 12 %, carré de la course, 200 degrés par seconde au bout (sensibilité du jeu à 50 %). */
#define REPOS .12f
static void regard(int vh, int vv, float *rx, float *ry) {
    float a = (vh - 127.5f) / 127.5f, b = (vv - 127.5f) / 127.5f, n = sqrtf(a * a + b * b), m;
    *rx = *ry = 0;
    if(n < REPOS) return;
    m = (n - REPOS) / (.97f - REPOS); if(m > 1) m = 1;
    m = powf(m, courbe);
    *rx = a / n * m; *ry = b / n * m;
}
static void borner(void) { if(x < 0) x = 0; if(x > W - 1) x = W - 1; if(y < 0) y = 0; if(y > H - 1) y = H - 1; }
/* Marche : huit directions d'après l'angle du stick, comme les touches le permettent ; il faut 35 % pour partir, 25 % pour s'arrêter. */
static void marcher(int vx_, int vy_) {
    float gx = (vx_ - 127.5f) / 127.5f, gy = (vy_ - 127.5f) / 127.5f, n = sqrtf(gx * gx + gy * gy);
    marche = n > (marche ? .25f : .35f);
    if(!marche) return;
    gx /= n; gy /= n;
    touches['W'] = gy < -.3827f; touches['S'] = gy > .3827f; touches['A'] = gx < -.3827f; touches['D'] = gx > .3827f;
}
static int rang(int bouton) { return __builtin_ctz(bouton); }
static int court(int b, int perdus, int k, int64_t t) { return perdus & k && t - appui[rang(k)] < LONG; }        /* relâchée avant le délai */
static int longue(int b, int k, int64_t t) { return b & k && t - appui[rang(k)] >= LONG; }
static void combo(int a, int b, int64_t t) { combo_a = a; combo_b = b; combo_debut = t; }
static void enJeu(int b, int neufs, int perdus, float rx, float ry, float dt, int64_t t) {
    int i, d;
    for(i = 0; i < 24; i++) if(neufs >> i & 1) { appui[i] = t; tenu[i] = t + 70000; }
    d = b; for(i = 0; i < 24; i++) if(t < tenu[i]) d |= 1 << i;          /* un appui bref dure au moins un tour du jeu */
    if(roueOuverte(l3_moi)) {
        RoueChoix c;
        marcher(brut[1], brut[2]);
        if(roueLire(l3_moi, b, brut + 3, marche ? (int[2]){ 128, 128 } : brut + 1, &c)) {
            if(c.genre == ROUE_COMMANDE) { commande = c.commande; combo(47, 0, t); }
            else if(c.genre == ROUE_F3) combo(K_F3, c.code3, t);
            else if(c.genre == ROUE_DEUX) combo(c.avec, c.code3, t);
            else { combo(c.code3, 0, t); if(c.code3 == 47 || c.code3 == 'T') chat_demande = t; }
        }
        touches[K_MAJ] = accroupi; touches[K_CTRL] = course; bloques |= b & ~DROITE;
        if(!roueOuverte(l3_moi)) bloques |= b;
        return;
    }
    marcher(brut[1], brut[2]);
    if(neufs & DROITE) { roueOuvrir(l3_moi, 1); return; }
    touches[K_ESPACE] = (d & CROIX) != 0; touches['E'] = (d & TRIANGLE) != 0; touches['F'] = (d & CARRE) != 0;
    touches[K_ESC] = (b & OPTIONS) != 0;
    if(neufs & L3B) { course = !course; if(course) accroupi = 0; arret = 0; }
    if(marche) arret = 0; else if((arret += dt) > .5f) course = 0;
    if(neufs & R3B) { accroupi = !accroupi; course = 0; }
    if(perdus & R3B && t - appui[rang(R3B)] >= LONG) accroupi = 0;       /* maintenu : le temps de l'appui seulement */
    /* pavé : changer de vue ; maintenu : la liste des joueurs */
    if(court(b, perdus, PAVE, t)) combo(K_F5, 0, t);
    touches[K_TAB] = longue(b, PAVE, t);
    if(neufs & HAUT) { combo('T', 0, t); chat_demande = t; }
    /* croix bas : jeter un objet ; maintenue : toute la pile */
    touches['Q'] = (d & BAS) != 0 && (t < tenu[rang(BAS)] || (longue(b, BAS, t) && t - appui[rang(BAS)] < LONG + 70000));
    touches[K_MAJ] = accroupi; touches[K_CTRL] = longue(b, BAS, t) || longue(b, GAUCHE, t) || (course && !(d & (BAS | GAUCHE)));       /* Ctrl+Q : la pile ; Ctrl+clic : le bloc et son contenu */
    clics[0] = (d & R2) != 0; clics[1] = (d & L2) != 0;
    clics[2] = (d & GAUCHE) != 0 && (t < tenu[rang(GAUCHE)] || (longue(b, GAUCHE, t) && t - appui[rang(GAUCHE)] < LONG + 70000));
    if(neufs & R1) roue(-1);
    if(neufs & L1) roue(1);
    /* 1333 pixels font 200 degrés */
    if(rx != 0 || ry != 0) { vx += rx * sensibilite * 1333 * dt; vy += ry * inverser * sensibilite * 1200 * dt; bouger(); }
}
/* Champs.java : sens 0 à 3, la cible voisine ; 4, celle où se poser ; 5, le genre de l'écran */
static int viser(int sens) {
    static jclass c; static jmethodID voisin, aimant, genre; static int absent;
    JNIEnv *e = env(); jintArray r = NULL; jint v[2];
    if(!e || absent) return 0;
    if(!c) {
        jclass l = (*e)->FindClass(e, "org/lwjgl/glfw/Champs");
        if(l && (voisin = (*e)->GetStaticMethodID(e, l, "voisin", "(DDIII)[I")) && (aimant = (*e)->GetStaticMethodID(e, l, "aimant", "(DDII)[I")) && (genre = (*e)->GetStaticMethodID(e, l, "genreEcran", "()I"))) c = (*e)->NewGlobalRef(e, l);
        else { (*e)->ExceptionClear(e); absent = 1; printf("manette: Champs sans cibles\n"); return 0; }
    }
    if(sens == 5) { v[0] = (*e)->CallStaticIntMethod(e, c, genre); if((*e)->ExceptionCheck(e)) { (*e)->ExceptionClear(e); return 0; } return v[0]; }
    r = sens == 4 ? (*e)->CallStaticObjectMethod(e, c, aimant, (jdouble)x, (jdouble)y, (jint)W, (jint)H) : (*e)->CallStaticObjectMethod(e, c, voisin, (jdouble)x, (jdouble)y, (jint)W, (jint)H, (jint)sens);
    if((*e)->ExceptionCheck(e)) { (*e)->ExceptionClear(e); return 0; }
#ifndef PUBLIC
    if(sc_fini == 0) { int q[2] = { -1, -1 }; if(r) (*e)->GetIntArrayRegion(e, r, 0, 2, q); printf("viser: sens %d, de %d %d vers %d %d, ecran %d\n", sens, (int)x, (int)y, q[0], q[1], genre_ecran); }
#endif
    if(!r) return 0;
    (*e)->GetIntArrayRegion(e, r, 0, 2, v); (*e)->DeleteLocalRef(e, r);
    x = v[0]; y = v[1];
    return 1;
}
static void enMenu(int b, int neufs, float ry, float dt, int64_t t) {
    float ax = x, ay = y, gx, gy, n;
    int64_t ms = t / 1000;
    int c = b & (HAUT | BAS | GAUCHE | DROITE), sens, s;
    gx = (brut[1] - 127.5f) / 127.5f; gy = (brut[2] - 127.5f) / 127.5f; n = sqrtf(gx * gx + gy * gy);
    if((c || n > REPOS) && t - genre_quand > 500000) { genre_ecran = viser(5); genre_quand = t; }
    if(neufs & L3B) libre = !libre;                     /* le pointeur libre, si un écran ne se laisse pas parcourir */
    if(genre_ecran == 1 && !libre && !(b & CROIX)) {    /* des boutons : le stick va de l'un à l'autre, comme la croix */
        s = n < (pas_menu ? .4f : .55f) ? 0 : fabsf(gy) >= fabsf(gx) ? (gy < 0 ? 1 : 2) : (gx < 0 ? 3 : 4);
        if(s && (s != pas_menu || ms >= pas_suite)) { pas_suite = ms + (s != pas_menu ? 320 : 120); viser(s - 1); }
        pas_menu = s;
    } else {
        if(n > REPOS) {
            float m = (n - REPOS) / (.97f - REPOS); if(m > 1) m = 1;
            m = m * m * W * .8f * dt / n; x += gx * m; y += gy * m; bougeait = 1;
        } else if(bougeait) { bougeait = 0; if(!libre && !(b & (CROIX | CARRE))) viser(4); }
    }
    if(neufs & c) croix_suite = ms + 320;
    if(c && ((neufs & c) || ms >= croix_suite)) {
        int e = W / 320 < H / 240 ? W / 320 : H / 240, pas = 18 * (e < 1 ? 1 : e);
        if(!(neufs & c)) croix_suite = ms + 110;
        if(!viser(c & HAUT ? 0 : c & BAS ? 1 : c & GAUCHE ? 2 : 3) && genre_ecran != 1) {       /* rien à viser : d'une case à la fois */
            if(c & HAUT) y -= pas;
            if(c & BAS) y += pas;
            if(c & GAUCHE) x -= pas;
            if(c & DROITE) x += pas;
        }
    }
    borner();
    if((int)x != (int)ax || (int)y != (int)ay) bouger();
    clics[0] = (b & (CROIX | TRIANGLE)) != 0; clics[1] = (b & CARRE) != 0;
    if(neufs & CROIX) { champ_demande = derniere + 120000; champ_x = x; champ_y = y; }
    touches[K_MAJ] = (b & TRIANGLE) != 0;               /* range un objet d'un coup */
    touches[K_ESC] = (b & (ROND | OPTIONS)) != 0;
    if(genre_ecran == 2) { touches['F'] = (b & R3B) != 0; }     /* l'objet visé, dans l'autre main */
    else if(neufs & (L1 | R1)) { combo(neufs & L1 ? -K_TAB : K_TAB, 0, t); }      /* onglet voisin */
    sens = ry < -.3f || (genre_ecran == 2 && b & L1) ? 1 : ry > .3f || (genre_ecran == 2 && b & R1) ? -1 : 0;
    if(sens && ms >= molette_suite) { molette_suite = ms + 90; roue(sens); }
    if(neufs & (L2 | R2)) for(s = 0; s < 5; s++) roue(neufs & L2 ? 1 : -1);       /* une page */
}
/* La touche demandée, puis la seconde pendant qu'elle est tenue : assez longtemps pour que le jeu les voie ensemble. */
static void comboTenir(int64_t t) {
    int64_t d = t - combo_debut;
    if(!combo_a) return;
    if(abs(combo_a) == K_TAB) { touches[K_CTRL] = 1; if(combo_a < 0) touches[K_MAJ] = 1; touches[K_TAB] = d >= 30000 && d < 90000; if(d >= 110000) combo_a = 0; return; }
    if(d >= (combo_b ? 240000 : 80000)) { combo_a = combo_b = 0; return; }
    touches[combo_a] = 1;
    if(combo_b && d >= 60000 && d < 180000) touches[combo_b] = 1;
}
static void aDistance(const int d[11]) {
    int i, k;
    memset(tenues, 0, sizeof(tenues));
    for(i = 3; i < 11; i++) if(d[i] > 0 && d[i] < 259) tenues[d[i]] = 1;
    for(k = 1; k < 259; k++) {
        bloquees[k] &= tenues[k];
        if(tenues[k] && !bloquees[k]) { if(k >= 256) clics[k - 256] = 1; else if(depuis2[k]) touches[depuis2[k]] = 1; }
    }
    if(d[0] || d[1]) { if(jeu) { vx += d[0]; vy += d[1]; } else { x += d[0]; y += d[1]; borner(); } bouger(); }
    if(d[2]) roue(d[2] / 120.);
}

#ifndef PUBLIC
void padPartie(int branchee, const int v[5], int menu);
#endif
/* ---- scénario d'essai : -Dps4.manette=FICHIER, même langue que Manette.java ---- */
static char *scenario; static int sc_images, sc_touche; static int64_t sc_debut = -1;
/* propriété Java, vide si absente */
static void propriete(const char *nom, char *v, int n) {
    JNIEnv *e = NULL; jclass c; jstring s, k; const char *f;
    v[0] = 0;
    if(!l3_jvm || (*l3_jvm)->GetEnv(l3_jvm, (void **)&e, 0x00010006) != 0 || !(c = (*e)->FindClass(e, "java/lang/System"))) return;
    k = (*e)->NewStringUTF(e, nom);
    s = (*e)->CallStaticObjectMethod(e, c, (*e)->GetStaticMethodID(e, c, "getProperty", "(Ljava/lang/String;)Ljava/lang/String;"), k);
    if(s == NULL || (f = (*e)->GetStringUTFChars(e, s, NULL)) == NULL) return;
    snprintf(v, n, "%s", f);
    (*e)->ReleaseStringUTFChars(e, s, f);
}
static void ouvrirScenario(void) {
    char f[512]; FILE *h;
    sc_fini = 1;
    propriete("ps4.manette.mod", f, sizeof(f)); mod_tiers = atoi(f) == 1;
    propriete("ps4.manette.sensibilite", f, sizeof(f)); if(atoi(f) > 0) sensibilite = atoi(f) / 100.f;
    propriete("ps4.manette.courbe", f, sizeof(f)); if(atof(f) >= 1) courbe = atof(f);
    propriete("ps4.manette.inverser", f, sizeof(f)); if(atoi(f) == 1) inverser = -1;
    propriete("ps4.langue", f, sizeof(f)); roueLangue(strncmp(f, "fr", 2) == 0);
    propriete("user.dir", f, sizeof(f)); roueDossier(f);
    propriete("ps4.clavier", f, sizeof(f)); maison = strcmp(f, "maison") == 0;
    propriete("ps4.clavier.essai", f, sizeof(f)); imeSimuler(f);
    propriete(l3_moi ? "ps4.manette2" : "ps4.manette", f, sizeof(f));
    if(!f[0]) return;
    if((h = fopen(f, "r")) != NULL) {
        scenario = calloc(1, 65536);
        if(scenario && fread(scenario, 1, 65535, h) > 0) sc_fini = 0;
        fclose(h);
    } else printf("manette: scenario illisible\n");
}
static int code(char *m) {
    static const struct { const char *n; int b; } t[] = { {"l3",2},{"r3",4},{"options",8},{"haut",16},{"droite",32},{"bas",64},{"gauche",128},{"l2",256},{"r2",512},
        {"l1",1024},{"r1",2048},{"triangle",4096},{"rond",8192},{"croix",16384},{"carre",32768},{"pave",0x100000} };
    int c = 0, i; char *p, *s;
    for(p = strtok_r(m, "+", &s); p; p = strtok_r(NULL, "+", &s)) for(i = 0; i < 16; i++) if(strcmp(p, t[i].n) == 0) c |= t[i].b;
    return c;
}
static int stick(int v) { v = 128 + v * 128 / 100; return v < 0 ? 0 : v > 255 ? 255 : v; }
/* « rejouer FICHIER » : une partie enregistrée par padPartie (pad_jni.c), à partir de l'entrée dans le monde. 1 : finie. */
static int rejouer(const char *f, int64_t t) {
    static int (*e)[6], n = -1, i;
    if(n < 0) {
        FILE *h = fopen(f, "r"); char l[128]; int v[7], place = 0, t0 = -1;
        n = 0; if(h == NULL) { printf("manette: partie illisible\n"); return 1; }
        while(fgets(l, sizeof(l), h)) {
            if(sscanf(l, "M %d %d %d %d %d %d %d", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) != 7 || (t0 < 0 && v[6])) continue;      /* d'abord les menus d'avant la partie */
            if(n == place) { void *q = realloc(e, (place += 4096) * sizeof(*e)); if(q == NULL) break; e = q; }
            if(t0 < 0) t0 = v[0];
            v[0] -= t0; memcpy(e[n++], v, sizeof(*e));
        }
        fclose(h); printf("manette: partie de %d s rejouee\n", n ? e[n - 1][0] / 1000 : 0);
    }
    while(i + 1 < n && e[i + 1][0] <= t) i++;
    if(i + 1 >= n) return 1;
    memcpy(brut, e[i] + 1, 5 * sizeof(int));
    return 0;
}
/* « ecouter FICHIER » : attend un ordre d'un joueur qui regarde l'écran (tests/joueur). Première ligne : N numéro ; ensuite des pas du scénario.
 * Rend le texte à jouer, qui se termine par le même « ecouter ». */
static char *ecouter(const char *f, int64_t ms) {
    static char texte[2][4096], fichier[96]; static int numero = -1, tour, annonce = -1; static int64_t lu;
    char *t = texte[tour ^ 1]; FILE *h; int n, v;
    if(annonce != numero) { annonce = numero; printf("manette: attend %d, %s\n", numero, jeu ? "jeu" : "menu"); fflush(stdout); }
    if(ms - lu < 300) return NULL;
    lu = ms;
    if((h = fopen(f, "r")) == NULL) return NULL;
    n = fread(t, 1, 3900, h); fclose(h); t[n] = 0;
    if(sscanf(t, "N %d", &v) != 1 || v == numero) return NULL;
    snprintf(fichier, sizeof(fichier), "%s", f); numero = v; t[0] = '#';
    snprintf(t + n, 4096 - n, "\necouter %s\n", fichier); tour ^= 1;
    return t;
}
static int lireScenario(int64_t ms) {
    static char *ou;
    brut[0] = 0; brut[1] = brut[2] = brut[3] = brut[4] = 128;
    sc_images++; sc_touche = 0;
    if(!ou) ou = scenario;
    while(*ou) {
        char l[128], m[32] = "", a[64] = "", b[32] = "", c[32] = "";
        int n = strcspn(ou, "\n"), fini = 1; int64_t t;
        snprintf(l, sizeof(l), "%.*s", n < 127 ? n : 127, ou);
        if(sscanf(l, "%31s %63s %31s %31s", m, a, b, c) >= 1 && m[0] != '#') {
            if(sc_debut < 0) sc_debut = ms;
            t = ms - sc_debut;
            if(strcmp(m, "attendre") == 0) fini = strcmp(a, "jeu") == 0 ? jeu : strcmp(a, "menu") == 0 ? !jeu && sc_images > 30 : t >= atoi(a);
            else if(strcmp(m, "viser") == 0) { x = atoi(a); y = atoi(b); bouger(); }
            else if(strcmp(m, "fin") == 0) { sc_fini = 1; return 1; }
            else if(strcmp(m, "dire") == 0) printf("manette: %s, image %d\n", a, sc_images);
            else if(strcmp(m, "ecouter") == 0) { char *q = ecouter(a, ms); if(q) { ou = q; sc_debut = -1; } return 1; }
            else if(strcmp(m, "ensemble") == 0) {       /* deux sticks et des boutons : ensemble GX GY DX DY BOUTONS|- MS */
                int g[4] = { 0 }, d = 0; char q[32] = "-";
                sscanf(l, "%*s %d %d %d %d %31s %d", g, g + 1, g + 2, g + 3, q, &d); fini = t >= d;
                if(!fini) { int i; for(i = 0; i < 4; i++) brut[i + 1] = stick(g[i]); if(q[0] != '-') brut[0] = code(q); }
            }
            else if(strcmp(m, "rejouer") == 0) fini = rejouer(a, t);
            else if(strcmp(m, "clavier") == 0) { fini = t >= 200; if(t < 100) sc_touche = depuis2[atoi(a) & 255]; }
            else if(strcmp(m, "appui") == 0) { int d = *b ? atoi(b) : 120; if(t < d) brut[0] = code(a); fini = t >= d + 120; }
            else { int i = strcmp(m, "gauche") == 0 ? 1 : 3; fini = t >= atoi(c); if(!fini) { brut[i] = stick(atoi(a)); brut[i + 1] = stick(atoi(b)); } }
        }
        if(!fini) break;
        ou += n + (ou[n] == '\n'); sc_debut = -1;
    }
    return 1;
}

/* ---- clavier de la PS4 : Champs.java dit où le jeu attend du texte, ime.c le demande ---- */
static int ime, ime_chat, ime_remplace;
static int attente[2 * IME_MAX + 8], att_n, att_i, att_efface;      /* caractères à donner au jeu, et ce qu'il faut effacer avant */

/* n = 0 : l'écran ouvert vient-il d'être un panneau ou un livre ? Sinon le texte du champ en (px, py) : longueur, ou -1 */
static int champs(int n, double px, double py, uint16_t *t) {
    static jclass c; static jmethodID feuille, sous; static int absent;
    JNIEnv *e = env(); jstring s; int r;
    if(!e || absent) return n ? -1 : 0;
    if(!c) {
        jclass l = (*e)->FindClass(e, "org/lwjgl/glfw/Champs");
        if(l && (feuille = (*e)->GetStaticMethodID(e, l, "feuille", "()Z")) && (sous = (*e)->GetStaticMethodID(e, l, "sous", "(DDII)Ljava/lang/String;"))) c = (*e)->NewGlobalRef(e, l);
        else { (*e)->ExceptionClear(e); absent = 1; printf("clavier: Champs absent\n"); return n ? -1 : 0; }
    }
    if(!n) { r = (*e)->CallStaticBooleanMethod(e, c, feuille); if((*e)->ExceptionCheck(e)) { (*e)->ExceptionClear(e); r = 0; } return r; }
    s = (*e)->CallStaticObjectMethod(e, c, sous, px, py, (jint)W, (jint)H);
    if((*e)->ExceptionCheck(e)) { (*e)->ExceptionClear(e); return -1; }
    if(!s) return -1;
    r = (*e)->GetStringLength(e, s); if(r > IME_MAX) r = IME_MAX;
    (*e)->GetStringRegion(e, s, 0, r, t); t[r] = 0; (*e)->DeleteLocalRef(e, s);
    return r;
}
/* n : longueur du texte à remplacer, -1 pour écrire à la suite ; refusé, c'est notre clavier qui s'ouvre */
static void ecrire(const uint16_t *t, int n, int options) {
    if(!maison && imeOuvrir(l3_moi, n > 0 ? t : NULL, options & IME_ENVOYER ? 256 : 0, options) == 0) { ime = 1; ime_chat = options & IME_ENVOYER; ime_remplace = n; bloques |= brut[0]; }
    else clavierOuvrir(l3_moi, 1);
}
static void demander(double px, double py, int options, int toujours) {
    uint16_t t[IME_MAX + 1]; int n = champs(1, px, py, t);
    if(n >= 0 || toujours) ecrire(t, n, options);
}
static void lireIme(void) {
    const uint16_t *t; int q = imeEtat(l3_moi, &t), i;
    if(q == IME_OUVERT) return;
    ime = 0; bloques = -1;
    if(q != IME_VALIDE) return;
    att_n = att_i = 0; att_efface = ime_remplace > 0 ? ime_remplace + 1 : 0;
    for(i = 0; i < IME_MAX && t[i]; i++) {
        int c = t[i];
        if(c >= 0xD800 && c < 0xDC00 && t[i + 1] >= 0xDC00 && t[i + 1] < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (t[++i] - 0xDC00);
        if(c != 13) attente[att_n++] = c;
    }
    if(ime_chat) attente[att_n++] = 10;
}
static void saisieFinie(void) { champ_demande = 0; att_n = att_i = att_efface = 0; }
static void taper(int k) { if(cb_touche) { cb_touche(1, k, k, 1, 0); cb_touche(1, k, k, 0, 0); } }
static void donner(void) {
    int i;
    for(i = 0; i < 40 && (att_efface || att_i < att_n); i++) {
        if(att_efface) { taper(att_efface == ime_remplace + 1 ? 269 : 259); att_efface--; continue; }      /* Fin, puis tout effacer */
        int c = attente[att_i++];
        if(c == 10) taper(257);
        else if(cb_car_mods) cb_car_mods(1, c, 0);
        else if(cb_car) cb_car(1, c);
    }
}

/* boutons vers le clavier à l'écran, ses frappes vers le jeu */
static void saisir(unsigned int b) {
    ClavierFrappe f[CLAVIER_MAX];
    int i, n = clavierLire(l3_moi, b, f);
    for(i = 0; i < n; i++) {
        int k = f[i].code3, c = f[i].car, m = c >= 'A' && c <= 'Z' ? 1 : 0;
        if(k && cb_touche) cb_touche(1, k, k, 1, m);
        if(c >= 32) { if(cb_car_mods) cb_car_mods(1, c, m); else if(cb_car) cb_car(1, c); }
        if(k && cb_touche) cb_touche(1, k, k, 0, m);
    }
    if(!clavierOuvert(l3_moi)) bloques |= brut[0];       /* ce qui est tenu en fermant ne compte pas */
}

L3(void, glfwPollEvents)(void) {
    int64_t t = sceKernelGetProcessTime();
    float dt = derniere ? (t - derniere) / 1e6f : 0;
    int d[11], ok, loin, b, neufs, perdus, i, m = jeu;
    if(ouverte && duoLargeur() != W) {       /* l'autre joueur arrive ou s'en va */
        W = duoLargeur(); l3Taille(W, H); mode.w = W; x = W / 2; y = H / 2;
        if(cb_taille) cb_taille(1, W, H);
        if(cb_tampon) cb_tampon(1, W, H);
    }
    rattraper();
    if(sc_fini < 0) ouvrirScenario();
    if(dt > .2f) dt = .2f;
    derniere = t;
    ok = sc_fini == 0 ? lireScenario(t / 1000) : padLireJoueur(l3_moi, brut);
#ifndef PUBLIC
    if(sc_fini != 0 && !l3_moi) padPartie(ok, brut, !jeu);
#endif
    if(ok != branchee) { branchee = ok; printf("manette: %s\n", ok ? "branchee" : "debranchee"); }
    loin = sc_fini != 0 && !l3_moi && distantLire(d);
    dernierLoin = loin; if(loin || mod_tiers) ok = 0;
    if(!ok) { brut[0] = 0; brut[1] = brut[2] = brut[3] = brut[4] = 128; }
    bloques &= brut[0]; b = brut[0] & ~bloques; neufs = b & ~avant; perdus = avant & ~b; avant = b;
    memcpy(avantT, touches, NK); memcpy(avantC, clics, 3); memset(touches, 0, NK); memset(clics, 0, 3);
    if(commande && t - combo_debut > 1500000) commande = NULL;
    if(commande && !jeu) {               /* la discussion est ouverte, « / » déjà écrit : le reste, et envoyer */
        for(att_n = att_i = 0; commande[att_n]; att_n++) attente[att_n] = commande[att_n];
        attente[att_n++] = 10; commande = NULL; champ_demande = 0;
    }
    if(chat_demande && !jeu) { if(t - chat_demande < 1500000) demander(W / 2, H - 12, IME_ENVOYER, 1); chat_demande = 0; saisieFinie(); }
    if(!jeu && ok && !ime && !clavierOuvert(l3_moi) && !att_efface && att_i >= att_n) {
        if(champs(0, 0, 0, NULL)) ecrire(NULL, -1, IME_LIGNES);
        else if(champ_demande && t > champ_demande) { champ_demande = 0; demander(champ_x, champ_y, 0, 0); }
    }
    if(ime) lireIme();
    donner();
    if(jeu) { float rx, ry; regard(brut[3], brut[4], &rx, &ry); enJeu(b, neufs, perdus, rx, ry, dt, t); }
    else if(clavierOuvert(l3_moi)) saisir(brut[0]);
    else if(ime || att_efface || att_i < att_n) bloques |= brut[0];
    else if(neufs & PAVE) demander(x, y, 0, 1);
    else enMenu(b, neufs, axe(brut[4]), dt, t);
    comboTenir(t);
    if(loin) aDistance(d); else memset(tenues, 0, sizeof(tenues));
    if(sc_fini == 0 && sc_touche) touches[sc_touche] = 1;
    /* un rappel peut changer de mode (ouvrir un menu) : tout est alors déjà relâché */
    for(i = 0; i < NK && m == jeu; i++) if(touches[i] != avantT[i]) touche(i, touches[i]);
    for(i = 0; i < 3 && m == jeu; i++) if(clics[i] != avantC[i]) bouton(i, clics[i]);
    padPointeurDe(l3_moi, (int)x, (int)y, ((branchee && !mod_tiers) || loin) && !jeu);
}
L3(void, glfwWaitEventsTimeout)(double s) { if(s > 0) sceKernelUsleep(s > .1 ? 100000 : (unsigned)(s * 1e6)); }
/* sans objet sur une console */
L3(void, glfwDefaultWindowHints)(void) { }
L3(void, glfwWindowHint)(int q, int v) { if(q == 0x22002 && !ouverte) gl_trois = v >= 3; }     /* version d'OpenGL voulue */
L3(void, glfwMakeContextCurrent)(int64_t w) {
    int ici = fil_pris && pthread_equal(fil_dessin, pthread_self());
    if(!ouverte || ici == (w != 0)) return;
#ifdef PS4_MESA
    mesaAttacher(w != 0);
#endif
    fil_dessin = pthread_self(); fil_pris = w != 0;
}
L3(int, glfwGetError)(int64_t *texte) { if(texte) *texte = 0; return 0; }
L3(void, glfwSetWindowIcon)(int64_t w, int n, int64_t images) { }
L3(void, glfwSetWindowMonitor)(int64_t w, int64_t m, int a, int b, int c, int d, int hz) { }
L3(void, glfwSetWindowTitle)(int64_t w, int64_t titre) { }
L3(void, glfwSwapInterval)(int n) { }
L3(void, glfwTerminate)(void) { duoFini(); }
L3(const char *, glfwGetClipboardString)(int64_t w) { return ""; }
L3(void, glfwSetClipboardString)(int64_t w, const char *s) { }
DUO_FIN
