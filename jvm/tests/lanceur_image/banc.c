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
#include "gfx.h"
#include "https.h"
#include "images.h"
#include "langues.h"
#include "maj.h"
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
static int sansIcones;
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
void majTour(int libre, int jeu) { (void)libre; (void)jeu; }
void majArreter(void) {}
void majVoir(MajVue *v) { *v = fausse; }
void majAutomatique(int oui) { fausse.automatique = oui; }
int majOccupe(void) { return 0; }
int majRedemarrerSeul(void) { return fausse.etat == MAJ_PRETE; }
void redemarrer(void) { redemarrages++; }

/* ---- scénario ---- */
static const char *dossier;
static char args[600];
static int dessiner(void) { horloge += 16667; return ecranImage("192.168.100.200", args, sizeof(args)); }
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
    accueilAvec(3); appuyer("carre"); P("07_options"); appuyer("bas"); appuyer("bas"); appuyer("bas"); appuyer("croix"); P("08_suppression"); appuyer("droite"); appuyer("croix"); attendre(200); P("09_supprimee");
    accueilAvec(3); appuyer("droite"); appuyer("triangle"); attendre(200); P("10_mods"); appuyer("triangle"); P("11_clavier"); appuyer("rond");
    appuyer("croix"); attendre(200); P("12_fiche"); appuyer("r1"); P("13_galerie"); appuyer("r1"); P("14_details"); appuyer("r1");
    lent = 1; ecranTouche("croix"); attendre(300); P("15_telechargement"); lent = 0; attendre(300); appuyer("carre"); P("16_retirer"); appuyer("rond"); appuyer("rond");
    accueilAvec(2); setenv("ATELIER_RACINE", R, 1); if(system("rm -rf build/lanceur_essais/greffon_ecran; mkdir -p build/lanceur_essais/greffon_ecran/data/pkg")) verifier(0, "racine");
    appuyer("options"); P("17_gnmscale_absent");
    if(system("cd build/lanceur_essais/greffon_ecran/data && mkdir -p GnmScale GoldHEN/plugins && : > GoldHEN/plugins/gnmscale_plugin.prx")) verifier(0, "plugin");
    appuyer("triangle"); appuyer("croix"); P("18_gnmscale_actif");
    fausse.etat = MAJ_NOUVELLE; appuyer("bas"); P("19_maj"); appuyer("bas"); P("20_langue"); appuyer("croix"); P("21_langues"); appuyer("rond"); appuyer("rond"); unsetenv("ATELIER_RACINE");
    fausse.etat = MAJ_PRETE; attendre(400); P("22_question"); appuyer("croix"); fausse.etat = MAJ_RIEN;
    echec = 1; accueilAvec(0); appuyer("croix"); attendre(300); P("23_erreur"); echec = 0;
#undef P
}
static void choixDeLangue(void) {       /* par la manette : Paramètres, Langue, puis le retour à l'automatique */
    fausse.etat = MAJ_RIEN; accueilAvec(1); appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("croix");
    verifier(strstr(ecranOu(), "langues, choix 0") != NULL, "liste des langues, automatique d'abord"); appuyer("bas"); appuyer("droite"); appuyer("croix");
    verifier(strstr(ecranOu(), "Langue « English », choisie 1") != NULL && !strcmp(_T("Jouer"), "Play"), "anglais choisi");
    accueilAvec(1); verifier(langue() == L_EN, "le choix est gardé");
    appuyer("options"); appuyer("bas"); appuyer("bas"); appuyer("croix"); appuyer("gauche"); appuyer("gauche"); appuyer("croix");
    verifier(langue() == L_FR && langueChoisie() == -1, "retour à la langue de la console");
}
int main(int c, char **a) {
    int i;
    if(c > 2) { dossier = a[1]; setvbuf(stdout, NULL, _IOLBF, 0); accueilAvec(0); for(i = 0; i < L_NB; i++) { int k, ici = c < 4; for(k = 3; k < c; k++) if(atoi(a[k]) == i) ici = 1; if(ici) tournee(i); } langueChoisir(-1); printf("%d faute(s)\n", fautes); return fautes != 0; }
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
      accueilAvec(1); appuyer("options"); appuyer("haut"); verifier(strstr(ecranOu(), "Langue") != NULL, "pas de version Debug : pas de réglage"); appuyer("rond");
      if(system("mkdir -p " MAJ_RACINE "/debug && echo x > " MAJ_RACINE "/debug/nouveau.elf")) verifier(0, "dossier debug");
      accueilAvec(1); appuyer("options"); appuyer("haut"); photo("debug_coupee"); verifier(strstr(ecranOu(), "Version Debug coupée") != NULL, "réglage Debug");
      appuyer("croix"); photo("debug_active"); verifier(strstr(ecranOu(), "Version Debug active") != NULL && redemarrages == avant + 1, "Debug lancée");
      appuyer("croix"); verifier(strstr(ecranOu(), "Version Debug coupée") != NULL && redemarrages == avant + 2, "retour à la version normale"); appuyer("rond");
      if(system("rm -r " MAJ_RACINE "/debug")) verifier(0, "nettoyage"); redemarrages = avant; }
    accueilAvec(20); photo("accueil_20");
    for(i = 0; i < 9; i++) appuyer("droite");
    photo("accueil_20_milieu");
    appuyer("haut"); verifier(strstr(ecranOu(), "instances, 9/22") != NULL, "haut change de carte");
    appuyer("bas"); verifier(strstr(ecranOu(), "instances, 10/22") != NULL, "bas change de carte");
    for(i = 0; i < 12; i++) appuyer("droite");
    photo("accueil_20_fin"); verifier(strstr(ecranOu(), "22/22 « Modpacks »") != NULL, "dernière carte");
    appuyer("droite"); verifier(strstr(ecranOu(), "instances, 1/22") != NULL, "tour complet");
    /* transition au milieu */
    ecranTouche("droite"); horloge += 16667; dessiner(); horloge += 33000; photo("accueil_transition"); attendre(300);
    /* stick horizontal tenu : un pas, puis répétition */
    accueilAvec(20); stickX = 255; dessiner(); verifier(strstr(ecranOu(), "instances, 2/22") != NULL, "stick droit");
    attendre(350); verifier(strstr(ecranOu(), "instances, 2/22") != NULL, "pas de répétition trop tôt"); attendre(300); verifier(strstr(ecranOu(), "instances, 2/22") == NULL, "répétition"); stickX = 128; attendre(100);
    /* nom long, options, suppression */
    accueilAvec(20); for(i = 0; i < 25 && !strstr(ecranOu(), "Une instance au nom"); i++) appuyer("droite"); photo("accueil_nom_long");
    appuyer("carre"); photo("options_nom_long"); verifier(!strncmp(ecranOu(), "options, 1/4 « Jouer »", 22), "options");
    appuyer("bas"); appuyer("bas"); appuyer("bas"); photo("options_supprimer");
    appuyer("croix"); photo("suppression"); verifier(strstr(ecranOu(), "choix « Annuler »") != NULL, "Annuler par défaut");
    appuyer("croix"); verifier(!strncmp(ecranOu(), "options, 4/4", 12), "Annuler ne supprime pas"); verifier(ninst == 20, "rien d'effacé");
    appuyer("croix"); appuyer("droite"); photo("suppression_choisie"); appuyer("rond"); verifier(ninst == 20, "Rond annule");
    appuyer("croix"); appuyer("droite"); appuyer("croix"); attendre(200); photo("supprimee"); verifier(ninst == 19 && strstr(ecranOu(), "Instance supprimée") != NULL, "suppression");
    /* mods */
    accueilAvec(3); appuyer("droite"); appuyer("triangle"); attendre(200); photo("mods"); verifier(!strncmp(ecranOu(), "mods, 1/30", 10), "mods");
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
    appuyer("droite"); appuyer("droite"); appuyer("r2"); attendre(200); photo("mods_filtre"); verifier(!strncmp(ecranOu(), "mods, 1/30", 10), "filtre");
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
    sansIcones = 1; appuyer("r2"); attendre(200); photo("mods_sans_icones"); appuyer("croix"); attendre(200); photo("fiche_sans_images"); appuyer("r1"); photo("galerie_vide"); appuyer("rond"); sansIcones = 0;
    appuyer("triangle"); for(i = 0; i < 10; i++) appuyer("carre"); appuyer("rond"); appuyer("rond"); verifier(!strncmp(ecranOu(), "instances", 9), "retour accueil");
    /* mods sans chargeur, puis erreur */
    accueilAvec(20); for(i = 0; i < 25 && !strstr(ecranOu(), "« Survie »"); i++) appuyer("droite"); appuyer("triangle"); photo("sans_chargeur");
    accueilAvec(0); echec = 1; appuyer("croix"); attendre(300); photo("erreur"); echec = 0; verifier(!strncmp(ecranOu(), "instances", 9), "erreur ramène à l'accueil");
    accueilAvec(1); appuyer("droite"); appuyer("droite"); appuyer("croix"); attendre(300); photo("modpacks");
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
    /* mise à jour : bandeau, paramètres, installation, puis la question de redémarrage */
    accueilAvec(2); appuyer("options"); appuyer("bas"); photo("maj_aucune"); verifier(strstr(ecranOu(), "Mise à jour , état 0") != NULL, "entrée toujours là"); appuyer("rond");
    fausse.etat = MAJ_NOUVELLE; fausse.taille = 38L << 20; snprintf(fausse.version, sizeof(fausse.version), "01.01");
    snprintf(fausse.notes, sizeof(fausse.notes), "Manette mieux réglée, écran partagé plus stable, et quelques corrections pour les modpacks qui demandaient trop de mémoire au démarrage.");
    accueilAvec(2); photo("maj_bandeau");
    appuyer("options"); photo("maj_disponible"); verifier(strstr(ecranOu(), "01.01, état 1, auto 1") != NULL, "mise à jour choisie d'office");
    appuyer("carre"); verifier(strstr(ecranOu(), "auto 0") != NULL, "automatique coupé"); photo("maj_manuelle");
    appuyer("croix"); photo("maj_encours"); verifier(strstr(ecranOu(), "état 2") != NULL, "téléchargement");
    fausse.etat = MAJ_NOUVELLE; snprintf(fausse.erreur, sizeof(fausse.erreur), "Pas assez de place libre : il faut 180 Mo."); attendre(100); photo("maj_erreur");
    fausse.erreur[0] = 0; fausse.ratee = 1; attendre(100); photo("maj_ratee"); fausse.ratee = 0;
    appuyer("rond"); fausse.etat = MAJ_PRETE; attendre(400); photo("maj_question"); verifier(strstr(ecranOu(), "redémarrer ?, choix « Plus tard »") != NULL, "question");
    appuyer("croix"); verifier(!redemarrages && !strncmp(ecranOu(), "instances", 9), "Plus tard ne redémarre pas");
    attendre(300); verifier(!strncmp(ecranOu(), "instances", 9), "pas redemandé"); photo("maj_prete_bandeau");
    appuyer("options"); photo("maj_prete"); appuyer("croix"); verifier(redemarrages == 1, "redémarrage demandé");
    fausse.etat = MAJ_RIEN; appuyer("rond");
    /* réglage automatique : aucune question, redémarrage quand la manette est au repos */
    redemarrages = 0; fausse.automatique = 1; fausse.etat = MAJ_PRETE; attendre(3000); verifier(!redemarrages && strstr(ecranOu(), "redémarrer ?") == NULL, "automatique : pas de question");
    appuyer("droite"); attendre(3500); verifier(!redemarrages, "manette en main : attend"); attendre(4000); verifier(redemarrages == 1, "automatique : redémarre au repos");
    attendre(8000); verifier(redemarrages == 1, "une seule fois"); fausse.automatique = 0; fausse.etat = MAJ_RIEN;
    /* jouer : annuler puis réussir ; la texture est rendue */
    accueilAvec(2); lent = 1; ecranTouche("croix"); attendre(300); photo("telechargement_jeu"); appuyer("rond"); lent = 0; attendre(300);
    lent = 0; ecranTouche("croix"); for(i = 0; i < 200 && dessiner() != 1; i++) usleep(1000); verifier(i < 200 && textures == 0 && !strcmp(args, "essai.args"), "lancement et texture rendue");
    choixDeLangue();
    printf("%d faute(s), %d images\n", fautes, images);
    return fautes != 0;
}
