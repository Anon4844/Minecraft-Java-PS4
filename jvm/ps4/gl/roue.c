/* Menu rapide : huit choix par page autour du centre. Maintenir la croix droite, viser avec un stick, relâcher ; ou l'ouvrir d'un appui et valider avec croix. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "jni.h"
#include "roue.h"
uint64_t sceKernelGetProcessTime(void);
enum { HAUT = 0x10, DROITE = 0x20, BAS = 0x40, GAUCHE = 0x80, L1 = 0x400, R1 = 0x800, ROND = 0x2000, CROIX = 0x4000, OPTIONS = 8 };
typedef struct { const char *fr, *en; RoueChoix c; } Entree;
#define PAGES 3
/* codes : LWJGL 2, puis GLFW */
static const Entree entrees[PAGES][8] = { {       /* en haut, puis dans le sens des aiguilles d'une montre */
    { "Commande", "Command", { ROUE_TOUCHE, 53, 47 } }, { "Discussion", "Chat", { ROUE_TOUCHE, 20, 'T' } }, { "Infos F3", "F3 screen", { ROUE_TOUCHE, 61, 292 } }, { "Changer de vue", "Camera", { ROUE_TOUCHE, 63, 294 } },
    { "Capture", "Screenshot", { ROUE_TOUCHE, 60, 291 } }, { "Cacher l'écran", "Hide HUD", { ROUE_TOUCHE, 59, 290 } }, { "Succès", "Advancements", { ROUE_TOUCHE, 38, 'L' } }, { "Spectateur", "Spectator", { ROUE_F3, 49, 'N' } } }, {
    { "Mode créatif", "Creative", { ROUE_COMMANDE, 0, 0, "gamemode creative" } }, { "Mode survie", "Survival", { ROUE_COMMANDE, 0, 0, "gamemode survival" } }, { "Jour", "Day", { ROUE_COMMANDE, 0, 0, "time set day" } }, { "Nuit", "Night", { ROUE_COMMANDE, 0, 0, "time set night" } },
    { "Beau temps", "Clear sky", { ROUE_COMMANDE, 0, 0, "weather clear" } }, { "Pluie", "Rain", { ROUE_COMMANDE, 0, 0, "weather rain" } }, { "Garder ses objets", "Keep inventory", { ROUE_COMMANDE, 0, 0, "gamerule keepInventory true" } }, { "Mode aventure", "Adventure", { ROUE_COMMANDE, 0, 0, "gamemode adventure" } } }, {
    { "Bords des zones", "Chunk borders", { ROUE_F3, 34, 'G' } }, { "Contours", "Hitboxes", { ROUE_F3, 48, 'B' } }, { "Infos des objets", "Item details", { ROUE_F3, 35, 'H' } }, { "Refaire le décor", "Reload chunks", { ROUE_F3, 30, 'A' } },
    { "Refaire les textures", "Reload packs", { ROUE_F3, 20, 'T' } }, { "Vider discussion", "Clear chat", { ROUE_F3, 32, 'D' } }, { "Aide F3", "F3 help", { ROUE_F3, 16, 'Q' } }, { "Courbe d'images", "Frame graph", { ROUE_F3, 3, '2' } } } };
static const char *const titres[PAGES][2] = { { "Raccourcis", "Shortcuts" }, { "Triche", "Cheats" }, { "Outils F3", "F3 tools" } };
typedef struct { int ouverte, page, choix, tenue, vise; unsigned avant; uint64_t debut; } Roue;       /* vise : le stick a choisi depuis l'ouverture */
static Roue roues[2]; static int francais;
/* Pages « Mods » : les touches que les mods ajoutent, lues dans options.txt à chaque ouverture (le jeu les y écrit toutes, avec les changements du joueur).
 * Leur nom vient de ps4_touches.txt, que le launcher tire des mods ; sinon, de leur identifiant. Sans elles, impossible de choisir son premier Pokémon à la manette. */
#define MODS_MAX 96
typedef struct { char nom[72], court[72], mod[32]; RoueChoix c; } Touche;
static Touche mods[MODS_MAX]; static int nmods; static char dossier[512];
void roueDossier(const char *d) { snprintf(dossier, sizeof(dossier), "%s", d ? d : ""); }
static int pagesMods(void) { return (nmods + 7) / 8; }
static int pages(void) { return PAGES + pagesMods(); }
/* page affichée -> page fixe (>= 0), ou page de mods (-1 - n) : Raccourcis, Mods..., Triche, Outils */
static int genrePage(int p) { int m = pagesMods(); return p == 0 ? 0 : p <= m ? -p : p - m; }
static int codeGlfw(const char *n) {
    static const struct { const char *n; short c; } t[] = { { "space", 32 }, { "apostrophe", 39 }, { "comma", 44 }, { "minus", 45 }, { "period", 46 }, { "slash", 47 }, { "semicolon", 59 }, { "equal", 61 }, { "left.bracket", 91 },
        { "backslash", 92 }, { "right.bracket", 93 }, { "grave.accent", 96 }, { "world.1", 161 }, { "world.2", 162 }, { "escape", 256 }, { "enter", 257 }, { "tab", 258 }, { "backspace", 259 }, { "insert", 260 }, { "delete", 261 },
        { "right", 262 }, { "left", 263 }, { "down", 264 }, { "up", 265 }, { "page.up", 266 }, { "page.down", 267 }, { "home", 268 }, { "end", 269 }, { "caps.lock", 280 }, { "scroll.lock", 281 }, { "num.lock", 282 },
        { "print.screen", 283 }, { "pause", 284 }, { "keypad.decimal", 330 }, { "keypad.divide", 331 }, { "keypad.multiply", 332 }, { "keypad.subtract", 333 }, { "keypad.add", 334 }, { "keypad.enter", 335 }, { "keypad.equal", 336 },
        { "left.shift", 340 }, { "left.control", 341 }, { "left.alt", 342 }, { "left.win", 343 }, { "right.shift", 344 }, { "right.control", 345 }, { "right.alt", 346 }, { "right.win", 347 }, { "menu", 348 } };
    size_t i;
    if(n[0] && !n[1]) return n[0] >= 'a' && n[0] <= 'z' ? n[0] - 32 : n[0] >= '0' && n[0] <= '9' ? n[0] : 0;
    if(n[0] == 'f' && n[1] >= '1' && n[1] <= '9') return atoi(n + 1) <= 25 ? 289 + atoi(n + 1) : 0;
    if(strncmp(n, "keypad.", 7) == 0 && n[7] >= '0' && n[7] <= '9' && !n[8]) return 320 + n[7] - '0';
    for(i = 0; i < sizeof(t) / sizeof(*t); i++) if(strcmp(n, t[i].n) == 0) return t[i].c;
    return 0;
}
/* le nom d'une touche tel qu'on le lit sur un clavier */
static const char *lisible(const char *n) {
    static const char *const t[][3] = { { "left.alt", "Alt", "Alt" }, { "right.alt", "AltGr", "AltGr" }, { "left.control", "Ctrl", "Ctrl" }, { "right.control", "Ctrl D", "R Ctrl" }, { "left.shift", "Maj", "Shift" }, { "right.shift", "Maj D", "R Shift" },
        { "up", "Haut", "Up" }, { "down", "Bas", "Down" }, { "left", "Gauche", "Left" }, { "right", "Droite", "Right" }, { "space", "Espace", "Space" }, { "enter", "Entrée", "Enter" }, { "tab", "Tab", "Tab" }, { "escape", "Échap", "Esc" },
        { "grave.accent", "`", "`" }, { "apostrophe", "'", "'" }, { "comma", ",", "," }, { "period", ".", "." }, { "slash", "/", "/" }, { "backslash", "\\", "\\" }, { "semicolon", ";", ";" }, { "equal", "=", "=" }, { "minus", "-", "-" },
        { "left.bracket", "[", "[" }, { "right.bracket", "]", "]" }, { "page.up", "Pg haut", "PgUp" }, { "page.down", "Pg bas", "PgDn" }, { "home", "Début", "Home" }, { "end", "Fin", "End" }, { "insert", "Inser", "Ins" }, { "delete", "Suppr", "Del" }, { "backspace", "Retour", "Back" } };
    static char o[24]; size_t i;
    for(i = 0; i < sizeof(t) / sizeof(*t); i++) if(strcmp(n, t[i][0]) == 0) return t[i][1 + !francais];
    if(strncmp(n, "keypad.", 7) == 0) snprintf(o, sizeof(o), "Num %.12s", n + 7); else snprintf(o, sizeof(o), "%.20s", n);
    if(o[0] == 'f' && o[1] >= '0' && o[1] <= '9') o[0] = 'F';
    return o;
}
static int commence(const char *s, const char *const *l) { for(; *l; l++) if(strncmp(s, *l, strlen(*l)) == 0) return 1; return 0; }
static int dansListe(const char *s, const char *const *l) { for(; *l; l++) if(strcmp(s, *l) == 0) return 1; return 0; }
/* coupe à n caractères, sans casser un accent */
static void couper(char *s, int n) { int i, k = 0; for(i = 0; s[i]; i++) if((s[i] & 0xC0) != 0x80 && k++ == n) { snprintf(s + i, 4, ".."); return; } }
static void lireMods(void) {
    /* touches du jeu, toutes versions ; et celles qui ne servent que dans une fenêtre, où le menu rapide n'existe pas */
    static const char *const jeu[] = { "key.attack", "key.use", "key.forward", "key.left", "key.back", "key.right", "key.jump", "key.sneak", "key.sprint", "key.drop", "key.inventory", "key.chat", "key.playerlist", "key.pickItem", "key.command",
        "key.socialInteractions", "key.screenshot", "key.togglePerspective", "key.smoothCamera", "key.fullscreen", "key.spectatorOutlines", "key.swapOffhand", "key.swapHands", "key.saveToolbarActivator", "key.loadToolbarActivator", "key.advancements",
        "key.quickActions", "key.toggleGui", "key.toggleSpectatorShaderEffects", "key.spectatorHotbar", "key.streamStartStop", "key.streamPauseUnpause", "key.streamCommercial", "key.streamToggleMic", NULL };
    static const char *const fenetre[] = { "key.hotbar.", "key.debug.", "key.jei.", "key.craftingtweaks.", "key.emi.", "key.rei.", "key.roughlyenoughitems.", "key.mousetweaks", "key.inventorysorter", "key.invmove", "keybind.invmove", "key.accessories.", NULL };
    char f[640], l[512]; FILE *h; int i;
    nmods = 0;
    if(!dossier[0]) return;
    snprintf(f, sizeof(f), "%s/options.txt", dossier);
    if((h = fopen(f, "r")) == NULL) return;
    while(nmods < MODS_MAX && fgets(l, sizeof(l), h)) {
        char *id = l + 4, *v, *m, *q; Touche *t = &mods[nmods]; int c2 = 0, c3 = 0, avec = 0;
        l[strcspn(l, "\r\n")] = 0;
        if(strncmp(l, "key_", 4) != 0) continue;
        if((v = strstr(id, ":key.")) == NULL) { for(v = id; (v = strchr(v, ':')) != NULL && !(v[1] == '-' || (v[1] >= '0' && v[1] <= '9')); v++) ; if(v == NULL) continue; }
        *v++ = 0;
        if((m = strchr(v, ':')) != NULL) { *m++ = 0; avec = strcmp(m, "CONTROL") == 0 ? 341 : strcmp(m, "SHIFT") == 0 ? 340 : strcmp(m, "ALT") == 0 ? 342 : 0; }
        if(strncmp(v, "key.keyboard.", 13) == 0) c3 = codeGlfw(v + 13); else if(strncmp(v, "key.", 4) != 0) { c2 = atoi(v); if(c2 < 0 || c2 > 255) c2 = 0; }
        if((!c2 && !c3) || dansListe(id, jeu) || commence(id, fenetre)) continue;
        memset(t, 0, sizeof(*t));
        t->c.genre = avec && (c3 || c2) ? ROUE_DEUX : ROUE_TOUCHE; t->c.code2 = c2; t->c.code3 = c3; t->c.avec = avec;
        snprintf(t->nom, sizeof(t->nom), "%.70s", id);        /* l'identifiant, en attendant son nom */
        q = strncmp(id, "key.", 4) == 0 ? id + 4 : strncmp(id, "keybind.", 8) == 0 ? id + 8 : id;
        snprintf(t->mod, sizeof(t->mod), "%.*s", (int)(strcspn(q, ".") > 30 ? 30 : strcspn(q, ".")), q);
        /* court garde la lettre à montrer : celle que le jeu cite dans ses messages */
        if(c3) snprintf(t->court, sizeof(t->court), "%s%s", avec == 341 ? "Ctrl+" : avec == 340 ? "Maj+" : avec == 342 ? "Alt+" : "", lisible(v + 13)); else t->court[0] = 0;
        for(q = t->court; *q; q++) if(!q[1] && (q == t->court || q[-1] == '+') && *q >= 'a' && *q <= 'z') *q -= 32;
        nmods++;
    }
    fclose(h);
    snprintf(f, sizeof(f), "%s/ps4_touches.txt", dossier);
    char noms[MODS_MAX][72]; signed char rang[MODS_MAX]; memset(rang, 0, sizeof(rang));
    if(nmods && (h = fopen(f, "r")) != NULL) {        /* « langue<tab>identifiant<tab>nom » ; langue : 1 anglais, 2 celle du joueur */
        while(fgets(l, sizeof(l), h)) {
            char *a = strchr(l, '\t'), *b = a ? strchr(a + 1, '\t') : NULL; int k = atoi(l);
            if(!b) continue;
            *b++ = 0; a++; b[strcspn(b, "\r\n")] = 0;
            if(b[0]) for(i = 0; i < nmods; i++) if(k > rang[i] && strcmp(mods[i].nom, a) == 0) { rang[i] = k; snprintf(noms[i], sizeof(noms[i]), "%.70s", b); }
        }
        fclose(h);
    }
    for(i = 0; i < nmods; i++) {
        Touche *t = &mods[i]; char lettre[72]; int n;
        snprintf(lettre, sizeof(lettre), "%s", t->court);
        if(rang[i]) snprintf(t->nom, sizeof(t->nom), "%s", noms[i]);
        else { char *q = strrchr(t->nom, '.'), u[72]; snprintf(u, sizeof(u), "%s", q && q[1] ? q + 1 : t->nom); for(q = u; *q; q++) if(*q == '_' || *q == '-') *q = ' '; if(u[0] >= 'a' && u[0] <= 'z') u[0] -= 32; snprintf(t->nom, sizeof(t->nom), "%s", u); }
        memcpy(t->court, t->nom, sizeof(t->court));
        n = (lettre[0] ? 18 : 21) - (int)strlen(lettre); couper(t->court, n < 8 ? 8 : n);
        if(lettre[0]) { size_t k = strlen(t->court); snprintf(t->court + k, sizeof(t->court) - k, " (%.20s)", lettre); }
    }
}
static const char *nomDe(int page, int i) { int g = genrePage(page), k; if(g >= 0) return francais ? entrees[g][i].fr : entrees[g][i].en; k = (-g - 1) * 8 + i; return k < nmods ? mods[k].court : NULL; }
void roueLangue(int fr) { francais = fr; }
void roueOuvrir(int j, int o) { Roue *r = &roues[j & 1]; if(o && !r->ouverte) { lireMods(); if(r->page >= pages()) { r->page = 0; r->choix = -1; } r->vise = 0; r->tenue = 1; r->avant = ~0u; r->debut = sceKernelGetProcessTime(); } r->ouverte = o; }
int roueOuverte(int j) { return roues[j & 1].ouverte; }
static int secteur(const int s[2]) {
    float x = (s[0] - 127.5f) / 127.5f, y = (s[1] - 127.5f) / 127.5f;
    if(x * x + y * y < .25f) return -1;
    return ((int)floorf(atan2f(x, -y) / (float)M_PI * 4 + .5f) + 8) % 8;
}
int roueLire(int j, unsigned int b, const int droit[2], const int gauche[2], RoueChoix *choix) {
    Roue *r = &roues[j & 1];
    unsigned neufs = b & ~r->avant;
    int s = secteur(droit), fait = 0;
    if(!r->ouverte) return 0;
    r->avant = b;
    if(s < 0) s = secteur(gauche);
    if(s >= 0 && nomDe(r->page, s)) { r->choix = s; r->vise = 1; }
    if(neufs & R1) { r->page = (r->page + 1) % pages(); r->choix = -1; }
    if(neufs & L1) { r->page = (r->page + pages() - 1) % pages(); r->choix = -1; }
    if(r->tenue && !(b & DROITE)) {       /* relâchée : le choix visé ; un appui bref la laisse ouverte */
        r->tenue = 0;
        if(r->vise && r->choix >= 0) fait = 1; else if(sceKernelGetProcessTime() - r->debut > 350000) r->ouverte = 0;
    } else if(!r->tenue) {
        if(neufs & (HAUT | BAS | GAUCHE | DROITE)) r->choix = r->choix < 0 ? (neufs & HAUT ? 0 : neufs & DROITE ? 2 : neufs & BAS ? 4 : 6) : (r->choix + (neufs & (DROITE | BAS) ? 1 : 7)) % 8;
        while(r->choix > 0 && nomDe(r->page, r->choix) == NULL) r->choix = neufs & (DROITE | BAS) ? 0 : r->choix - 1;      /* page pas pleine */
        if(neufs & CROIX && r->choix >= 0) fait = 1;
        else if(neufs & (ROND | OPTIONS)) r->ouverte = 0;
    }
    if(!fait) return 0;
    r->ouverte = 0; s = genrePage(r->page); *choix = s >= 0 ? entrees[s][r->choix].c : mods[(-s - 1) * 8 + r->choix].c;       /* page et choix restent : la croix refait le dernier */
    return 1;
}
void roueDessiner(int j, int w, int h, ClavierRect rect, void *ctx) {
    Roue *r = &roues[j & 1];
    static const signed char ou[8][2] = { {0,-3}, {1,-2}, {1,0}, {1,2}, {0,3}, {-1,2}, {-1,0}, {-1,-2} };
    int k = h / 720 > 0 ? h / 720 : 1, lw = 280 * k, lh = 54 * k, i;
    char t[64];
    if(!r->ouverte) return;
    if(lw * 3 + 40 > w) lw = (w - 40) / 3;
    for(i = 0; i < 8; i++) {
        int cx = w / 2 + ou[i][0] * (lw + 12 * k), cy = h / 2 + ou[i][1] * (lh + 8 * k), sur = r->choix == i;
        const char *n = nomDe(r->page, i);
        if(n == NULL) continue;
        rect(ctx, cx - lw / 2 - 3, cy - lh / 2 - 3, lw + 6, lh + 6, sur ? 0xFFD83D : 0x9A9AA8);
        rect(ctx, cx - lw / 2, cy - lh / 2, lw, lh, sur ? 0x3C6FB0 : 0x1B1B22);
        clavierTexte(rect, ctx, cx, cy, 2 * k, n, 0xFFFFFF);
    }
    rect(ctx, w / 2 - lw / 2, h / 2 - lh, lw, lh * 2, 0x1B1B22);
    snprintf(t, sizeof(t), "L1  %s  R1", genrePage(r->page) < 0 ? "Mods" : titres[genrePage(r->page)][!francais]);
    clavierTexte(rect, ctx, w / 2, h / 2 - 14 * k, 2 * k, t, 0xFFD83D);
    snprintf(t, sizeof(t), "%d / %d", r->page + 1, pages());
    if(genrePage(r->page) < 0 && r->choix >= 0 && nomDe(r->page, r->choix)) snprintf(t, sizeof(t), "%.22s", mods[(-genrePage(r->page) - 1) * 8 + r->choix].mod);
    clavierTexte(rect, ctx, w / 2, h / 2 + 16 * k, 2 * k, t, 0xC8C8D0);
}
/* op : 0 fermer, 1 ouvrir, 2 lire (out : boutons, sticks gauche et droit). Renvoie « encore ouverte », ou « a/b/c/commande » dès qu'un choix est fait. */
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_Manette_nRoue(JNIEnv *e, jclass c, jint j, jint op, jintArray in, jobjectArray choix) {
    jint v[5]; RoueChoix q; char t[96];
    if(op == 1 && !dossier[0]) {
        jclass s = (*e)->FindClass(e, "java/lang/System"); jstring v2 = s ? (*e)->CallStaticObjectMethod(e, s, (*e)->GetStaticMethodID(e, s, "getProperty", "(Ljava/lang/String;)Ljava/lang/String;"), (*e)->NewStringUTF(e, "user.dir")) : NULL;
        const char *x = v2 ? (*e)->GetStringUTFChars(e, v2, NULL) : NULL;
        if(x) { roueDossier(x); (*e)->ReleaseStringUTFChars(e, v2, x); }
    }
    if(op < 2) { roueOuvrir(j, op); return op; }
    (*e)->GetIntArrayRegion(e, in, 0, 5, v);
    if(roueLire(j, v[0], (int *)v + 3, (int *)v + 1, &q)) {
        jstring s;
        if(q.genre == ROUE_DEUX) snprintf(t, sizeof(t), "4/%d/%d", q.code2, q.avec == 341 ? 29 : q.avec == 340 ? 42 : 56);      /* codes de LWJGL 2 */
        else snprintf(t, sizeof(t), "%d/%d/%s", q.genre, q.code2, q.commande ? q.commande : "");
        s = (*e)->NewStringUTF(e, t); if(s) (*e)->SetObjectArrayElement(e, choix, 0, s);
    }
    return roueOuverte(j);
}
JNIEXPORT void JNICALL Java_org_lwjgl_opengl_Manette_nRoueLangue(JNIEnv *e, jclass c, jboolean fr) { roueLangue(fr); }
