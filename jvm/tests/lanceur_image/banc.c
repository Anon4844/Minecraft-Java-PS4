/* Banc PC de l'écran du launcher : ecran.c avec un faux gfx qui dessine en mémoire, de fausses listes et une fausse manette.
 * Chaque capture est écrite en PPM dans le dossier donné (lancer.sh en fait des PNG). Rien ne s'affiche.
 * Les images passent par le vrai images.c et les vrais décodeurs ; seul le réseau est faux (fichiers d'un dossier). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "coeur.h"
#include "ecran.h"
#include "attente.h"
#include "gfx.h"
#include "https.h"
#include "compte.h"
#include "images.h"
#include "langues.h"
#include "maj.h"
#include "partage.h"
#include "texte.h"

/* ---- faux dessin ---- */
static float image[720][1280][3];
#define TEXTURES 256
static uint32_t *texels[TEXTURES];
static int larg[TEXTURES], haute[TEXTURES], pasT[TEXTURES], images, textures, peindre;
int gfxTexCreate(int w, int h) { int i; for(i = 1; i < TEXTURES; i++) if(!texels[i]) { pasT[i] = (w + 63) & ~63; texels[i] = calloc((size_t)pasT[i] * h, 4); larg[i] = w; haute[i] = h; textures++; return i; } return -1; }
uint32_t *gfxTexPixels(int t, int *pas) { *pas = pasT[t]; return texels[t]; }
void gfxTexFree(int t) { if(t <= 0 || !texels[t]) { printf("FAUTE : texture %d rendue deux fois\n", t); exit(1); } free(texels[t]); texels[t] = NULL; textures--; }
void gfxDefaults(GfxState *s) { memset(s, 0, sizeof(*s)); }
void gfxClear(const GfxState *s, const float c[4], float d, int a, int b) { int x, y, k; (void)s; (void)d; (void)a; (void)b; if(!peindre) return; for(y = 0; y < 720; y++) for(x = 0; x < 1280; x++) for(k = 0; k < 3; k++) image[y][x][k] = c[k]; }
static void texel(int t, float u, float v, float o[4]) {      /* bilinéaire, bords tenus, comme sur la console */
    int w = larg[t], h = haute[t], x, y, k; float fx = u * w - .5f, fy = v * h - .5f, a, b;
    x = (int)floorf(fx); y = (int)floorf(fy); a = fx - x; b = fy - y;
#define T(i, j) ((const unsigned char *)&texels[t][(size_t)((j) < 0 ? 0 : (j) >= h ? h - 1 : (j)) * pasT[t] + ((i) < 0 ? 0 : (i) >= w ? w - 1 : (i))])
    for(k = 0; k < 4; k++) o[k] = ((T(x, y)[k] * (1 - a) + T(x + 1, y)[k] * a) * (1 - b) + (T(x, y + 1)[k] * (1 - a) + T(x + 1, y + 1)[k] * a) * b) / 255;
}
static void triangle(int t, const GfxVertex *a, const GfxVertex *b, const GfxVertex *c) {
    float aire = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
    int x, y, k, x0, x1, y0, y1;
    if(fabsf(aire) < 1e-4f) return;
    x0 = (int)floorf(fminf(a->x, fminf(b->x, c->x))); x1 = (int)ceilf(fmaxf(a->x, fmaxf(b->x, c->x)));
    y0 = (int)floorf(fminf(a->y, fminf(b->y, c->y))); y1 = (int)ceilf(fmaxf(a->y, fmaxf(b->y, c->y)));
    x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0; x1 = x1 > 1279 ? 1279 : x1; y1 = y1 > 719 ? 719 : y1;
    for(y = y0; y <= y1; y++) for(x = x0; x <= x1; x++) {
        float px = x + .5f, py = y + .5f;
        float wa = ((b->x - px) * (c->y - py) - (b->y - py) * (c->x - px)) / aire;
        float wb = ((c->x - px) * (a->y - py) - (c->y - py) * (a->x - px)) / aire;
        float wc = 1 - wa - wb, op, tx[4];
        /* les bords partagés ne sont comptés qu'une fois (à peu près) */
        if(wa < -1e-5f || wb < -1e-5f || wc < 1e-5f) continue;
        texel(t, wa * a->u + wb * b->u + wc * c->u, wa * a->v + wb * b->v + wc * c->v, tx);
        op = (wa * a->c[3] + wb * b->c[3] + wc * c->c[3]) / 255 * tx[3];
        if(op <= 0) continue;
        for(k = 0; k < 3; k++) image[y][x][k] += ((wa * a->c[k] + wb * b->c[k] + wc * c->c[k]) / 255 * tx[k] - image[y][x][k]) * op;
    }
}
int gfxDraw(const GfxState *s, int prim, const GfxVertex *v, int n, const float m[16]) {
    int i; (void)prim; (void)m;
    if(!peindre) return 0;
    for(i = 0; i + 3 < n; i += 4) { triangle(s->tex[0], v + i, v + i + 1, v + i + 2); triangle(s->tex[0], v + i + 2, v + i + 3, v + i); }
    return 0;
}
int gfxEnd(void) { images++; return 0; }

/* ---- fausse manette et horloge ---- */
static unsigned long horloge;
static int tenu, stickX = 128;
unsigned long sceKernelGetProcessTime(void) { return horloge; }
int sceSystemServiceParamGetInt(int q, int *v) { const char *e = getenv("LANGUE_CONSOLE"); (void)q; *v = e ? atoi(e) : 2; return 0; }
int padLire(int v[5]) { v[0] = tenu; v[1] = stickX; v[2] = 128; v[3] = v[4] = 128; return 1; }

/* ---- faux coeur ---- */
Avance avance;
static int ninst, echec, lent;
static const char *const noms[] = { "Minecraft 1.8.9 Forge", "Aventure à deux", "Survie", "Fabric 1.16.5", "Skyblock", "Une instance au nom vraiment très long pour voir où ça coupe", "Vanille 1.12.2", "Créatif été", "Redstone", "Hardcore",
    "Modpack RPG", "Minecraft 1.7.10", "Quilt 1.16.5", "PvP", "Mine & Craft", "Œuvres d’art", "Ferme", "Nether", "L'End", "Test" };
static int apres(int n) { while(!avance.arret && lent) usleep(1000); if(avance.arret) { snprintf(avance.erreur, sizeof(avance.erreur), "annule"); return -1; } if(echec) { snprintf(avance.erreur, sizeof(avance.erreur), "echec : https://meta.prismlauncher.org/v1/net.minecraft/index.json : le réseau ne répond pas, vérifiez la connexion de la console"); return -1; } return n; }
int coeurInit(const char *d) { (void)d; return 0; }
static void ligne(Ligne *l, const char *id, const char *nom, const char *detail, int extra) { memset(l, 0, sizeof(*l)); snprintf(l->id, sizeof(l->id), "%s", id); snprintf(l->nom, sizeof(l->nom), "%s", nom); snprintf(l->detail, sizeof(l->detail), "%s", detail); l->extra = extra; }
int instances(Ligne *l, int max) {
    static const char *const d[] = { "Minecraft 1.8.9, Forge 11.15.1.2318", "Minecraft 1.12.2, Forge 14.23.5.2860", "Minecraft 1.8.9", "Minecraft 1.16.5, Fabric 0.16.10", "Minecraft 1.12.2, Forge 14.23.5.2860", "Minecraft 1.16.5, Quilt 0.26.4" };
    int i; for(i = 0; i < ninst && i < max; i++) ligne(&l[i], noms[i], noms[i], d[i % 6], 0); return i;
}
int versionsMinecraft(Ligne *l, int max) {
    static const char *const v[] = { "1.8.9", "1.12.2", "1.16.5", "1.7.10", "1.16.4", "1.15.2", "1.14.4", "1.13.2", "1.12.1", "1.11.2", "1.10.2", "1.9.4" };
    int i; for(i = 0; i < 12 && i < max; i++) ligne(&l[i], v[i], v[i], "2015-12-09", i < 4 ? i + 1 : 0); return apres(i);
}
int versionsChargeur(const char *uid, const char *mc, Ligne *l, int max) { (void)mc; (void)max; if(strstr(uid, "quilt")) return 0; ligne(l, strstr(uid, "forge") ? "11.15.1.2318" : "0.16.10", "x", "", 1); return 1; }
int instanceCreer(const char *n, const char *mc, const char *u, const char *v, char *id, int max) { (void)mc; (void)u; (void)v; snprintf(id, max, "%s", n); return apres(0); }
int instanceSupprimer(const char *id) { (void)id; if(apres(0) == 0 && ninst) ninst--; return echec ? -1 : 0; }
int instancePreparer(const char *id, const char *j, char *a, int max) {
    (void)id; (void)j; snprintf(a, max, "essai.args");
    snprintf(avance.etape, sizeof(avance.etape), "Jeu et bibliothèques"); avance.total = 812; avance.faits = 390; avance.attendus = 214L << 20; avance.octets = 96L << 20;
    return apres(0);
}
/* ---- faux réseau des images : https://cdn.modrinth.com/essai/NOM lit fixtures/NOM ---- */
static const char *fixtures = "build/lanceur_essais/fixtures";
static int hors_ligne;
char https_erreur[320];
struct Connexion { int (*permis)(const char *); };
static int envois, compteEtape, fautesReseau;
static void verifierCorps(const char *c) { if(c == NULL || strstr(c, "Zorglub") || strstr(c, "192.168.7.7")) fautesReseau++; }
int httpsEntete(Connexion *c, const char *h, const char *l) { (void)c; (void)h; (void)l; return 0; }
char *httpsTexte(Connexion *c, const char *u, int *code) { (void)c; *code = 200; return strdup(strstr(u, "/profile") ? "{\"id\":\"0123456789abcdef0123456789abcdef\",\"name\":\"Famille_1\"}" : "{}"); }
int httpsInit(void) { return 0; }
int httpsCode(Connexion *c) { (void)c; return 200; }
int sceKernelIsNeoMode(void) { return 0; }
int contenuReferences(const char *id, int quoi, char (*p)[24], char (*v)[24], int max, int *hors) {
    *hors = 0;
    if(quoi != CONTENU_MODS || max < 1) return 0;
    (void)id; strcpy(p[0], "AANobbMI"); strcpy(v[0], "OihdIimA"); return 1;
}
char *httpsPoster(Connexion *c, const char *u, const char *type, const char *corps, int *code) {
    (void)c; (void)type; (void)corps; *code = 200;
    if(strstr(u, "devicecode")) return strdup("{\"user_code\":\"ABCD1234\",\"device_code\":\"X\",\"verification_uri\":\"https://www.microsoft.com/link\",\"expires_in\":900,\"interval\":5}");
    if(strstr(u, "/token") && !compteEtape) { *code = 400; return strdup("{\"error\":\"authorization_pending\"}"); }
    if(strstr(u, "/token")) return strdup("{\"access_token\":\"MS\",\"refresh_token\":\"R\"}");
    if(strstr(u, "login_with_xbox")) return strdup("{\"access_token\":\"MC\",\"expires_in\":86400}");
    return strdup("{\"Token\":\"T\",\"DisplayClaims\":{\"xui\":[{\"uhs\":\"4\"}]}}");
}
Connexion *httpsOuvrir(void) { return calloc(1, sizeof(Connexion)); }
void httpsFermer(Connexion *c) { free(c); }
void httpsFiltre(Connexion *c, int (*permis)(const char *)) { c->permis = permis; }
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui) {
    char p[700], b[8192];
    const char *n = strrchr(url, '/');
    FILE *d;
    int k;
    (void)type; (void)corps;
    if(c->permis && !c->permis(url)) { printf("FAUTE : adresse refusée demandée %s\n", url); return -1; }
    if(hors_ligne) return -1;
    if(strstr(url, "api.mclo.gs")) { static const char r[] = "{\"success\":true,\"id\":\"AbCd123\",\"url\":\"https://mclo.gs/AbCd123\"}"; envois++; verifierCorps(corps); return f(qui, r, sizeof(r) - 1) ? -2 : 200; }
    snprintf(p, sizeof(p), "%s/%s", fixtures, n + 1);
    if((d = fopen(p, "rb")) == NULL) return 404;
    while((k = fread(b, 1, sizeof(b), d)) > 0) if(f(qui, b, k)) { fclose(d); return -2; }
    fclose(d);
    return 200;
}

/* ---- faux catalogue ---- */
#define U "https://cdn.modrinth.com/essai/"
static const struct { const char *nom, *auteur, *detail, *icone; } mods[] = {
    { "Sodium", "jellysquid3", "A modern rendering engine for Minecraft which greatly improves frame rates and reduces micro-stutter, while fixing graphical issues.", U "sodium.webp" },
    { "Just Enough Items (JEI)", "mezz", "View items and recipes", U "jei.webp" },
    { "JourneyMap", "techbrew", "Real-time mapping in-game or in a web browser as you explore.", U "journeymap.webp" },
    { "Un mod au titre interminable qui ne tiendra jamais sur sa ligne du catalogue, même en grand", "auteur_au_nom_tres_long_aussi", "Description très longue, avec des accents : éàçùœ, pour vérifier la coupure, et ensuite encore du texte qui dépasse largement la place.", U "create.webp" },
    { "Fabric API", "modmuss50", "Lightweight and modular API providing common hooks.", U "fabric-api.png" },
    { "Xaero's Minimap", "thexaero", "Displays the nearby world terrain, players, mobs, entities in the corner of your screen.", U "xaero.webp" },
    { "AppleSkin", "squeek502", "Food-related HUD improvements", U "appleskin.png" },
    { "Icône abîmée", "essai", "Le fichier est tronqué : le dessin générique reste.", U "tronquee.webp" },
    { "Icône énorme", "essai", "Plus de 2 Mo ou 8000 points de côté : refusée.", U "enorme.png" } };
static int sansIcones, avecCompat;
static int catalogue(Ligne *l, int max) {
    int i; for(i = 0; i < 30 && i < max; i++) {
        ligne(&l[i], "abc", mods[i % 9].nom, mods[i % 9].detail, 24000000 / (i * i + 1) + 137);
        snprintf(l[i].projet, sizeof(l[i].projet), "p%d", i % 9); snprintf(l[i].auteur, sizeof(l[i].auteur), "%s", mods[i % 9].auteur);
        if(!sansIcones) snprintf(l[i].icone, sizeof(l[i].icone), "%s", mods[i % 9].icone);
        l[i].installe = i == 1 ? 1 : i == 2 ? 2 : 0;
    }
    return i;
}
int modsChercher(const char *id, const char *t, int tri, const char *cat, int d, Ligne *l, int max) { (void)id; (void)d; (void)tri; (void)cat; return apres(strcmp(t, "zzz") ? catalogue(l, max) : 0); }
int packsChercher(const char *t, int tri, const char *cat, int d, Ligne *l, int max) { (void)t; (void)tri; (void)cat; (void)d; return apres(catalogue(l, max)); }
static int deja, longue, eteint;     /* état du mod de la fiche ; description très longue */
int modInstaller(const char *id, const char *p) { (void)id; (void)p; snprintf(avance.etape, sizeof(avance.etape), "Mods"); avance.total = 3; avance.faits = 1; avance.attendus = 5 << 20; avance.octets = 2 << 20; if(!echec) deja = 1; return apres(0); }
void modsIdentifier(const char *id) { (void)id; }
void modsMarquer(const char *id, Ligne *l, int n) { (void)id; (void)l; (void)n; }
static int duoOui = 1;
int duoPossible(const char *mc, const char *ch) { return strcmp(mc, "1.8.9") == 0 && (*ch == 0 || strncmp(ch, "Forge", 5) == 0); }
int duoActif(const char *id, const char *ch) { return duoOui; }
void duoRegler(const char *id, int actif) { duoOui = actif; }
static int duoTous;
int duoDefaut(void) { return duoTous; }
void duoDefautRegler(int actif) { duoTous = actif; }
int modsPresents(const char *id, Ligne *l, int max) {
    static const char *const f[] = { "jei_1.8.9-2.28.18.187.jar", "journeymap-1.8.9-5.5.2-unlimited.jar", "OptiFine_1.8.9_HD_U_M5.jar.disabled", "un-nom-de-fichier-de-mod-vraiment-beaucoup-trop-long-pour-la-liste-1.8.9-forge-11.15.1.2318.jar" };
    static const char *const t[] = { "Just Enough Items (JEI)", "JourneyMap", NULL, NULL };
    int i; (void)id; (void)max; for(i = 0; i < 4; i++) {
        ligne(&l[i], f[i], t[i] ? t[i] : f[i], "", i != 2); l[i].installe = i != 2 ? 1 : 2;
        snprintf(l[i].detail, sizeof(l[i].detail), "%s  ·  %.100s", i == 2 ? "Éteint : le jeu l'ignore" : "Actif", f[i]);
        if(t[i]) { snprintf(l[i].projet, sizeof(l[i].projet), "p%d", i + 1); snprintf(l[i].icone, sizeof(l[i].icone), "%s", mods[i + 1].icone); }
    }
    return 4;
}
int modBasculer(const char *id, const char *f) { (void)id; (void)f; eteint = !eteint; return 0; }
int modRetirer(const char *id, const char *f) { (void)id; (void)f; deja = 0; return 0; }
void ficheLiberer(Fiche *f) { free(f->texte); f->texte = NULL; }
/* ---- faux contenu : sections, mises à jour, vérification ---- */
static int verifAvec = 5, majsFaites, reparations;      /* problèmes rendus ; mises à jour et réparations demandées */
int contenuPermis(const char *id, int quoi) { int i; for(i = 0; i < 20; i++) if(!strcmp(noms[i], id)) return quoi == CONTENU_RESSOURCES || i % 6 != 2; return 1; }
int contenuChercher(const char *id, int quoi, const char *t, int tri, const char *cat, int d, Ligne *l, int max) {
    static const char *const noms[2][3] = { { "Complementary Shaders - Reimagined", "BSL Shaders", "Sildur's Vibrant Shaders" }, { "Faithful 32x", "Fresh Animations", "Mizuno's 16 Craft" } };
    int i, n = modsChercher(id, t, tri, cat, d, l, max);
    if(quoi != CONTENU_MODS) for(i = 0; i < n; i++) { snprintf(l[i].nom, sizeof(l[i].nom), "%s", noms[quoi - 1][i % 3]); snprintf(l[i].detail, sizeof(l[i].detail), "Preserving the elements of Minecraft with exceptional quality, detail, and performance."); l[i].installe = i == 1; }
    return n;
}
void contenuIdentifier(const char *id, int quoi) { (void)id; (void)quoi; }
int contenuPresents(const char *id, int quoi, Ligne *l, int max) {
    static const char *const f[] = { "ComplementaryReimagined_r5.4.zip", "BSL_v8.4.zip.disabled" };
    int i;
    if(quoi == CONTENU_MODS) return modsPresents(id, l, max);
    for(i = 0; i < 2; i++) { ligne(&l[i], f[i], f[i], "", !i); l[i].installe = i + 1; snprintf(l[i].detail, sizeof(l[i].detail), "%s  ·  %s", i ? _T("Éteint : le jeu l'ignore") : _T("Actif"), f[i]); }
    snprintf(l[0].projet, sizeof(l[0].projet), "p0");
    return 2;
}
int contenuBasculer(const char *id, int quoi, const char *f) { (void)quoi; return modBasculer(id, f); }
int contenuRetirer(const char *id, int quoi, const char *f) { (void)quoi; return modRetirer(id, f); }
int contenuInstaller(const char *id, int quoi, const char *p) { (void)quoi; return modInstaller(id, p); }
int ficheContenu(const char *id, int quoi, const char *p, const char *a, Fiche *f) {
    int r = ficheChercher(id, p, a, f);
    if(quoi != CONTENU_MODS) { f->ndeps = 0; f->alerte[0] = 0; }
    return r;
}
int contenuMisesAJour(const char *id, int quoi, MiseAJour *m, int max) {
    (void)id; (void)max;
    if(hors_ligne) return -1;
    if(quoi != CONTENU_MODS || majsFaites) return 0;
    memset(m, 0, sizeof(*m));
    snprintf(m->fichier, sizeof(m->fichier), "jei_1.8.9-2.28.18.187.jar"); snprintf(m->nom, sizeof(m->nom), "Just Enough Items (JEI)"); snprintf(m->nouvelle, sizeof(m->nouvelle), "4.16.1.1000");
    return 1;
}
int contenuMettreAJour(const char *id, int quoi, const char *f) { (void)id; (void)quoi; (void)f; snprintf(avance.etape, sizeof(avance.etape), "Mises à jour"); avance.total = 1; avance.faits = 0; if(!echec) majsFaites++; return apres(1); }
int modsVerifier(const char *id, Probleme *p, int max, int *hl) {
    static const struct { int sorte, gravite; const char *mod, *fichier, *cible, *texte; } t[] = {
        { PB_MANQUANTE, 2, "AppleSkin", "appleskin.jar", "Fabric API", "Il manque %s, dont ce mod a besoin." },
        { PB_ETEINTE, 2, "JourneyMap", "journeymap-1.8.9-5.5.2-unlimited.jar", "OptiFine", "%s est éteint, alors que ce mod en a besoin." },
        { PB_DOUBLON, 2, "Just Enough Items (JEI)", "jei-ancien.jar", "jei_1.8.9-2.28.18.187.jar", "En double avec %s : n'en gardez qu'un." },
        { PB_INCOMPATIBLE, 2, "Un mod au titre interminable qui ne tiendra jamais sur sa ligne, même en grand", "a.jar", "Un autre mod au nom très long aussi", "Ne fonctionne pas avec %s." },
        { PB_VERSION, 1, "FoamFix", "foamfix.jar", "1.8", "Prévu pour Minecraft %s, pas pour %s." },
        { PB_CHARGEUR, 2, "Sodium", "sodium.jar", "fabric", "Fait pour un autre chargeur de mods (%s)." } };
    int i, n = verifAvec < max ? verifAvec : max;
    (void)id;
    for(i = 0; i < n; i++) {
        memset(&p[i], 0, sizeof(*p));
        p[i].sorte = t[i % 6].sorte; p[i].gravite = t[i % 6].gravite; p[i].reparable = p[i].sorte <= PB_ETEINTE;
        snprintf(p[i].mod, sizeof(p[i].mod), "%s", t[i % 6].mod); snprintf(p[i].fichier, sizeof(p[i].fichier), "%s", t[i % 6].fichier);
        snprintf(p[i].cible, sizeof(p[i].cible), "%s", t[i % 6].cible); snprintf(p[i].cibleFichier, sizeof(p[i].cibleFichier), "%s", t[i % 6].cible);
        if(p[i].sorte == PB_MANQUANTE) snprintf(p[i].projet, sizeof(p[i].projet), "p4");
        snprintf(p[i].texte, sizeof(p[i].texte), _T(t[i % 6].texte), t[i % 6].cible, "1.8.9");
    }
    if(hl) *hl = hors_ligne;
    return apres(n);
}
int modsReparer(const char *id) { (void)id; snprintf(avance.etape, sizeof(avance.etape), "Mods"); avance.total = 2; avance.faits = 1; reparations++; verifAvec = 0; return apres(2); }
/* mods conseillés : 0 tout y est, -1 hors ligne */
static int conseilsNb = 3, conseilsDits = 1;
int modsConseilles(const char *id, Ligne *l, int max) {
    static const char *const t[][2] = { { "FerriteCore", "Réduit la mémoire prise par les blocs et les modèles." }, { "ModernFix", "Démarrage plus court et moins de mémoire." }, { "Lithium", "Allège les calculs du monde : créatures, blocs et physique." } };
    int i; (void)id; (void)max;
    for(i = 0; i < conseilsNb; i++) { memset(&l[i], 0, sizeof(*l)); snprintf(l[i].nom, sizeof(l[i].nom), "%s", t[i][0]); snprintf(l[i].detail, sizeof(l[i].detail), "%s", t[i][1]); snprintf(l[i].projet, sizeof(l[i].projet), "c%d", i); snprintf(l[i].id, sizeof(l[i].id), "c%d", i); l[i].installe = 1; }
    return apres(conseilsNb);
}
int conseilsVus(const char *id) { (void)id; return conseilsDits; }
void conseilsMarquer(const char *id) { (void)id; conseilsDits = 1; }
int packManquants(const char *id, char *noms, int max) { (void)id; if(noms && max > 0) noms[0] = 0; return 0; }
int shadersChargeur(const char *id) { (void)id; return SHADERS_AUCUN; }
const char *shadersAvis(int c) { return c == SHADERS_AUCUN ? _T("Aucun chargeur de shaders installé : il faut OptiFine, Iris ou Oculus.") : c == SHADERS_OPTIFINE ? _T("OptiFine n'a pas été essayé sur PS4 : rien n'est garanti.")
                                  : _T("Iris et Oculus reposent sur Sodium ou Embeddium (OpenGL 4.5) : ils ne marcheront sans doute pas sur PS4."); }

/* Une description comme on en trouve : Markdown et HTML mêlés, images, liens, emoji ; réduite par le vrai texte.c. */
static const char corps[] = "# À propos\n\n**Sodium** est un moteur de rendu \xF0\x9F\x9A\x80 qui améliore [fortement](https://exemple.invalid) les images par seconde.\n![bannière](https://i.imgur.com/x.png)\n<center><img src=\"x.png\"></center>\n\n## Ce qu\xE2\x80\x99il apporte\n\n- Des images plus régulières, sans à-coups ;\n- Un éclairage « lisse » sous l'eau &amp; des bords de biome adoucis ;\n- Une liste très longue d'options que l'on peut régler une à une depuis le menu vidéo du jeu, avec leur explication.\n\n| Version | Chargeur |\n|---|---|\n| 1.20.1 | Fabric |\n\n<details><summary>Questions fréquentes</summary>\n<p>Est-ce compatible avec les autres mods ? La plupart du temps, oui.</p>\n</details>\n\n```\n-Xmx2G\n```\n";
int ficheChercher(const char *instance, const char *projet, const char *auteur, Fiche *f) {
    static char grand[60000];
    int i, k = atoi(projet + 1), n = 0;
    memset(f, 0, sizeof(*f));
    if(apres(0)) return -1;
    f->pack = instance == NULL;
    snprintf(f->projet, sizeof(f->projet), "%s", projet); snprintf(f->titre, sizeof(f->titre), "%s", mods[k % 9].nom);
    snprintf(f->auteur, sizeof(f->auteur), "%s", auteur ? auteur : mods[k % 9].auteur); snprintf(f->resume, sizeof(f->resume), "%s", mods[k % 9].detail);
    if(!sansIcones) { snprintf(f->icone, sizeof(f->icone), "%s", mods[k % 9].icone); snprintf(f->entete, sizeof(f->entete), U "galerie1.webp");
        for(i = 0; i < 4; i++) { snprintf(f->vues[i].url, sizeof(f->vues[i].url), U "galerie%d.webp", i + 1); snprintf(f->vues[i].brute, sizeof(f->vues[i].brute), U "grande%d.webp", i + 1); snprintf(f->vues[i].titre, sizeof(f->vues[i].titre), "Éclairage sous l'eau, vue %d", i + 1); }
        f->nvues = 4; }
    n = snprintf(grand, sizeof(grand), "%s", corps);
    for(i = 0; longue && i < 80; i++) n += snprintf(grand + n, sizeof(grand) - n, "\n## Partie %d\n\nUn paragraphe assez long pour tenir sur plusieurs lignes, avec unmottrèslongsansespace%s et la suite.\n", i + 1, i == 1 ? "unmottrèslongsansespaceunmottrèslongsansespaceunmottrèslongsansespaceunmottrèslongsansespace" : "");
    f->texte = texteReduire(grand, 24000);
    f->telechargements = 268886243; f->abonnes = 44005; snprintf(f->creee, 11, "03/01/2021"); snprintf(f->maj, 11, "08/12/2026");
    snprintf(f->categories, sizeof(f->categories), "optimization, utility"); snprintf(f->licence, sizeof(f->licence), "Polyform-Shield-1.0.0"); snprintf(f->cote, sizeof(f->cote), "Client seulement");
    snprintf(f->minecraft, sizeof(f->minecraft), "1.16, 1.17, 1.18, 1.19, 1.20, 1.21, 26.1, 26.2, 26.3, 26.4"); snprintf(f->chargeurs, sizeof(f->chargeurs), "Fabric, NeoForge, Quilt");
    f->compatible = 1; snprintf(f->version, sizeof(f->version), "mc1.20.1-0.5.13-fabric"); snprintf(f->fichier, sizeof(f->fichier), "sodium-fabric-0.5.13+mc1.20.1.jar"); f->taille = 970752; snprintf(f->date, 11, "03/04/2025");
    if(!f->pack) { f->ndeps = k % 9 == 0 ? 2 : 6; for(i = 0; i < f->ndeps; i++) { snprintf(f->deps[i], 64, "%s", i == 0 ? "Fabric API" : i == 1 ? "Indium" : "Bibliothèque au nom assez long"); snprintf(f->depsProjet[i], 24, "d%d", i); f->depsInstalle[i] = i == 0; } }
    if(avecCompat) { strcpy(f->projet, "AAAAAAAA"); strcpy(f->vid, "BBBBBBBB"); strcpy(f->vmc, "1.20.1"); strcpy(f->vch, "fabric"); }
    if(k % 9 == 0) snprintf(f->alerte, sizeof(f->alerte), "%s demande OpenGL 4.5 : problème connu sur PS4.", "Sodium");
    f->installe = deja ? eteint ? 2 : 1 : 0; snprintf(f->installeFichier, sizeof(f->installeFichier), "sodium.jar%s", eteint ? ".disabled" : "");
    return 0;
}
int packInstaller(const char *p, const char *t, char *id, int max) { (void)p; (void)t; snprintf(id, max, "x"); snprintf(avance.etape, sizeof(avance.etape), "Mods du modpack"); avance.total = 57; avance.faits = 12; return apres(0); }

/* ---- fausse mise à jour ---- */
static MajVue fausse = { .automatique = 1 };
static int redemarrages;
void majInit(const char *r, const char *a) { (void)r; (void)a; }
void majVerifier(void) {}
void majInstaller(void) { fausse.etat = MAJ_ENCOURS; fausse.recu = fausse.taille / 3; }
static int libreVu, arrets;
void majTour(int libre, int jeu) { libreVu = libre; (void)jeu; }
void majArreter(void) { arrets++; }
void majVoir(MajVue *v) { *v = fausse; }
void majAutomatique(int oui) { fausse.automatique = oui; }
int majOccupe(void) { return 0; }
int majRedemarrerSeul(void) { return fausse.etat == MAJ_PRETE; }
void redemarrer(void) { redemarrages++; }

/* ---- scénario ---- */
static const char *dossier;
static char args[600];
static int dessiner(void) { horloge += 16667; return ecranImage("192.168.100.200", args, sizeof(args)); }
static int aller(const char *id);
static void attendre(int ms) { int i; for(i = 0; i < ms / 16; i++) { dessiner(); usleep(20); } }
static void appuyer(const char *n) { ecranTouche(n); dessiner(); usleep(3000); attendre(250); if(getenv("SUIVI")) printf("  %s -> %s\n", n, ecranOu()); }
static void servir(void) { int i; for(i = 0; i < 1500; i++) { dessiner(); usleep(2000); if(i > 5 && !imagesEnCours()) break; } }
static void photo(const char *nom) {
    char f[600]; FILE *d; int x, y, k;
    if(!strstr(nom, "transition") && !strstr(nom, "attente")) servir();
    peindre = 1; dessiner(); peindre = 0;
    snprintf(f, sizeof(f), "%s/%s.ppm", dossier, nom);
    d = fopen(f, "wb"); fprintf(d, "P6\n1280 720\n255\n");
    for(y = 0; y < 720; y++) for(x = 0; x < 1280; x++) for(k = 0; k < 3; k++) fputc((int)(fminf(1, fmaxf(0, image[y][x][k])) * 255 + .5f), d);
    fclose(d);
    printf("%-22s %s\n", nom, ecranOu());
}
static int fautes;
static void verifier(int ok, const char *quoi) { if(!ok) { printf("FAUTE : %s (%s)\n", quoi, ecranOu()); fautes++; } }
static void accueilAvec(int n) { int i; ninst = n; imagesFin(); for(i = 1; i < TEXTURES; i++) if(texels[i]) gfxTexFree(i); ecranInit(); attendre(300); for(i = 0; i < 40 && strncmp(ecranOu(), "instances, 1/", 13); i++) appuyer("gauche"); }
/* Carré, « Ajouter des mods » : les mods passent par les options de l'instance. */
static void versMods(void) { int i; appuyer("carre"); for(i = 0; i < 6 && !strstr(ecranOu(), "Ajouter des mods") && !strstr(ecranOu(), _T("Ajouter des mods")); i++) appuyer("bas"); appuyer("croix"); attendre(200); }
/* Écrit au clavier à l'écran (azerty du français), qui s'ouvre sur « t ». */
static void taper(const char *s) {
    static const char *const r[] = { "1234567890", "azertyuiop", "qsdfghjklm", "wxcvbn-'. " };
    int x = 4, y = 1, j, k;
    appuyer("triangle");
    for(; *s; s++) for(j = 0; j < 4; j++) { const char *p = strchr(r[j], *s); if(!p) continue; k = p - r[j];
        while(y != j) { appuyer("bas"); y = (y + 1) % 4; } while(x != k) { appuyer("droite"); x = (x + 1) % 10; } appuyer("croix"); break; }
}
/* L'écran de préparation, du premier signe de Java à l'arrêt du jeu. */
static void photoAttente(const char *nom, int echec) {
    char f[600]; FILE *d; int x, y, k;
    peindre = 1; ecranAttente(echec); peindre = 0;
    snprintf(f, sizeof(f), "%s/%s.ppm", dossier, nom);
    d = fopen(f, "wb"); fprintf(d, "P6\n1280 720\n255\n");
    for(y = 0; y < 720; y++) for(x = 0; x < 1280; x++) for(k = 0; k < 3; k++) fputc((int)(fminf(1, fmaxf(0, image[y][x][k])) * 255 + .5f), d);
    fclose(d);
}
static void preparation(void) {
    int i, r = 0;
    ecranAttenteOuvrir(); photoAttente("preparation_java", 0);
    attenteLigne("  MainClass: net.minecraftforge.fart.Main"); for(i = 0; i < 4000; i++) attenteLigne("  net/minecraft/x.class");
    horloge += 143000000; photoAttente("preparation_forge", 0); verifier(attentePourcent() > 20 && attentePourcent() < 35, "Forge : part de l'étape");
    ecranTouche("croix"); verifier(ecranAttente(0) == 0, "croix ne quitte pas la préparation");
    attenteLigne("Setting user: Joueur"); verifier(!strcmp(attenteEtape(), "Ouverture du jeu"), "dernière étape");
    photoAttente("preparation_figee", 2); photoAttente("preparation_echec", 1); ecranTouche("croix"); for(i = 0; i < 3 && !r; i++) r = ecranAttente(1); verifier(r == 1, "après un échec, croix revient au launcher");
    ecranAttenteFermer();
}
static void accueilNeuf(void) {      /* la grille, la recherche, les touches et le carrousel */
    int i;
    fausse.etat = MAJ_RIEN; remove("build/lanceur_essais/racine/presentation.txt");
    accueilAvec(0); photo("grille_0"); verifier(!strncmp(ecranOu(), "instances, 1/2 « Nouvelle instance »", 36), "grille vide");
    appuyer("triangle"); verifier(!strncmp(ecranOu(), "instances", 9), "rien à chercher sans instance");
    accueilAvec(1); photo("grille_1"); verifier(strstr(ecranOu(), "instances, 1/1 « ") != NULL, "une instance");
    accueilAvec(5); photo("grille_5"); appuyer("bas"); verifier(strstr(ecranOu(), "instances, 5/5") != NULL, "bas en grille"); appuyer("droite"); verifier(strstr(ecranOu(), "instances, 1/5") != NULL, "tour");
    appuyer("droite"); appuyer("bas"); verifier(strstr(ecranOu(), "instances, 5/5") != NULL, "bas vers la dernière rangée plus courte");
    accueilAvec(20); photo("grille_20");
    appuyer("bas"); verifier(strstr(ecranOu(), "instances, 5/20") != NULL, "bas d'une rangée");
    appuyer("r1"); verifier(strstr(ecranOu(), "instances, 17/20") != NULL, "R1 : une page"); photo("grille_20_page2");
    appuyer("r1"); verifier(strstr(ecranOu(), "instances, 20/20") != NULL, "R1 en fin");
    appuyer("l1"); verifier(strstr(ecranOu(), "instances, 8/20") != NULL, "L1 : une page");
    appuyer("haut"); appuyer("haut"); verifier(strstr(ecranOu(), "instances, 20/20") != NULL, "haut repart du bas");
    appuyer("bas"); verifier(strstr(ecranOu(), "instances, 4/20") != NULL, "bas repart du haut");
    ecranTouche("bas"); dessiner(); horloge += 16667; appuyer("bas"); appuyer("bas"); ecranTouche("bas"); dessiner(); horloge += 33000; photo("grille_transition"); attendre(500);
    for(i = 0; i < 20 && !strstr(ecranOu(), "instances, 1/20"); i++) appuyer("droite");
    appuyer("l2"); attendre(200); verifier(!strncmp(ecranOu(), "versions,", 9), "L2 : nouvelle instance"); appuyer("rond");
    appuyer("r2"); attendre(200); verifier(!strncmp(ecranOu(), "modpacks,", 9), "R2 : modpacks"); appuyer("rond");
    /* la recherche : sans accents ni majuscules, au fil de la saisie */
    taper("crea"); photo("grille_recherche_clavier"); verifier(!strncmp(ecranOu(), "clavier « crea »", 16), "saisie");
    appuyer("triangle"); photo("grille_recherche"); verifier(strstr(ecranOu(), "instances, 1/1 « Créatif été »") != NULL, "filtré sans accents ni majuscules");
    appuyer("rond"); verifier(strstr(ecranOu(), "/20 « Créatif été »") != NULL, "Rond efface, la sélection reste");
    taper("oeu"); appuyer("triangle"); verifier(strstr(ecranOu(), "1/1 « Œuvres d’art »") != NULL, "œ"); appuyer("rond");
    taper("zz"); photo("grille_rien_clavier"); appuyer("triangle"); photo("grille_rien"); verifier(strstr(ecranOu(), "instances, 1/0") != NULL, "rien trouvé");
    appuyer("croix"); appuyer("carre"); appuyer("bas"); verifier(strstr(ecranOu(), "instances, 1/0") != NULL, "rien à lancer"); appuyer("rond"); verifier(strstr(ecranOu(), "/20") != NULL, "recherche effacée");
    taper("zz"); appuyer("rond"); verifier(strstr(ecranOu(), "/20") != NULL, "Rond au clavier efface");
    /* le réglage, gardé, et le carrousel avec les mêmes touches */
    appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("bas"); photo("reglage_grille"); verifier(strstr(ecranOu(), "Présentation grille") != NULL, "réglage : grille par défaut");
    appuyer("croix"); photo("reglage_carrousel"); verifier(strstr(ecranOu(), "Présentation carrousel") != NULL, "carrousel choisi"); appuyer("rond");
    accueilAvec(20); appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("bas"); verifier(strstr(ecranOu(), "Présentation carrousel") != NULL, "choix gardé"); appuyer("rond");
    for(i = 0; i < 20 && !strstr(ecranOu(), "instances, 1/20"); i++) appuyer("gauche");
    photo("carrousel_20"); appuyer("bas"); verifier(strstr(ecranOu(), "instances, 2/20") != NULL, "carrousel : bas avance"); appuyer("haut"); verifier(strstr(ecranOu(), "instances, 1/20") != NULL, "carrousel : haut recule");
    appuyer("gauche"); verifier(strstr(ecranOu(), "instances, 20/20") != NULL, "carrousel : tour");
    taper("crea"); appuyer("triangle"); photo("carrousel_recherche"); verifier(strstr(ecranOu(), "1/1 « Créatif été »") != NULL, "recherche en carrousel"); appuyer("rond");
    taper("zz"); appuyer("triangle"); photo("carrousel_rien"); appuyer("rond");
    accueilAvec(0); photo("carrousel_0");
    accueilAvec(1); photo("carrousel_1"); appuyer("carre"); verifier(!strncmp(ecranOu(), "options,", 8), "carrousel : options"); appuyer("rond");
    appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("bas"); appuyer("gauche"); verifier(strstr(ecranOu(), "Présentation grille") != NULL, "retour à la grille"); appuyer("rond");
}
/* Les pages principales dans une langue (« banc DOSSIER langues fr en... » ou toutes), pour les regarder par planches. */
static void tournee(int l) {
    char n[64];
#define P(quoi) (snprintf(n, sizeof(n), "%02d_%s", l, quoi), photo(n))
    static const char *const R = "build/lanceur_essais/greffon_ecran";
    fausse.etat = MAJ_RIEN; langueChoisir(l); deja = 0; eteint = 0;
    accueilAvec(3); P("01_accueil");
    fausse.etat = MAJ_NOUVELLE; fausse.taille = 38L << 20; snprintf(fausse.version, sizeof(fausse.version), "01.01");
    snprintf(fausse.notes, sizeof(fausse.notes), "Manette mieux réglée, écran partagé plus stable.");
    accueilAvec(3); P("02_bandeau");
    fausse.etat = MAJ_RIEN;
    accueilAvec(0); P("03_vide"); appuyer("croix"); P("04_versions"); appuyer("bas"); appuyer("bas"); appuyer("bas"); appuyer("bas"); P("05_non_essayee");
    for(int k = 0; k < 4; k++) appuyer("haut"); appuyer("croix"); P("06_chargeurs");
    accueilAvec(3); appuyer("carre"); P("07_options"); appuyer("haut"); appuyer("croix"); P("08_suppression"); appuyer("droite"); appuyer("croix"); attendre(200); P("09_supprimee");
    accueilAvec(3); appuyer("droite"); versMods(); P("10_mods"); deja = 1; verifAvec = 6; majsFaites = 0;
    appuyer("r2"); attendre(200); P("29_shaders"); appuyer("r2"); attendre(200); P("30_ressources"); appuyer("r2"); attendre(200); P("31_modpacks"); appuyer("r2"); attendre(200); P("32_verification"); appuyer("r2"); attendre(200); appuyer("carre"); attendre(300); P("33_installes"); appuyer("rond"); attendre(200); deja = 0;
 appuyer("r2"); attendre(200); P("29_shaders"); appuyer("r2"); attendre(200); P("30_ressources"); appuyer("r2"); attendre(200); P("31_modpacks"); appuyer("r2"); attendre(200); P("32_verification"); appuyer("r2"); attendre(200); appuyer("carre"); attendre(300); P("33_installes"); appuyer("rond"); attendre(200); appuyer("triangle"); P("11_clavier"); appuyer("rond");
    appuyer("croix"); attendre(200); P("12_fiche"); appuyer("r1"); P("13_galerie"); appuyer("r1"); P("14_details"); appuyer("r1");
    lent = 1; ecranTouche("croix"); attendre(300); P("15_telechargement"); lent = 0; attendre(300); appuyer("carre"); P("16_retirer"); appuyer("rond"); appuyer("rond");
    accueilAvec(2); setenv("ATELIER_RACINE", R, 1); if(system("rm -rf build/lanceur_essais/greffon_ecran; mkdir -p build/lanceur_essais/greffon_ecran/data/pkg")) verifier(0, "racine");
    appuyer("options"); P("17_gnmscale_absent");
    if(system("cd build/lanceur_essais/greffon_ecran/data && mkdir -p GnmScale GoldHEN/plugins && : > GoldHEN/plugins/gnmscale_plugin.prx")) verifier(0, "plugin");
    appuyer("triangle"); appuyer("croix"); P("18_gnmscale_actif");
    fausse.etat = MAJ_NOUVELLE; appuyer("bas"); P("19_maj"); appuyer("bas"); P("20_langue"); appuyer("croix"); P("21_langues"); appuyer("rond"); appuyer("rond"); unsetenv("ATELIER_RACINE");
    accueilAvec(2); appuyer("options"); aller("deux"); P("21b_deux"); appuyer("rond");
    fausse.automatique = 0; fausse.etat = MAJ_PRETE; attendre(400); P("22_question"); appuyer("croix"); fausse.etat = MAJ_ENCOURS; fausse.recu = fausse.taille / 3; attendre(300); P("22b_verrou"); attendre(31000); P("22c_figee"); fausse.etat = MAJ_PRETE; attendre(300); P("22d_redemarre"); fausse.etat = MAJ_RIEN; fausse.automatique = 1; attendre(100);
    echec = 1; accueilAvec(0); appuyer("croix"); attendre(300); P("23_erreur"); echec = 0;
    accueilAvec(20); P("24_grille"); appuyer("triangle"); appuyer("croix"); P("25_recherche"); appuyer("croix"); appuyer("croix"); appuyer("triangle"); P("26_rien"); appuyer("rond");
    appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("bas"); P("27_presentation"); appuyer("croix"); appuyer("rond"); P("28_carrousel");
    appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("bas"); appuyer("croix"); appuyer("rond");
#undef P
}
/* Le contenu d'une instance : les sections par L2/R2, les installés, la vérification. */
static void sections(void) {
    int i;
    fausse.etat = MAJ_RIEN; deja = 1; eteint = 0; verifAvec = 6; majsFaites = 0;
    accueilAvec(3); appuyer("droite"); versMods(); verifier(strstr(ecranOu(), "section 0") != NULL, "section Mods");
    appuyer("r2"); attendre(200); photo("sec_shaders"); verifier(strstr(ecranOu(), "section 1") != NULL, "R2 : shaders");
    appuyer("droite"); attendre(200); photo("sec_shaders_categorie"); appuyer("croix"); attendre(200); photo("sec_shaders_fiche"); appuyer("rond"); attendre(200);
    appuyer("r2"); attendre(200); photo("sec_ressources"); verifier(strstr(ecranOu(), "section 2") != NULL, "ressources");
    for(i = 0; i < 9; i++) appuyer("droite");
    photo("sec_ressources_fin_categories");
    appuyer("r2"); attendre(200); photo("sec_modpacks"); verifier(!strncmp(ecranOu(), "modpacks,", 9) && strstr(ecranOu(), "section 3") != NULL, "modpacks");
    appuyer("r2"); attendre(200); photo("sec_verification"); verifier(!strncmp(ecranOu(), "verification, 1/6", 17), "vérification");
    for(i = 0; i < 5; i++) appuyer("bas");
    photo("sec_verification_bas"); verifier(!strncmp(ecranOu(), "verification, 6/6", 17), "bas de liste");
    appuyer("r2"); attendre(200); verifier(strstr(ecranOu(), "section 0") != NULL, "tour des sections"); appuyer("l2"); attendre(200); verifier(!strncmp(ecranOu(), "verification,", 13), "L2");
    lent = 1; ecranTouche("carre"); attendre(300); photo("sec_reparation"); lent = 0; attendre(400); photo("sec_reparee"); verifier(reparations == 1 && strstr(ecranOu(), "verification, 1/0") != NULL, "tout réparer");
    appuyer("rond"); attendre(200); verifier(!strncmp(ecranOu(), "options,", 8), "retour aux options"); appuyer("rond");
    /* les installés : état de chaque ligne, mise à jour, retrait */
    verifAvec = 2; accueilAvec(3); appuyer("droite"); versMods(); appuyer("carre"); attendre(300); photo("sec_installes"); verifier(strstr(ecranOu(), "majs 1, problemes 2") != NULL, "états");
    lent = 1; ecranTouche("options"); attendre(300); photo("sec_maj_attente"); lent = 0; attendre(600); photo("sec_maj_faite"); verifier(majsFaites == 1 && strstr(ecranOu(), "majs 0") != NULL, "tout mettre à jour");
    appuyer("r1"); photo("sec_retirer"); verifier(strstr(ecranOu(), "choix « Annuler »") != NULL, "retrait : Annuler par défaut"); appuyer("croix"); verifier(deja == 1, "rien de retiré");
    appuyer("r1"); appuyer("droite"); appuyer("croix"); attendre(200); verifier(deja == 0, "retiré");
    appuyer("r2"); attendre(200); photo("sec_installes_shaders"); verifier(!strncmp(ecranOu(), "presents,", 9) && strstr(ecranOu(), "section 1") != NULL, "installés : la vue reste");
    appuyer("croix"); verifier(!strncmp(ecranOu(), "presents,", 9), "éteindre un shader");
    appuyer("rond"); attendre(200); verifier(!strncmp(ecranOu(), "mods,", 5), "retour au catalogue"); appuyer("rond"); attendre(200); appuyer("rond"); attendre(200);
    /* sans problème */
    verifAvec = 0; accueilAvec(3); appuyer("droite"); appuyer("carre"); appuyer("haut"); appuyer("haut"); appuyer("haut"); appuyer("haut"); appuyer("haut"); appuyer("croix"); attendre(300); photo("sec_verification_ok"); verifier(!strncmp(ecranOu(), "verification, 1/0", 17), "aucun problème");
    appuyer("rond"); appuyer("rond"); verifAvec = 6; deja = 0;
    /* Vanilla : les packs et les modpacks seulement */
    accueilAvec(3); appuyer("droite"); appuyer("droite"); appuyer("carre"); appuyer("bas"); appuyer("croix"); attendre(300); photo("sec_vanilla"); verifier(strstr(ecranOu(), "section 2") != NULL, "Vanilla : packs");
    appuyer("r2"); attendre(200); appuyer("r2"); attendre(200); verifier(strstr(ecranOu(), "section 2") != NULL, "Vanilla : deux sections"); appuyer("rond"); appuyer("rond");
}
static void choixDeLangue(void) {
       /* par la manette : Paramètres, Langue, puis le retour à l'automatique */
    fausse.etat = MAJ_RIEN; accueilAvec(1); appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("croix");
    verifier(strstr(ecranOu(), "langues, choix 0") != NULL, "liste des langues, automatique d'abord"); appuyer("bas"); appuyer("droite"); appuyer("croix");
    verifier(strstr(ecranOu(), "Langue « English », choisie 1") != NULL && !strcmp(_T("Jouer"), "Play"), "anglais choisi");
    accueilAvec(1); verifier(langue() == L_EN, "le choix est gardé");
    appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("croix"); appuyer("gauche"); appuyer("gauche"); appuyer("croix");
    verifier(langue() == L_FR && langueChoisie() == -1, "retour à la langue de la console");
}
/* Paramètres : rapport après un plantage, stockage, compte Microsoft (réseau et disque d'essai) */
static int aller(const char *id) { int i; for(i = 0; i < 10 && !strstr(ecranOu(), id); i++) appuyer("bas"); return strstr(ecranOu(), id) != NULL; }
static void patienter(const char *signe) { int i; for(i = 0; i < 400 && !strstr(ecranOu(), signe); i++) { dessiner(); usleep(5000); } attendre(100); }
static void outils(void) {
    if(system("mkdir -p " MAJ_RACINE "/launcher/instances/F/.minecraft/saves/Monde " MAJ_RACINE "/launcher/libraries " MAJ_RACINE "/launcher/assets; cd " MAJ_RACINE "; head -c 3000000 /dev/zero > launcher/libraries/a.jar; head -c 5000000 /dev/zero > launcher/instances/F/.minecraft/saves/Monde/r.mca; head -c 2000000 /dev/zero > journal.2.txt;"
              " printf -- '--username\\nZorglub\\n--gameDir\\n/data/mcps4/launcher/instances/F/.minecraft\\n' > launcher/lancement.args;"
              " printf 'atelier: java x\\nSetting user: Zorglub\\nadresse 192.168.7.7\\njava.lang.OutOfMemoryError: Java heap space\\natelier: exit(-1), redemarrage\\n' > journal.1.txt")) verifier(0, "racine des outils");
    accueilAvec(2); appuyer("droite"); attendre(300); photo("plantage_question"); verifier(strstr(ecranOu(), "arrêt brutal, voir le rapport ?, choix « oui »") != NULL, "plantage signalé");
    appuyer("croix"); patienter("rapport, tache 0"); photo("rapport_pret"); verifier(strstr(ecranOu(), "message «  »") != NULL && !envois, "rapport prêt, rien envoyé");
    appuyer("croix"); photo("rapport_publier"); verifier(strstr(ecranOu(), "publier ?, choix « non »") != NULL && !envois, "confirmation avant l'envoi");
    appuyer("croix"); verifier(!envois, "Annuler n'envoie rien");
    appuyer("croix"); appuyer("droite"); appuyer("croix"); patienter("rapport, tache 0"); photo("rapport_lien"); unlink(MAJ_RACINE "/journal.1.txt"); verifier(envois == 1 && !fautesReseau, "envoyé une fois, sans nom ni adresse");
    verifier(aller("stockage"), "page stockage"); patienter("stockage, tache 0"); photo("stockage");
    appuyer("croix"); patienter("tache 0"); attendre(200); photo("stockage_menage"); verifier(access(MAJ_RACINE "/journal.2.txt", F_OK) != 0 && access(MAJ_RACINE "/launcher/instances/F/.minecraft/saves/Monde/r.mca", F_OK) == 0, "ménage : journaux partis, monde gardé");
    appuyer("rond"); accueilAvec(2); verifier(!strncmp(ecranOu(), "instances", 9), "sans plantage : aucune question");
    appuyer("options"); verifier(!aller("compte"), "compte caché sans identifiant"); appuyer("rond");
    { FILE *d = fopen(LANCEUR "/client_microsoft.txt", "w"); if(d) { fputs("00000000-1111-2222-3333-444444444444\n", d); fclose(d); } }
    compteInit(LANCEUR); accueilAvec(2); appuyer("options"); verifier(aller("compte"), "compte proposé"); photo("compte");
    ecranTouche("croix"); attendre(100); usleep(100000); attendre(100); photo("compte_code");
    compteEtape = 1; patienter("compte, tache 0"); photo("compte_pret"); { Compte c; compteLire(&c); verifier(c.etat == COMPTE_PRET && !strcmp(c.nom, "Famille_1"), "connecté"); }
    appuyer("croix"); verifier(!strncmp(ecranOu(), "comptes, 1/", 11), "la page du compte"); verifier(aller("Se déconnecter"), "se déconnecter"); appuyer("croix"); appuyer("droite"); appuyer("croix");
    { Compte c; compteLire(&c); verifier(c.etat == COMPTE_AUCUN, "déconnecté"); } appuyer("rond"); appuyer("rond"); compteEtape = 0;
    unlink(LANCEUR "/client_microsoft.txt"); compteInit(LANCEUR);
    if(system("rm -r " MAJ_RACINE "/launcher " MAJ_RACINE "/rapports " MAJ_RACINE "/journal.1.txt 2> /dev/null")) {}
}

/* Un nom de profil au clavier à l'écran (azerty, avec _) : on part de « t ». */
static void taperNom(const char *s) {
    static const char *const r[] = { "1234567890", "azertyuiop", "qsdfghjklm", "wxcvbn_   " };
    static int x, y;
    int j, k;
    x = 4; y = 1;
    for(; *s; s++) for(j = 0; j < 4; j++) { const char *p = strchr(r[j], *s); if(!p) continue; k = p - r[j];
        while(y != j) { appuyer("bas"); y = (y + 1) % 4; } while(x != k) { appuyer("droite"); x = (x + 1) % 10; } appuyer("croix"); break; }
}
static void profilsDuCompte(void) {
    int i;
    { FILE *d = fopen(LANCEUR "/client_microsoft.txt", "w"); if(d) { fputs("00000000-1111-2222-3333-444444444444\n", d); fclose(d); } }
    compteInit(LANCEUR); compteEtape = 0; accueilAvec(2); appuyer("croix"); attendre(300); photo("jouer_sans_compte");
    verifier(strstr(ecranOu(), "parametres") != NULL && strstr(ecranOu(), "Connectez une fois") != NULL, "Jouer mène au compte");
    ecranTouche("croix"); attendre(100); usleep(100000); attendre(100); compteEtape = 1; patienter("compte, tache 0"); attendre(200); photo("compte_connecte");
    appuyer("croix"); photo("comptes_vide"); verifier(!strncmp(ecranOu(), "comptes, 1/3 « Famille_1 »", 26), "page du compte sans profil");
    verifier(aller("hors ligne"), "ajouter"); appuyer("croix"); photo("profil_clavier"); taperNom("alex_2"); photo("profil_saisi"); appuyer("triangle"); attendre(200);
    verifier(strstr(ecranOu(), "actif alex_2") != NULL, "profil ajouté et actif");
    verifier(aller("hors ligne"), "ajouter"); appuyer("croix"); taperNom("bob"); appuyer("triangle"); attendre(200);
    verifier(aller("hors ligne"), "ajouter"); appuyer("croix"); taperNom("bob"); appuyer("triangle"); photo("profil_refus"); verifier(!strncmp(ecranOu(), "clavier « bob »", 15), "nom déjà pris : le clavier reste"); appuyer("rond");
    for(i = 0; i < 8 && !strstr(ecranOu(), "« alex_2 »"); i++) appuyer("bas");
    appuyer("croix"); photo("comptes_deux_profils"); verifier(strstr(ecranOu(), "comptes, 2/5 « alex_2 »") != NULL && strstr(ecranOu(), "actif alex_2") != NULL, "choisir");
    appuyer("bas"); appuyer("carre"); photo("profil_retirer"); verifier(strstr(ecranOu(), "retirer le profil ?, choix « non »") != NULL, "confirmation"); appuyer("croix");
    verifier(strstr(ecranOu(), "comptes, 3/5 « bob »") != NULL, "annulé");
    appuyer("carre"); appuyer("droite"); appuyer("croix"); attendre(200); verifier(strstr(ecranOu(), "/4 ") != NULL, "profil retiré");
    verifier(aller("Se déconnecter"), "se déconnecter"); appuyer("croix"); photo("deconnexion"); verifier(strstr(ecranOu(), "se déconnecter ?") != NULL, "confirmation"); appuyer("rond");
    appuyer("rond"); appuyer("rond"); verifier(!strncmp(ecranOu(), "instances", 9), "retour à l'accueil");
    ecranTouche("croix"); for(i = 0; i < 200 && dessiner() != 1; i++) usleep(1000); verifier(i < 200, "avec un compte, Jouer lance");
    compteOublier(); compteEtape = 0; unlink(LANCEUR "/client_microsoft.txt"); compteInit(LANCEUR);
}
#define ID "Minecraft 1.8.9 Forge"
static void versMoi(void) { int i; for(i = 0; i < 4 && !strstr(ecranOu(), "« " ID " »"); i++) appuyer("droite"); }
static void poserPartie(void) {
    FILE *d;
    int i;
    if(system("mkdir -p build/lanceur_essais/racine/meta 'build/lanceur_essais/racine/instances/" ID "/.minecraft/mods' " MAJ_RACINE)) verifier(0, "racine");
    if((d = fopen(LANCEUR "/instances/" ID "/mmc-pack.json", "w"))) { fputs("{\"components\":[{\"uid\":\"net.minecraft\",\"version\":\"1.8.9\"},{\"uid\":\"net.minecraftforge\",\"version\":\"11.15.1.2318\"}]}", d); fclose(d); }
    if((d = fopen(LANCEUR "/lancement.args", "w"))) { fprintf(d, "-Duser.dir=%s/instances/%s/.minecraft\n", LANCEUR, ID); fclose(d); }
    if((d = fopen(MAJ_RACINE "/journal.1.txt", "w"))) { fputs("jvm: suspension par exception\ngfx: image 16.6 ms\natelier: java x\n", d); for(i = 0; i < 300; i++) fputs("gfx: image 28.5 ms, Mesa\n", d); fclose(d); }
    if((d = fopen(LANCEUR "/meta/compat.json", "w"))) { fputs("{\"format\":1,\"maj\":\"2026-12-24\",\"e\":["
        "{\"t\":\"mod\",\"src\":\"communaute\",\"niv\":4,\"id\":\"AAAAAAAA\",\"v\":\"CCCCCCCC\",\"mc\":\"1.8.9\",\"ch\":\"forge\",\"n\":12,\"ips\":34,\"l\":\"01.00\",\"d\":\"2026-12-20\"},"
        "{\"t\":\"modpack\",\"src\":\"emulateur\",\"niv\":3,\"id\":\"AAAAAAAA\",\"v\":\"BBBBBBBB\",\"mc\":\"1.20.1\",\"ch\":\"fabric\",\"n\":1,\"ips\":0,\"l\":\"01.00\",\"d\":\"2026-12-20\"},"
        "{\"t\":\"version\",\"src\":\"emulateur\",\"niv\":2,\"mc\":\"1.16.4\",\"ch\":\"forge\",\"n\":1,\"ips\":0,\"l\":\"01.00\",\"d\":\"2026-12-20\"}]}", d); fclose(d); }
}
static void partage(void) {
    int i;
    poserPartie();
    accueilAvec(3); appuyer("options"); verifier(aller("Partage"), "réglage du partage"); photo("partage_reglage_coupe"); verifier(strstr(ecranOu(), "Partage coupé") != NULL, "coupé par défaut");
    appuyer("croix"); photo("partage_reglage_actif"); verifier(strstr(ecranOu(), "Partage activé") != NULL && access(MAJ_RACINE "/mesurer", F_OK) == 0, "allumé, mesures posées"); appuyer("rond");
    accueilAvec(3); photo("partage_accueil_sans_banderole"); attendre(500); versMoi(); appuyer("carre"); attendre(300); photo("instance_banderole"); verifier(strstr(ecranOu(), ", banderole") != NULL && strstr(ecranOu(), "« Jouer »") != NULL, "banderole, Jouer garde le curseur");
    appuyer("triangle"); photo("partage_detail"); verifier(!strncmp(ecranOu(), "partage, avis 0", 15) && !strstr(ecranOu(), "qr 0"), "détail et QR");
    appuyer("gauche"); appuyer("gauche"); appuyer("carre"); photo("partage_detail_avis"); verifier(!strncmp(ecranOu(), "partage, avis 4, réglages 1", strlen("partage, avis 4, réglages 1")), "avis et réglages");
    appuyer("rond"); verifier(strstr(ecranOu(), ", banderole") != NULL, "retour : la banderole attend");
    appuyer("triangle"); appuyer("triangle"); photo("partage_refuse"); verifier(!strstr(ecranOu(), ", banderole"), "refusé"); appuyer("rond");
    versMoi(); appuyer("carre"); attendre(300); photo("instance_sans_banderole"); verifier(!strstr(ecranOu(), ", banderole"), "elle ne revient pas"); appuyer("rond");
    avecCompat = 1; accueilAvec(3); attendre(300); versMoi(); versMods(); appuyer("croix"); attendre(300); photo("fiche_compat_mod");
    appuyer("rond"); appuyer("rond"); appuyer("rond"); appuyer("r2"); attendre(300); appuyer("croix"); attendre(300); photo("fiche_compat_modpack"); avecCompat = 0;
    accueilAvec(3); attendre(300); appuyer("l2"); attendre(300); for(i = 0; i < 4; i++) appuyer("bas"); photo("versions_shadps4");
    accueilAvec(3); appuyer("options"); verifier(aller("Partage"), "réglage"); appuyer("croix"); verifier(access(MAJ_RACINE "/mesurer", F_OK) != 0, "coupé, mesures retirées"); appuyer("rond");
    if(system("rm -rf build/lanceur_essais/racine/instances build/lanceur_essais/racine/lancement.args build/lanceur_essais/racine/meta/compat.json build/lanceur_essais/racine/meta/partage.txt " MAJ_RACINE "/journal.1.txt")) {}
}

/* réglages du jeu et réglages avancés d'une instance */
static void poserReglages(void) {
    FILE *d;
    poserPartie();
    if((d = fopen(LANCEUR "/instances/" ID "/.minecraft/options.txt", "w"))) { fputs("invertYMouse:false\nmouseSensitivity:0.5\nfov:0.0\ngamma:0.0\nrenderDistance:8\nguiScale:0\nparticles:1\nbobView:true\nmaxFps:60\nfancyGraphics:false\nao:1\nrenderClouds:false\nenableVsync:true\nmipmapLevels:4\nentityShadows:false\nkey_key.attack:-100\nsoundCategory_master:1.0\nsoundCategory_music:1.0\n", d); fclose(d); }
    if(system("rm -rf build/lanceur_essais/plug; mkdir -p build/lanceur_essais/plug/data/GoldHEN/plugins; : > build/lanceur_essais/plug/data/GoldHEN/plugins/frame_logger.prx; : > build/lanceur_essais/plug/data/GoldHEN/plugins/gnmscale.prx; printf '[default]\\n/data/GoldHEN/plugins/afr.prx\\n' > build/lanceur_essais/plug/data/GoldHEN/plugins.ini")) verifier(0, "plugins");
    setenv("ATELIER_RACINE", "build/lanceur_essais/plug", 1);
}
static void finReglages(void) { unsetenv("ATELIER_RACINE"); if(system("rm -rf build/lanceur_essais/plug build/lanceur_essais/racine/instances build/lanceur_essais/racine/lancement.args build/lanceur_essais/racine/meta/plugins_base.txt " MAJ_RACINE "/journal.1.txt")) {} }
static int dansFichier(const char *f, const char *s) { char t[4096]; FILE *d = fopen(f, "r"); int n; if(!d) return 0; n = fread(t, 1, sizeof(t) - 1, d); t[n] = 0; fclose(d); return strstr(t, s) != NULL; }
static void reglagesInstance(void) {
    const char *O = LANCEUR "/instances/" ID "/.minecraft/options.txt";
    poserReglages(); accueilAvec(3); versMoi(); appuyer("carre");
    verifier(aller("Réglages du jeu"), "réglages du jeu"); photo("instance_reglages"); appuyer("croix"); photo("reglages_jeu"); verifier(!strncmp(ecranOu(), "reglages du jeu, 1/", 19), "page du jeu");
    verifier(aller("Distance d'affichage"), "distance"); appuyer("droite"); photo("reglages_jeu_change"); verifier(dansFichier(O, "renderDistance:9\n") && dansFichier(O, "key_key.attack:-100\n"), "distance changée, le reste gardé");
    appuyer("r1"); photo("reglages_jeu_son"); appuyer("carre"); verifier(dansFichier(O, "renderDistance:8\n"), "valeurs conseillées"); photo("reglages_jeu_conseilles");
    appuyer("rond"); verifier(strstr(ecranOu(), "Réglages du jeu") != NULL, "retour sur la même ligne");
    verifier(aller("Réglages avancés"), "réglages avancés"); appuyer("croix"); photo("reglages_avances"); verifier(strstr(ecranOu(), "valeur Automatique") != NULL, "automatique au départ");
    appuyer("droite"); photo("reglages_moteur"); verifier(strstr(ecranOu(), "valeur HalfBaked") != NULL, "moteur Atelier"); appuyer("droite"); verifier(strstr(ecranOu(), "valeur Automatique") != NULL, "1.8.9 : pas de Mesa");
    appuyer("bas"); appuyer("droite"); photo("reglages_memoire"); appuyer("bas"); appuyer("croix"); photo("reglages_plugin"); verifier(strstr(ecranOu(), "valeur Oui") != NULL, "plugin choisi");
    appuyer("rond"); while(!strstr(ecranOu(), "« Jouer »")) appuyer("haut"); appuyer("croix"); photo("reglages_rouvrir"); verifier(strstr(ecranOu(), "rouvrez-la") != NULL, "plugin changé : rouvrir l'application");
    appuyer("croix"); attendre(300); verifier(strstr(ecranOu(), "rouvrez-la") == NULL, "ensuite, la partie se lance");
    finReglages();
}

/* bannière de partage, compte et profils : les mêmes pages dans chaque langue, sans lire leurs libellés */
static void tourneeNouvelles(int l) {
    char n[64];
#define P(quoi) (snprintf(n, sizeof(n), "%02d_%s", l, quoi), photo(n))
    poserReglages(); accueilAvec(3); versMoi(); appuyer("carre"); for(int k = 0; k < 5; k++) appuyer("bas");
    P("46_ligne_jeu"); appuyer("croix"); P("47_reglages_image"); for(int k = 0; k < 3; k++) appuyer("bas"); P("48_graphismes"); appuyer("r1"); P("49_reglages_bas"); appuyer("rond");
    appuyer("bas"); appuyer("croix"); P("50_avances"); appuyer("bas"); P("51_memoire"); appuyer("bas"); P("52_plugin"); appuyer("croix"); appuyer("rond"); while(!strstr(ecranOu(), "1/9")) appuyer("haut"); appuyer("croix"); P("53_rouvrir"); finReglages();
    poserPartie(); partageRegler(LANCEUR, 1);
    accueilAvec(3); attendre(500); versMoi(); appuyer("carre"); attendre(300); P("40_banderole"); appuyer("triangle"); P("41_detail"); appuyer("rond"); appuyer("rond");
    partageRegler(LANCEUR, 0);
    if(system("rm -rf build/lanceur_essais/racine/instances build/lanceur_essais/racine/lancement.args build/lanceur_essais/racine/meta/compat.json build/lanceur_essais/racine/meta/partage.txt " MAJ_RACINE "/journal.1.txt")) {}
    { FILE *d = fopen(LANCEUR "/client_microsoft.txt", "w"); if(d) { fputs("00000000-1111-2222-3333-444444444444\n", d); fclose(d); } }
    compteInit(LANCEUR); compteEtape = 0; accueilAvec(2); appuyer("croix"); attendre(300); P("42_jouer_sans_compte");
    ecranTouche("croix"); attendre(100); usleep(100000); attendre(100); compteEtape = 1; patienter("compte, tache 0"); attendre(200); profilAjouter("alex_2"); appuyer("croix");
    attendre(200); P("43_comptes");
    appuyer("bas"); appuyer("carre"); P("44_retirer"); appuyer("rond"); appuyer("bas"); appuyer("bas"); appuyer("croix"); P("45_deconnexion"); appuyer("rond"); appuyer("rond"); appuyer("rond");
    compteOublier(); compteEtape = 0; unlink(LANCEUR "/client_microsoft.txt"); compteInit(LANCEUR);
#undef P
}

int main(int c, char **a) {
    int i;
    if(c > 2) { dossier = a[1]; setvbuf(stdout, NULL, _IOLBF, 0); accueilAvec(0); for(i = 0; i < L_NB; i++) { int k, ici = c < 4; for(k = 3; k < c; k++) if(atoi(a[k]) == i) ici = 1; if(ici) { tournee(i); tourneeNouvelles(i); } } langueChoisir(-1); printf("%d faute(s)\n", fautes); return fautes != 0; }
    dossier = c > 1 ? a[1] : "."; setvbuf(stdout, NULL, _IOLBF, 0);
    accueilAvec(0); photo("accueil_0"); verifier(!strncmp(ecranOu(), "instances, 1/2 « Nouvelle instance »", 36), "accueil vide");
    /* versions, chargeurs */
    appuyer("croix"); photo("versions"); verifier(strstr(ecranOu(), "versions, 1/12 « 1.8.9 »") != NULL, "versions");
    appuyer("bas"); appuyer("bas"); appuyer("bas"); appuyer("bas"); photo("versions_non_essayee");
    appuyer("r1"); appuyer("haut"); appuyer("rond");
    appuyer("croix"); appuyer("croix"); photo("chargeurs"); verifier(strstr(ecranOu(), "chargeurs, 1/4 « Forge »") != NULL, "chargeurs");
    appuyer("rond"); verifier(!strncmp(ecranOu(), "versions, 1/", 12), "retour aux versions"); appuyer("rond");
    accueilAvec(1); photo("accueil_1");
    /* version Debug : invisible sans ses fichiers, puis le réglage */
    { int avant = redemarrages;
      accueilAvec(1); appuyer("options"); appuyer("haut"); verifier(strstr(ecranOu(), "stockage") != NULL, "pas de version Debug : pas de réglage"); appuyer("rond");
      if(system("mkdir -p " MAJ_RACINE "/debug && echo x > " MAJ_RACINE "/debug/nouveau.elf")) verifier(0, "dossier debug");
      accueilAvec(1); appuyer("options"); appuyer("haut"); photo("debug_coupee"); verifier(strstr(ecranOu(), "Version Debug coupée") != NULL, "réglage Debug");
      appuyer("croix"); photo("debug_active"); verifier(strstr(ecranOu(), "Version Debug active") != NULL && redemarrages == avant + 1, "Debug lancée");
      appuyer("croix"); verifier(strstr(ecranOu(), "Version Debug coupée") != NULL && redemarrages == avant + 2, "retour à la version normale"); appuyer("rond");
      if(system("rm -r " MAJ_RACINE "/debug")) verifier(0, "nettoyage"); redemarrages = avant; }
    accueilAvec(20); photo("accueil_20");
    for(i = 0; i < 9; i++) appuyer("droite");
    photo("accueil_20_milieu");
    appuyer("haut"); verifier(strstr(ecranOu(), "instances, 6/20") != NULL, "haut change de rangée");
    appuyer("bas"); verifier(strstr(ecranOu(), "instances, 10/20") != NULL, "bas change de rangée");
    for(i = 0; i < 10; i++) appuyer("droite");
    photo("accueil_20_fin"); verifier(strstr(ecranOu(), "20/20 « ") != NULL, "dernière carte");
    appuyer("droite"); verifier(strstr(ecranOu(), "instances, 1/20") != NULL, "tour complet");
    /* transition au milieu */
    ecranTouche("droite"); horloge += 16667; dessiner(); horloge += 33000; photo("accueil_transition"); attendre(300);
    /* stick horizontal tenu : un pas, puis répétition */
    accueilAvec(20); stickX = 255; dessiner(); verifier(strstr(ecranOu(), "instances, 2/20") != NULL, "stick droit");
    attendre(350); verifier(strstr(ecranOu(), "instances, 2/20") != NULL, "pas de répétition trop tôt"); attendre(300); verifier(strstr(ecranOu(), "instances, 2/20") == NULL, "répétition"); stickX = 128; attendre(100);
    /* nom long, options, suppression */
    accueilAvec(20); for(i = 0; i < 25 && !strstr(ecranOu(), "Une instance au nom"); i++) appuyer("droite"); photo("accueil_nom_long");
    appuyer("carre"); photo("options_nom_long"); verifier(!strncmp(ecranOu(), "options, 1/9 « Jouer »", 22), "options");
    appuyer("haut"); photo("options_supprimer");
    appuyer("croix"); photo("suppression"); verifier(strstr(ecranOu(), "choix « Annuler »") != NULL, "Annuler par défaut");
    appuyer("croix"); verifier(!strncmp(ecranOu(), "options, 9/9", 12), "Annuler ne supprime pas"); verifier(ninst == 20, "rien d'effacé");
    appuyer("croix"); appuyer("droite"); photo("suppression_choisie"); appuyer("rond"); verifier(ninst == 20, "Rond annule");
    appuyer("croix"); appuyer("droite"); appuyer("croix"); attendre(200); photo("supprimee"); verifier(ninst == 19 && strstr(ecranOu(), "Instance supprimée") != NULL, "suppression");
    /* mods */
    accueilAvec(3); appuyer("droite"); versMods(); photo("mods"); verifier(!strncmp(ecranOu(), "mods, 1/30", 10), "mods");
    appuyer("bas"); appuyer("bas"); appuyer("bas"); photo("mods_nom_long");
    ecranTouche("bas"); dessiner(); horloge += 25000; photo("mods_transition"); attendre(300);
    for(i = 0; i < 12; i++) appuyer("bas");
    photo("mods_defile");
    appuyer("r1"); attendre(200); photo("mods_page2");
    appuyer("triangle"); for(i = 0; i < 3; i++) appuyer("croix");
    photo("clavier");
    appuyer("triangle"); attendre(200); photo("mods_recherche");
    appuyer("triangle"); for(i = 0; i < 6; i++) appuyer("carre"); appuyer("gauche"); appuyer("gauche"); appuyer("gauche"); appuyer("croix"); appuyer("croix"); appuyer("croix"); appuyer("triangle"); attendre(200);
    photo("aucun_resultat"); verifier(strstr(ecranOu(), "mods, 1/0") != NULL, "recherche sans résultat");
    appuyer("triangle"); for(i = 0; i < 6; i++) appuyer("carre"); appuyer("triangle"); attendre(200);
    appuyer("carre"); attendre(200); photo("installes"); appuyer("bas"); appuyer("bas"); photo("installes_eteint");
    appuyer("haut"); appuyer("haut"); appuyer("triangle"); attendre(200); verifier(!strncmp(ecranOu(), "fiche,", 6), "fiche depuis les installés"); appuyer("rond"); attendre(200); verifier(!strncmp(ecranOu(), "presents,", 9), "retour aux installés");
    appuyer("rond"); attendre(200); verifier(!strncmp(ecranOu(), "mods,", 5), "retour aux mods");
    /* catégorie et tri */
    appuyer("droite"); appuyer("droite"); appuyer("options"); attendre(200); photo("mods_filtre"); verifier(!strncmp(ecranOu(), "mods, 1/30", 10), "filtre");
    /* la fiche */
    deja = 0; appuyer("croix"); attendre(200); photo("fiche"); verifier(strstr(ecranOu(), "etat 1, installe 0") != NULL, "fiche ouverte");
    appuyer("bas"); appuyer("bas"); appuyer("bas"); photo("fiche_defilee"); verifier(strstr(ecranOu(), "ligne 6/") != NULL || strstr(ecranOu(), "ligne 5/") != NULL || strstr(ecranOu(), "ligne 4/") != NULL, "défilement");
    for(i = 0; i < 30; i++) appuyer("bas"); photo("fiche_fin");
    appuyer("r1"); photo("galerie"); appuyer("droite"); photo("galerie_2"); verifier(strstr(ecranOu(), "image 2/4") != NULL, "image suivante");
    appuyer("triangle"); photo("galerie_grande"); appuyer("rond"); verifier(!strncmp(ecranOu(), "fiche,", 6), "Rond referme la grande image");
    appuyer("r1"); photo("fiche_details"); appuyer("r1");
    lent = 1; ecranTouche("croix"); attendre(300); photo("telechargement_mod"); lent = 0; attendre(300); photo("fiche_installee"); verifier(strstr(ecranOu(), "installe 1") != NULL, "installé");
    appuyer("croix"); photo("fiche_eteinte"); verifier(strstr(ecranOu(), "installe 2") != NULL, "éteint");
    appuyer("carre"); photo("retirer"); verifier(strstr(ecranOu(), "choix « Annuler »") != NULL, "Annuler par défaut"); appuyer("droite"); appuyer("croix"); photo("retire"); verifier(strstr(ecranOu(), "installe 0") != NULL && !deja, "retiré");
    appuyer("rond"); attendre(200); verifier(!strncmp(ecranOu(), "mods, 1/", 8), "retour à la liste");
    /* sans avertissement, six dépendances, description très longue */
    deja = 0; eteint = 0;
    longue = 1; appuyer("bas"); appuyer("croix"); attendre(300); photo("fiche_dependances"); appuyer("r2"); appuyer("r2"); appuyer("r2"); photo("fiche_tres_longue"); longue = 0; appuyer("rond");
    /* fiche : en chargement, puis sans réseau */
    lent = 1; ecranTouche("croix"); attendre(300); photo("fiche_attente"); appuyer("rond"); verifier(!strncmp(ecranOu(), "mods,", 5), "Rond pendant le chargement");
    ecranTouche("bas"); dessiner(); ecranTouche("croix"); attendre(100); lent = 0; attendre(500); photo("fiche_apres_attente"); verifier(strstr(ecranOu(), "etat 1") != NULL && strstr(ecranOu(), "JourneyMap") != NULL, "la bonne fiche après une fiche quittée"); appuyer("rond");
    echec = 1; hors_ligne = 1; appuyer("croix"); attendre(300); photo("fiche_sans_reseau"); verifier(strstr(ecranOu(), "etat -1") != NULL, "sans réseau"); echec = 0; hors_ligne = 0; appuyer("rond");
    /* sans icônes, puis images refusées sans réseau */
    sansIcones = 1; appuyer("options"); attendre(200); photo("mods_sans_icones"); appuyer("croix"); attendre(200); photo("fiche_sans_images"); appuyer("r1"); photo("galerie_vide"); appuyer("rond"); sansIcones = 0;
    appuyer("triangle"); for(i = 0; i < 10; i++) appuyer("carre"); appuyer("rond"); appuyer("rond"); appuyer("rond"); verifier(!strncmp(ecranOu(), "instances", 9), "retour accueil");
    /* mods sans chargeur, puis erreur */
    accueilAvec(20); for(i = 0; i < 25 && !strstr(ecranOu(), "« Survie »"); i++) appuyer("droite"); appuyer("carre"); photo("sans_chargeur"); verifier(strstr(ecranOu(), "options, 1/6") != NULL, "Vanilla : pas de mods"); appuyer("rond");
    accueilAvec(0); echec = 1; appuyer("croix"); attendre(300); photo("erreur"); echec = 0; verifier(!strncmp(ecranOu(), "instances", 9), "erreur ramène à l'accueil");
    accueilAvec(1); appuyer("r2"); attendre(300); photo("modpacks");
    appuyer("croix"); attendre(300); photo("fiche_modpack"); lent = 1; ecranTouche("croix"); attendre(300); photo("telechargement_pack"); lent = 0; attendre(300);
    /* paramètres : les trois états de GnmScale, sur une racine d'essai */
    {
        static const char *const R = "build/lanceur_essais/greffon_ecran";
        if(system("rm -rf build/lanceur_essais/greffon_ecran; mkdir -p build/lanceur_essais/greffon_ecran/data/pkg")) verifier(0, "racine");
        setenv("ATELIER_RACINE", R, 1);
        accueilAvec(2); appuyer("options"); photo("parametres_absent"); verifier(strstr(ecranOu(), "pas installé") != NULL, "greffon absent");
        appuyer("croix"); verifier(strstr(ecranOu(), "pas installé") != NULL, "rien à activer");
        if(system(": > build/lanceur_essais/greffon_ecran/data/pkg/IV0000-GNMS00001_00-GNMSCALE00000000.pkg")) verifier(0, "pkg");
        appuyer("triangle"); photo("parametres_pkg");
        if(system("cd build/lanceur_essais/greffon_ecran/data && mkdir -p GnmScale GoldHEN/plugins && : > GoldHEN/plugins/gnmscale_plugin.prx")) verifier(0, "plugin");
        appuyer("triangle"); photo("parametres_coupe"); verifier(strstr(ecranOu(), "installé, coupé") != NULL, "coupé");
        appuyer("croix"); photo("parametres_actif"); verifier(strstr(ecranOu(), "installé, actif") != NULL, "activé");
        appuyer("croix"); verifier(strstr(ecranOu(), "installé, coupé") != NULL, "recoupé");
        appuyer("rond"); verifier(!strncmp(ecranOu(), "instances", 9), "retour des paramètres"); unsetenv("ATELIER_RACINE");
    }
    outils();
    accueilAvec(2); appuyer("options"); verifier(aller("deux"), "écran partagé dans les paramètres"); photo("deux_non"); appuyer("croix"); photo("deux_oui"); verifier(duoTous == 1 && strstr(ecranOu(), "deux") != NULL, "écran partagé pour toutes, curseur en place"); appuyer("rond");
    /* mise à jour : bandeau, paramètres, installation, puis la question de redémarrage */
    accueilAvec(2); appuyer("options"); appuyer("bas"); photo("maj_aucune"); verifier(strstr(ecranOu(), "Mise à jour , état 0") != NULL, "entrée toujours là"); appuyer("rond");
    fausse.etat = MAJ_NOUVELLE; fausse.taille = 38L << 20; snprintf(fausse.version, sizeof(fausse.version), "01.01");
    snprintf(fausse.notes, sizeof(fausse.notes), "Manette mieux réglée, écran partagé plus stable, et quelques corrections pour les modpacks qui demandaient trop de mémoire au démarrage.");
    accueilAvec(2); photo("maj_bandeau");
    appuyer("options"); photo("maj_disponible"); verifier(strstr(ecranOu(), "01.01, état 1, auto 1") != NULL, "mise à jour choisie d'office");
    appuyer("carre"); verifier(strstr(ecranOu(), "auto 0") != NULL, "automatique coupé"); photo("maj_manuelle");
    fausse.recu = 0; appuyer("croix"); photo("maj_encours"); verifier(strstr(ecranOu(), "verrouillée, état 2, sortie 0") != NULL, "téléchargement : écran verrouillé");
    { static const char *const touches[] = { "rond", "croix", "options", "triangle", "carre", "haut", "bas", "gauche", "droite" }; unsigned k;
      for(k = 0; k < sizeof(touches) / sizeof(*touches); k++) appuyer(touches[k]);
      verifier(strstr(ecranOu(), "verrouillée, état 2") != NULL && !redemarrages, "aucun bouton ne sort de la mise à jour"); }
    fausse.recu = fausse.taille / 2; attendre(20000); fausse.recu += 1000; attendre(20000); verifier(strstr(ecranOu(), "sortie 0") != NULL, "lente mais vivante : toujours verrouillée");
    attendre(12000); photo("maj_figee"); verifier(strstr(ecranOu(), "sortie 1") != NULL, "plus rien depuis 30 s : sortie proposée");
    fausse.recu += 1000; attendre(100); verifier(strstr(ecranOu(), "sortie 0") != NULL, "ça repart : sortie retirée"); attendre(31000);
    appuyer("rond"); verifier(arrets == 1 && strstr(ecranOu(), "verrouillée") == NULL, "reportée : l'écran est rendu");
    fausse.etat = MAJ_NOUVELLE; attendre(200); verifier(libreVu == 0, "reportée : pas relancée d'office");
    appuyer("croix"); verifier(strstr(ecranOu(), "verrouillée, état 2") != NULL && (attendre(50), libreVu == 1), "redemandée à la main : verrouillée de nouveau");
    fausse.etat = MAJ_NOUVELLE; snprintf(fausse.erreur, sizeof(fausse.erreur), "Pas assez de place libre : il faut 180 Mo."); attendre(100); photo("maj_erreur"); verifier(strstr(ecranOu(), "verrouillée") == NULL, "erreur : l'écran est rendu");
    fausse.erreur[0] = 0; fausse.ratee = 1; attendre(100); photo("maj_ratee"); fausse.ratee = 0;
    appuyer("rond"); fausse.etat = MAJ_PRETE; attendre(400); photo("maj_question"); verifier(strstr(ecranOu(), "redémarrer ?, choix « Plus tard »") != NULL, "question");
    appuyer("croix"); verifier(!redemarrages && !strncmp(ecranOu(), "instances", 9), "Plus tard ne redémarre pas");
    attendre(300); verifier(!strncmp(ecranOu(), "instances", 9), "pas redemandé"); photo("maj_prete_bandeau");
    appuyer("options"); photo("maj_prete"); appuyer("croix"); verifier(redemarrages == 1, "redémarrage demandé");
    fausse.etat = MAJ_RIEN; appuyer("rond");
    /* tout est reçu : « redémarrage » s'affiche, puis l'application repart ; si le système refuse, l'accueil revient, sans boucle */
    for(i = 0; i < 2; i++) {
        accueilAvec(2); redemarrages = 0; fausse.automatique = i; fausse.etat = MAJ_ENCOURS; fausse.recu = fausse.taille; attendre(100);
        fausse.etat = MAJ_PRETE; attendre(500); if(i) photo("maj_redemarre"); appuyer("rond"); verifier(!redemarrages && strstr(ecranOu(), "verrouillée, état 3") != NULL, "reçue : verrouillée jusqu'au redémarrage");
        attendre(3000); verifier(redemarrages == 1, "reçue : redémarre seule"); attendre(10000); verifier(redemarrages == 1 && !strncmp(ecranOu(), "instances", 9), "refus du système : accueil rendu, une seule demande");
        fausse.etat = MAJ_RIEN; attendre(100);
    }
    /* réglage automatique : aucune question, redémarrage quand la manette est au repos */
    appuyer("haut"); redemarrages = 0; fausse.automatique = 1; fausse.etat = MAJ_PRETE; attendre(3000); verifier(!redemarrages && strstr(ecranOu(), "redémarrer ?") == NULL, "automatique : pas de question");
    appuyer("droite"); attendre(3500); verifier(!redemarrages, "manette en main : attend"); attendre(4000); verifier(redemarrages == 1, "automatique : redémarre au repos");
    attendre(8000); verifier(redemarrages == 1, "une seule fois"); fausse.automatique = 0; fausse.etat = MAJ_RIEN;
    /* mods conseillés : proposés une fois au lancement, puis dans les options */
    accueilAvec(2); lent = 0; conseilsDits = 0; appuyer("croix"); attendre(300); photo("conseils"); verifier(!strncmp(ecranOu(), "conseils, 1/5 « Installer et jouer »", 38), "proposés au lancement");
    appuyer("bas"); appuyer("bas"); photo("conseils_mod"); appuyer("croix"); photo("conseils_decoche"); verifier(!strncmp(ecranOu(), "conseils, 3/5", 13) && !conseilsDits, "un mod se décoche");
    appuyer("rond"); verifier(!strncmp(ecranOu(), "options,", 8), "Rond : retour aux options");
    conseilsNb = 0; appuyer("haut"); { int q; for(q = 0; q < 12 && !strstr(ecranOu(), "« Mods conseillés »"); q++) appuyer("bas"); verifier(q < 12, "dans les options"); } photo("conseils_options"); appuyer("croix"); attendre(300); photo("conseils_rien"); verifier(!strncmp(ecranOu(), "options,", 8) && conseilsDits, "rien à ajouter"); conseilsNb = 3;
    accueilAvec(2);
    /* jouer : annuler puis réussir ; la texture est rendue */
    accueilAvec(2); lent = 1; ecranTouche("croix"); attendre(300); photo("telechargement_jeu"); appuyer("rond"); lent = 0; attendre(300);
    lent = 0; ecranTouche("croix"); for(i = 0; i < 200 && dessiner() != 1; i++) usleep(1000); verifier(i < 200 && textures == 0 && !strcmp(args, "essai.args"), "lancement et texture rendue");
    preparation();
    accueilNeuf();
    sections();
    choixDeLangue();
    profilsDuCompte();
    partage();
    reglagesInstance();

    printf("%d faute(s), %d images\n", fautes, images);
    return fautes != 0;
}
