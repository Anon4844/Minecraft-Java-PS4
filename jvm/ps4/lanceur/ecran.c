/* L'écran du launcher, à la manette. Les demandes au réseau passent par un second fil : l'image ne se fige jamais.
 * Accueil : les instances en grille (ou en carrousel). Catalogues et fiche d'instance : liste à gauche, détail à droite.
 * Mods et modpacks : lignes avec icône, puis une fiche complète. Les images de Modrinth viennent de images.c ;
 * tant qu'elles manquent, et partout ailleurs, tout est dessiné ici (rectangles et police). */
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "coeur.h"
#include "compte.h"
#include "compat.h"
#include "ecran.h"
#include "gfx.h"
#include "greffon.h"
#include "images.h"
#include "langues.h"
#include "partage.h"
#include "bascule.h"
#include "maj.h"
#include "options_jeu.h"
#include "reglages.h"
#include "texte.h"
#include "police.h"
#include "version.h"

int padLire(int v[5]);
unsigned long sceKernelGetProcessTime(void);
int sceSystemServiceParamGetInt(int quoi, int *valeur);

enum { HAUT = 0x10, DROITE = 0x20, BAS = 0x40, GAUCHE = 0x80, L1 = 0x400, R1 = 0x800, TRIANGLE = 0x1000, ROND = 0x2000, CROIX = 0x4000, CARRE = 0x8000, L2 = 0x100, R2 = 0x200, REGLAGES = 0x8 };      /* REGLAGES : la touche OPTIONS */
enum { INSTANCES, VERSIONS, CHARGEURS, MODS, PRESENTS, PACKS, OPTIONS, FICHE, PARAMETRES, VERIF, COMPTES, REGLAGES_JEU, REGLAGES_AVANCES, CONSEILS, PAGES };

#define FOND 0xFF1C1814u        /* couleurs : A B V R */
#define PANNEAU 0xFF2B2520u
#define RELIEF 0xFF3A332Cu
#define VERT 0xFF63C25Au
#define CLAIR 0xFFF2F0EEu
#define GRIS 0xFFB4AEA8u
#define ROUGE 0xFF6A6AF0u
#define MAXI 400
#define VUES 7                  /* lignes d'une liste */
#define RANGEES 5               /* lignes d'une liste de mods */
#define LISTE_Y 104
#define LIGNE_PAS 68
#define CARTE 200               /* accueil : côté d'une carte, choisie, et écart */
#define GRANDE 256
#define ECART 22
#define DUREE_PAGE 130000       /* transitions, en microsecondes */
#define DUREE_CARTE 120000
#define DUREE_LIGNE 80000

static int tex, page = INSTANCES, choix[PAGES], haut[PAGES], nb[PAGES], debutMods;
static char recherche[48], saisie[48]; static int clavier, tx, ty;      /* clavier à l'écran : ouvert, touche choisie */
static char eteints[200];               /* leurs noms, pour le dialogue 9 */
static int confirmer, confChoix;        /* dialogue de suppression : ouvert, 0 = Annuler */
static int retourMods = INSTANCES, retourPresents = MODS;
static Ligne listes[PAGES][MAXI];
static Ligne fiche;                     /* l'instance ouverte : mods et options */
/* L'accueil : toutes les instances ; listes[INSTANCES] n'a que celles que la recherche garde (les deux cartes de départ s'il n'y en a aucune). */
static Ligne toutes[MAXI]; static int ntoutes;
static char filtre[48];                 /* la recherche par nom */
static int carrousel;                   /* la présentation choisie, gardée dans presentation.txt ; grille sinon */
static float defilG; static unsigned long defilT;      /* défilement de la grille */
static int rangeeHaute;                 /* première rangée visible */
#define SPECIALE(l) (!(l)->id[0])       /* « Nouvelle instance » (extra 1) ou « Modpacks » (extra 2) */
#define COLS 4
#define PAGE_G 12                       /* 3 rangées de 4 */
static char instance[128], instanceNom[128], minecraft[64], message[480];
static int messageRouge;
static int dialogueLangue, curseurLangue;       /* le choix de la langue : ouvert ; 0 = automatique, sinon la langue + 1 */
static int muet;                                /* dessiner pour mesurer : rien ne sort */
static float tailleRole = 28, ecartRole = 34;
/* les réglages du launcher : une ligne par réglage à gauche, son détail à droite */
static Greffon greffon;
static MajVue mv;                       /* la mise à jour, telle que maj.c la voit à cette image */
static int majAnnoncee;                 /* « redémarrer maintenant ? » n'est demandé qu'une fois */
/* Pendant une mise à jour l'écran est verrouillé : 1 téléchargement, 2 tout est reçu, on redémarre. */
static int majVerrou, majReportee;      /* reportée : la personne a préféré continuer sans, jusqu'à la prochaine ouverture */
static long majRecuVu; static unsigned long majRecuDepuis, majFinie;
#define MAJ_FIGEE 30000000ul            /* sans rien recevoir : on propose de sortir, une box coupée ne doit pas bloquer le jeu */
static const char *racineEssai(void) { const char *r = getenv("ATELIER_RACINE"); return r ? r : ""; }    /* essais : un autre /data */
/* la fiche d'un mod ou d'un modpack */
enum { DESCRIPTION, GALERIE, DETAILS, ONGLETS };
#define LIGNES_MAX 1500
typedef struct { const char *s; short n; char genre, marque; } Trait;     /* une ligne de la description, déjà coupée à la largeur */
static Fiche mf, mfNeuve;
static int mfEtat, mfOnglet, mfHaut, mfImage, mfGrand, retourFiche = MODS;
static Trait traits[LIGNES_MAX]; static int ntraits;
static int tri = TRI_TELECHARGEMENTS, categorie;    /* filtres des catalogues */
static const char *const nomsTri[] = { "Téléchargements", "Pertinence", "Récents" };
static const char *const categoriesMods[][2] = { { "", "Toutes" }, { "optimization", "Optimisation" }, { "utility", "Utilitaires" }, { "library", "Bibliothèques" }, { "adventure", "Aventure" },
    { "technology", "Technologie" }, { "magic", "Magie" }, { "decoration", "Décoration" }, { "worldgen", "Génération du monde" }, { "mobs", "Créatures" }, { "equipment", "Équipement" },
    { "food", "Nourriture" }, { "storage", "Rangement" }, { "game-mechanics", "Mécaniques" }, { "management", "Gestion" }, { "transportation", "Transport" } };
static const char *const categoriesPacks[][2] = { { "", "Toutes" }, { "adventure", "Aventure" }, { "technology", "Technologie" }, { "magic", "Magie" }, { "quests", "Quêtes" },
    { "optimization", "Optimisation" }, { "lightweight", "Légers" }, { "multiplayer", "Multijoueur" }, { "kitchen-sink", "Fourre-tout" }, { "challenging", "Difficiles" }, { "combat", "Combat" } };
#define NB_CAT_MODS 16
#define NB_CAT_PACKS 11
static const char *const categoriesShaders[][2] = { { "", "Toutes" }, { "potato", "Très légers" }, { "low", "Légers" }, { "medium", "Moyens" }, { "vanilla-like", "Style d'origine" },
    { "realistic", "Réalistes" }, { "semi-realistic", "Semi-réalistes" }, { "fantasy", "Fantastique" }, { "cartoon", "Dessin animé" } };
static const char *const categoriesRessources[][2] = { { "", "Toutes" }, { "vanilla-like", "Style d'origine" }, { "16x", "16x" }, { "32x", "32x" }, { "64x", "64x" },
    { "simplistic", "Simples" }, { "themed", "À thème" }, { "realistic", "Réalistes" }, { "tweaks", "Retouches" }, { "utility", "Utilitaires" } };
/* Le contenu d'une instance : des sections, changées par L2 et R2. Les trois premières sont les sortes de coeur.h. */
enum { SEC_PACKS = CONTENU_NB, SEC_VERIF, SECTIONS };
static const char *const nomsSection[SECTIONS] = { "Mods", "Shaders", "Packs de ressources", "Modpacks", "Vérification" };
static int sorte, dansContenu, vueInstalles, permis[SECTIONS], mfSorte;
#define MAJS 200
#define PROBLEMES 200
static MiseAJour majs[MAJS], majsNeuves[MAJS]; static int nmajs = -1, nmajsNeuves;      /* -1 : pas pu savoir */
static Probleme problemes[PROBLEMES], problemesNeufs[PROBLEMES]; static int nproblemes, nproblemesNeufs, horsLigne, horsLigneNeuf;
static int chargeurShaders, chargeurShadersNeuf;
static char majFichier[128], retirerFichier[128], retirerNom[128];
static unsigned long maintenant, pageDepuis, choixDepuis;
static int choixAvant;                  /* d'où vient la sélection, pour l'animation */

/* ---- dessin ---- */
#define SOMMETS 4000
static GfxVertex vx[SOMMETS]; static int nv;
static const float plan[16] = { 2/1280.f,0,0,0, 0,-2/720.f,0,0, 0,0,1,0, -1,1,0,1 };
static float voile = 1, decal;          /* transition : opacité et décalage de ce qui est dessiné */

static int courante;                    /* texture des sommets en attente ; 0 : les lettres */
static void vider(void) {
    GfxState s;
    if(nv == 0) return;
    gfxDefaults(&s);
    s.tex[0] = courante ? courante : tex; s.linear[0] = s.reduit[0] = 1; s.clamp[0][0] = s.clamp[0][1] = 1; s.blend = 1; s.src = 4; s.dst = 5; s.srca = 4; s.dsta = 5;
    gfxDraw(&s, GFX_QUADS, vx, nv, plan);
    nv = 0;
}
static unsigned opacite(unsigned c, float a) {
    if(a >= 1) return c;
    return (c & 0xFFFFFF) | (unsigned)((c >> 24) * (a < 0 ? 0 : a)) << 24;
}
/* k < 1 : vers le noir ; k > 1 : vers le blanc. */
static unsigned teinte(unsigned c, float k) {
    unsigned r = c & 0xFF000000u;
    int i;
    for(i = 0; i < 24; i += 8) {
        float v = c >> i & 0xFF;
        v = k <= 1 ? v * k : v + (255 - v) * (k - 1);
        r |= (unsigned)v << i;
    }
    return r;
}
static void quad4(const float p[8], float u0, float v0, float u1, float v1, const unsigned c[4]) {
    int i;
    if(muet) return;
    if(nv + 4 > SOMMETS) vider();
    for(i = 0; i < 4; i++) {
        GfxVertex *q = &vx[nv++];
        unsigned k = opacite(c[i], voile);
        memset(q, 0, sizeof(*q));
        q->x = p[2 * i] + decal; q->y = p[2 * i + 1]; memcpy(q->c, &k, 4);
        q->u = i == 1 || i == 2 ? u1 : u0; q->v = i >= 2 ? v1 : v0;
    }
}
#define PLEIN_U ((LETTRE_L - 2.f) / LETTRE_L)        /* coin de l'image rempli de blanc */
#define PLEIN_V ((LETTRE_TEX_H - 2.f) / LETTRE_TEX_H)
static void forme(const float p[8], unsigned c) {
    unsigned q[4] = { c, c, c, c };
    quad4(p, PLEIN_U, PLEIN_V, PLEIN_U, PLEIN_V, q);
}
static void rect(float x, float y, float w, float h, unsigned c) {
    float p[8] = { x, y, x + w, y, x + w, y + h, x, y + h };
    forme(p, c);
}
static void degrade(float x, float y, float w, float h, unsigned en_haut, unsigned en_bas) {
    float p[8] = { x, y, x + w, y, x + w, y + h, x, y + h };
    unsigned q[4] = { en_haut, en_haut, en_bas, en_bas };
    quad4(p, PLEIN_U, PLEIN_V, PLEIN_U, PLEIN_V, q);
}
static void contour(float x, float y, float w, float h, float e, unsigned c) {
    rect(x, y, w, e, c); rect(x, y + h - e, w, e, c);
    rect(x, y + e, e, h - 2 * e, c); rect(x + w - e, y + e, e, h - 2 * e, c);
}
static void triangle(float x0, float y0, float x1, float y1, float x2, float y2, unsigned c) {
    float p[8] = { x0, y0, x1, y1, x2, y2, x2, y2 };
    forme(p, c);
}
static void disque(float cx, float cy, float r, unsigned c) {
    int i;
    for(i = 0; i < 20; i++) triangle(cx, cy, cx + r * cosf(i * .31416f), cy + r * sinf(i * .31416f), cx + r * cosf((i + 1) * .31416f), cy + r * sinf((i + 1) * .31416f), c);
}
static void trait(float x0, float y0, float x1, float y1, float e, unsigned c) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy), a = -dy / l * e / 2, b = dx / l * e / 2;
    float p[8] = { x0 + a, y0 + b, x1 + a, y1 + b, x1 - a, y1 - b, x0 - a, y0 - b };
    forme(p, c);
}

/* ---- texte ---- */
static int signe(const char **s) {          /* UTF-8 */
    const unsigned char *p = (const unsigned char *)*s;
    int c = *p, n = c < 0x80 ? 0 : c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if(n) c &= 0x3F >> n;
    for(p++; n > 0 && (*p & 0xC0) == 0x80; n--) c = c << 6 | (*p++ & 63);
    *s = (const char *)p;
    return c;
}
static const PageLettres *pageActive;      /* les signes propres à la langue (japonais, coréen, chinois) */
static const Lettre *chercher(const PageLettres *p, int c) {
    int a = 0, b = p ? p->n : 0;
    while(a < b) { int m = (a + b) / 2; if(p->lettres[m].code < c) a = m + 1; else b = m; }
    return p && a < p->n && p->lettres[a].code == c ? &p->lettres[a] : NULL;
}
static const Lettre *lettre(int c) {       /* NULL : absent de l'image des lettres, omis */
    const Lettre *l = chercher(&pageBase, c);
    return l ? l : chercher(pageActive, c);
}
/* s est déjà dans l'ordre d'écriture. */
static float ecrire(float x, float y, float taille, unsigned c, float max, const char *s) {
    float k = taille / LETTRE_H, x0 = x, points = lettre(0x2026)->avance * k;
    int trop = 0;
    if(max > 0 && c != 0) trop = ecrire(0, 0, taille, 0, 0, s) > max;
    while(*s) {
        const Lettre *g = lettre(signe(&s));
        float w;
        if(g == NULL) continue;
        w = g->avance * k;
        if(trop && x + w + points > x0 + max) { x += ecrire(x, y, taille, c, 0, "\xE2\x80\xA6"); break; }
        if(c != 0) {
            float a = x - 2 * k, l = g->w * k, u = g->x, v = g->y;
            float bas = y + taille * LETTRE_CASE / LETTRE_H, p[8] = { a, y, a + l, y, a + l, bas, a, bas };
            unsigned q[4] = { c, c, c, c };
            quad4(p, u / LETTRE_L, v / LETTRE_TEX_H, (u + g->w) / LETTRE_L, (v + LETTRE_CASE) / LETTRE_TEX_H, q);
        }
        x += w;
    }
    return x - x0;
}
static int entier;                  /* texte() ne rétrécit pas avant de couper */
/* Renvoie la largeur. max > 0 : coupé avec « … » (hors français, d'abord un peu rétréci). c = 0 : mesure seulement. */
static float texte(float x, float y, float taille, unsigned c, float max, const char *s) {
    char v[1024], coupe[1024];
    const char *a = langueVisuel(s, v, sizeof(v));
    if(max > 0) {
        float w = ecrire(0, 0, taille, 0, 0, a);
        if(w > max && langue() != L_FR && !entier) { float k = max / w < .76f ? .76f : max / w * .999f; y += taille * (1 - k) / 2; taille *= k; w *= k; }
        if(w > max && a != s) {             /* en arabe, on coupe la fin de la lecture, pas le bout de la ligne */
            int n = strlen(s);
            do {
                for(n--; n > 0 && (s[n] & 0xC0) == 0x80; n--) ;
                snprintf(coupe, sizeof(coupe), "%.*s\xE2\x80\xA6", n, s);
                a = langueVisuel(coupe, v, sizeof(v));
            } while(n > 0 && ecrire(0, 0, taille, 0, 0, a) > max);
            max = 0;
        }
    }
    return ecrire(x, y, taille, c, max, a);
}
static float largeur(float taille, const char *s) { return texte(0, 0, taille, 0, 0, s); }
static void centre(float cx, float y, float taille, unsigned c, float max, const char *s) {
    float w = largeur(taille, s);
    if(max > 0 && w > max) w = max;
    texte(cx - w / 2, y, taille, c, max, s);
}
static void droite(float x, float y, float taille, unsigned c, const char *s) { texte(x - largeur(taille, s), y, taille, c, 0, s); }
/* Coupé aux mots sur au plus « lignes » lignes ; renvoie la hauteur prise. */
/* Chinois et japonais se coupent entre deux signes, sauf devant une ponctuation fermante ou après une ouvrante. */
static int coupable(const char *s, int j) {
    const char *a, *b = s + j;
    int avant, apres;
    if(!s[j] || s[j] == ' ') return s[j - 1] != ' ';
    if((s[j] & 0xC0) == 0x80) return 0;
    for(a = b - 1; a > s && (*a & 0xC0) == 0x80; a--) ;
    avant = signe(&a); apres = signe(&b);
#define SERRE(c) (((c) >= 0x3000 && (c) < 0xAC00) || ((c) >= 0xFF00 && (c) < 0xFFA0))
    if(!SERRE(avant) && !SERRE(apres)) return 0;
    if(apres == 0x3001 || apres == 0x3002 || apres == 0x300D || apres == 0x30FC || apres == 0xFF01 || apres == 0xFF09 || apres == 0xFF0C || apres == 0xFF1A || apres == 0xFF1F) return 0;
    return avant != 0x300C && avant != 0xFF08;
}
/* Les octets de la première ligne ; 0 : même le premier mot ne tient pas. */
static int couper(const char *s, float taille, float w, char l[400]) {
    int j, pris = 0;
    for(j = 1; s[j - 1] && j < 400; j++) {
        if(!coupable(s, j)) continue;
        memcpy(l, s, j); l[j] = 0;
        if(largeur(taille, l) > w) break;
        pris = j;
    }
    return pris;
}
static float paragraphe(float x, float y, float taille, unsigned c, float w, int lignes, const char *s) {
    char l[400];
    int n = 0, total = 0, essai;
    float pas;
    for(essai = 0; essai < 4; essai++, taille *= .92f) {      /* les phrases traduites sont plus longues : un peu plus petit avant de couper */
        const char *p = s;
        for(total = 0; *p && total <= lignes; total++) {
            int pris = couper(p, taille, w, l);
            if(!pris) { total = lignes + 1; break; }
            for(p += pris; *p == ' '; p++) ;
        }
        if(total <= lignes || langue() == L_FR || essai == 3) break;
    }
    pas = taille * 1.2f;
    while(*s && n < lignes) {
        int pris = couper(s, taille, w, l), fin = pris == 0 || (n == lignes - 1 && s[pris]);
        float dx = 0;
        if(!fin) { memcpy(l, s, pris); l[pris] = 0; }
        if(langue() == L_AR && total > 1) { dx = w - largeur(taille, fin ? s : l); if(dx < 0) dx = 0; }     /* un texte arabe de plusieurs lignes s'aligne à droite */
        texte(x + dx, y + n * pas, taille, c, fin ? w : 0, fin ? s : l);
        n++;
        if(fin) break;
        for(s += pris; *s == ' '; s++) ;
    }
    return n * pas;
}

/* ---- boutons ---- */
/* Le signe de la manette dans un rond sombre, centré en (cx, cy). */
static void signeBouton(float cx, float cy, int b) {
    const float r = 7;
    unsigned c = b == CROIX ? 0xFFE8B27Cu : b == ROND ? 0xFF7A7AF2u : b == TRIANGLE ? 0xFFA8D66Au : 0xFFDE9AE8u;
    int i;
    disque(cx, cy, 15, 0xFF100D0Bu);
    if(b == CROIX) { trait(cx - 6, cy - 6, cx + 6, cy + 6, 3, c); trait(cx - 6, cy + 6, cx + 6, cy - 6, 3, c); }
    else if(b == CARRE) contour(cx - 7, cy - 7, 14, 14, 3, c);
    else if(b == TRIANGLE) { trait(cx, cy - 9, cx + 8, cy + 5, 3, c); trait(cx + 9, cy + 5, cx - 9, cy + 5, 3, c); trait(cx - 8, cy + 5, cx, cy - 9, 3, c); }
    else for(i = 0; i < 16; i++) trait(cx + r * cosf(i * .3927f), cy + r * sinf(i * .3927f), cx + r * cosf((i + 1.1f) * .3927f), cy + r * sinf((i + 1.1f) * .3927f), 3, c);
}
static void flecheG(float x, float y, float t, unsigned c) { triangle(x, y, x + t, y - t, x + t, y + t, c); }
static void flecheD(float x, float y, float t, unsigned c) { triangle(x, y, x - t, y - t, x - t, y + t, c); }
/* Dessin du bouton puis son rôle ; renvoie où continuer. */
static float bouton(float x, float y, int b, const char *role) {
    if(b == L2) {
        rect(x, y + 3, 36, 26, RELIEF); centre(x + 18, y + 4, 24, CLAIR, 0, "L2");
        x += 44;
    } else if(b == L1 || b == (L2 | R2)) {
        rect(x, y + 3, 36, 26, RELIEF); centre(x + 18, y + 4, 24, CLAIR, 0, b == L1 ? "L1" : "L2");
        rect(x + 40, y + 3, 36, 26, RELIEF); centre(x + 58, y + 4, 24, CLAIR, 0, b == L1 ? "R1" : "R2");
        x += 84;
    } else if(b == REGLAGES) {
        rect(x, y + 3, 112, 26, RELIEF); centre(x + 56, y + 4, 24, CLAIR, 0, "OPTIONS");
        x += 122;
    } else if(b == R2 || b == R1) {
        rect(x, y + 3, 36, 26, RELIEF); centre(x + 18, y + 4, 24, CLAIR, 0, b == R1 ? "R1" : "R2");
        x += 44;

    } else if(b & (GAUCHE | DROITE)) {
        disque(x + 15, y + 16, 15, 0xFF100D0Bu); flecheG(x + 6, y + 16, 7, CLAIR); flecheD(x + 24, y + 16, 7, CLAIR);
        x += 40;
    } else { signeBouton(x + 15, y + 16, b); x += 40; }
    return x + texte(x, y + 1 + (28 - tailleRole) / 2, tailleRole, CLAIR, 0, role) + ecartRole;
}
/* Action de l'accueil, en grand. */
static float action(float x, float y, int b, const char *role, int principale) {
    float w = 78 + largeur(30, role);
    rect(x, y, w, 50, principale ? VERT : RELIEF);
    signeBouton(x + 29, y + 25, b);
    texte(x + 56, y + 9, 30, principale ? FOND : CLAIR, 0, role);
    return x + w + 16;
}
static float actionLargeur(const char *role) { return 78 + largeur(30, role) + 16; }

/* ---- illustrations : un relief de blocs en vue isométrique, couleurs selon le chargeur ---- */
typedef struct { unsigned ciel, sol, dessus, flanc; } Theme;
static const Theme themes[] = {                     /* A B V R */
    { 0xFF8A6238u, 0xFF3C2C1Eu, 0xFF4CB06Au, 0xFF436086u },    /* origine : herbe et terre */
    { 0xFF38507Cu, 0xFF181C2Cu, 0xFF3A8AD6u, 0xFF6A625Eu },    /* Forge : braise et pierre */
    { 0xFF54687Au, 0xFF24282Cu, 0xFF94C4D6u, 0xFF567A96u },    /* Fabric : sable */
    { 0xFF704858u, 0xFF342228u, 0xFFD67AA4u, 0xFF7C465Cu },    /* Quilt : violet */
    { 0xFF7A6A2Eu, 0xFF302814u, 0xFFC8B048u, 0xFF6E5A46u },    /* turquoise */
    { 0xFF46468Cu, 0xFF1E1C34u, 0xFF5A60C8u, 0xFF464A66u },    /* rouge */
};
static unsigned hache(const char *s) { unsigned h = 2166136261u; while(*s) h = (h ^ (unsigned char)*s++) * 16777619u; return h; }
static const Theme *themeDe(const char *chargeur) {
    return &themes[strstr(chargeur, "Forge") ? 1 : strstr(chargeur, "Fabric") ? 2 : strstr(chargeur, "Quilt") ? 3 : 0];
}
/* cx : milieu ; y0 : sommet du sol plat au fond ; a : demi-largeur d'un bloc ; n x n colonnes. */
static void relief(float cx, float y0, float a, int n, unsigned graine, const Theme *t) {
    int s, i;
    for(s = 0; s <= 2 * n - 2; s++) for(i = s < n ? 0 : s - n + 1; i <= s && i < n; i++) {
        int j = s - i;
        unsigned g = (graine ^ (unsigned)(i * 73 + j * 151)) * 2654435761u;
        int h = (g >> 29) % 3 + (i + j < n - 1 && (g >> 20 & 1));
        float x = cx + (i - j) * a, y = y0 + s * a / 2 - h * a * .7f, H = h * a * .7f + a * .9f, f = a * .2f;
        float dessus[8] = { x, y - a / 2, x + a, y, x, y + a / 2, x - a, y };
        float gauche[8] = { x - a, y, x, y + a / 2, x, y + a / 2 + H, x - a, y + H };
        float dr[8] = { x, y + a / 2, x + a, y, x + a, y + H, x, y + a / 2 + H };
        float bordg[8] = { x - a, y, x, y + a / 2, x, y + a / 2 + f, x - a, y + f };
        float bordd[8] = { x, y + a / 2, x + a, y, x + a, y + f, x, y + a / 2 + f };
        float k = .92f + (g >> 8 & 15) / 100.f;
        forme(gauche, teinte(t->flanc, k * .82f)); forme(dr, teinte(t->flanc, k * .6f));
        forme(bordg, teinte(t->dessus, k * .78f)); forme(bordd, teinte(t->dessus, k * .58f));
        forme(dessus, teinte(t->dessus, k));
    }
}

/* ---- travail en arrière-plan ---- */
enum { RIEN, LIRE, CREER, JOUER, INSTALLER, PACK, SUPPRIMER, VOIR, METTRE_A_JOUR, REPARER, CONSEILLER, AJOUTER };
/* Les catégories de la section : champ 0 le nom de Modrinth, 1 le nôtre. */
static int nbCategories(void) {
    return page == PACKS ? NB_CAT_PACKS : sorte == CONTENU_SHADERS ? (int)(sizeof(categoriesShaders) / sizeof(*categoriesShaders))
         : sorte == CONTENU_RESSOURCES ? (int)(sizeof(categoriesRessources) / sizeof(*categoriesRessources)) : NB_CAT_MODS;
}
static const char *categorieDe(int s, int i, int champ) {
    return s == SEC_PACKS ? categoriesPacks[i][champ] : s == CONTENU_SHADERS ? categoriesShaders[i][champ] : s == CONTENU_RESSOURCES ? categoriesRessources[i][champ] : categoriesMods[i][champ];
}

static volatile int tache, finie, resultat;     /* le fil d'affichage ne touche pas à neuve[] tant que finie vaut 0 */
static int tachePage;
static Ligne neuve[MAXI];
static Ligne conseilles[8];                     /* mods conseillés ; installe : coché */
static int nconseilles, conseilsPuisJouer;
static char lancement[600], projet[128], projetNom[128], ideeUid[64], ideeVersion[128], tacheErreur[400];

static int chargeurs(Ligne *l) {            /* un choix par chargeur disponible, avec sa meilleure version */
    static const char *const u[][2] = { { "net.minecraftforge", "Forge" }, { "net.neoforged", "NeoForge" }, { "net.fabricmc.fabric-loader", "Fabric" }, { "org.quiltmc.quilt-loader", "Quilt" } };
    static Ligne v[MAXI];
    int i, k, m, n = 0;
    for(i = 0; i < 4; i++) {
        if((k = versionsChargeur(u[i][0], minecraft, v, MAXI)) <= 0) continue;
        for(m = 0; m < k && !v[m].extra; m++) ;
        if(m == k) m = 0;
        memset(&l[n], 0, sizeof(*l));
        snprintf(l[n].nom, sizeof(l[n].nom), "%s", u[i][1]); snprintf(l[n].id, sizeof(l[n].id), "%s", v[m].id);
        snprintf(l[n].detail, sizeof(l[n].detail), v[m].extra ? _T("Version %.60s, recommandée") : _T("Version %.60s"), v[m].id); l[n].extra = i + 1; n++;
    }
    memset(&l[n], 0, sizeof(*l)); snprintf(l[n].nom, sizeof(l[n].nom), "Vanilla"); snprintf(l[n].detail, sizeof(l[n].detail), "%s", _T("Le jeu d'origine"));
    return n + 1;
}
static char voulu[24], vouluAuteur[40];  /* la fiche demandée au fil */
static void *travail(void *a) {
    int n = 0;
    avance.erreur[0] = 0;
    switch(tache) {
        case LIRE:
            if(tachePage == VERSIONS) {
                n = versionsMinecraft(neuve, MAXI);
                if(n == 0) n = -1;
            } else if(tachePage == CHARGEURS) n = chargeurs(neuve);
            else if(tachePage == PACKS) n = packsChercher(recherche, tri, categoriesPacks[categorie][0], debutMods, neuve, 30);
            else if(tachePage == VERIF) n = nproblemesNeufs = modsVerifier(instance, problemesNeufs, PROBLEMES, &horsLigneNeuf);
            else {
                if(sorte == CONTENU_SHADERS) chargeurShadersNeuf = shadersChargeur(instance);
                if(tachePage == MODS) n = contenuChercher(instance, sorte, recherche, tri, categorieDe(sorte, categorie, 0), debutMods, neuve, 30);
                else {
                    contenuIdentifier(instance, sorte); avance.erreur[0] = 0;
                    n = contenuPresents(instance, sorte, neuve, MAXI);
                    nmajsNeuves = n > 0 ? contenuMisesAJour(instance, sorte, majsNeuves, MAJS) : 0;
                    nproblemesNeufs = sorte == CONTENU_MODS && n > 0 ? modsVerifier(instance, problemesNeufs, PROBLEMES, &horsLigneNeuf) : 0;
                    avance.erreur[0] = 0;
                }
            }
            break;
        case CREER: { char nom[140]; snprintf(nom, sizeof(nom), "Minecraft %s%s%s", minecraft, *ideeUid ? " " : "", strcmp(ideeUid, "net.minecraftforge") == 0 ? "Forge" : strcmp(ideeUid, "net.neoforged") == 0 ? "NeoForge" : strstr(ideeUid, "quilt") ? "Quilt" : *ideeUid ? "Fabric" : "");
            n = instanceCreer(nom, minecraft, ideeUid, ideeVersion, instance, sizeof(instance)); break; }
        case JOUER: n = instancePreparer(instance, "Joueur", lancement, sizeof(lancement)); break;
        case INSTALLER: n = contenuInstaller(instance, mfSorte, projet); if(n == 0) contenuIdentifier(instance, mfSorte); break;
        case VOIR: n = mfNeuve.pack ? ficheChercher(NULL, voulu, mfNeuve.auteur[0] ? vouluAuteur : NULL, &mfNeuve) : ficheContenu(instance, mfSorte, voulu, mfNeuve.auteur[0] ? vouluAuteur : NULL, &mfNeuve); break;
        case METTRE_A_JOUR: n = contenuMettreAJour(instance, sorte, majFichier[0] ? majFichier : NULL); break;
        case REPARER: {
            static char e[400];
            n = modsReparer(instance);
            snprintf(e, sizeof(e), "%s", avance.erreur);
            nproblemesNeufs = modsVerifier(instance, problemesNeufs, PROBLEMES, &horsLigneNeuf);
            snprintf(avance.erreur, sizeof(avance.erreur), "%s", n < 0 ? e : ""); break; }

        case CONSEILLER: n = modsConseilles(instance, neuve, 8); break;
        case AJOUTER: {                     /* un mod refusé n'empêche pas de jouer */
            int i;
            for(i = 0; i < nconseilles && !avance.arret; i++) if(conseilles[i].installe && contenuInstaller(instance, CONTENU_MODS, conseilles[i].projet) != 0) printf("launcher: %s refusé : %s\n", conseilles[i].nom, avance.erreur);
            contenuIdentifier(instance, CONTENU_MODS); avance.erreur[0] = 0;
            if(!avance.arret) n = instancePreparer(instance, "Joueur", lancement, sizeof(lancement)); else n = -1;
            break; }
        case PACK: n = packInstaller(projet, projetNom, instance, sizeof(instance)); break;
        case SUPPRIMER: n = instanceSupprimer(instance); break;
    }
    snprintf(tacheErreur, sizeof(tacheErreur), "%s", avance.erreur);
    resultat = n; __sync_synchronize(); finie = 1;
    return NULL;
}
static void demander(int quoi, int p) {
    pthread_t f;
    pthread_attr_t at;
    if(tache != RIEN) return;
    avance.arret = 0; avance.total = avance.faits = 0; avance.octets = avance.attendus = 0;
    snprintf(avance.etape, sizeof(avance.etape), "%s", quoi == JOUER ? _T("Préparation") : quoi == INSTALLER || quoi == PACK || quoi == AJOUTER ? _T("Installation") : quoi == CONSEILLER ? _T("Mods conseillés") : quoi == SUPPRIMER ? _T("Suppression")
             : quoi == METTRE_A_JOUR ? _T("Mises à jour") : quoi == REPARER ? _T("Réparation") : p == VERIF ? _T("Vérification des mods") : _T("Chargement"));

    tachePage = p; finie = 0; tache = quoi;
    pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 20); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if(pthread_create(&f, &at, travail, NULL) != 0) { tache = RIEN; snprintf(message, sizeof(message), "%s", _T("Plus de mémoire")); messageRouge = 1; }
    pthread_attr_destroy(&at);
}
static int parNom(const void *a, const void *b) { return strcmp(((const Ligne *)a)->nom, ((const Ligne *)b)->nom); }
static void entree(int p, const char *id, const char *nom, const char *detail) {
    Ligne *l = &listes[p][nb[p]++];
    memset(l, 0, sizeof(*l));
    snprintf(l->id, sizeof(l->id), "%s", id); snprintf(l->nom, sizeof(l->nom), "%s", nom); snprintf(l->detail, sizeof(l->detail), "%s", detail);
}
static void arriver(int p) { page = p; message[0] = 0; confirmer = 0; pageDepuis = maintenant; choixAvant = choix[p]; }
static int pageContenu(void) { return page == MODS || page == PRESENTS || page == VERIF || (page == PACKS && dansContenu); }
static int section(void) { return page == VERIF ? SEC_VERIF : page == PACKS ? SEC_PACKS : page == FICHE ? mfSorte : sorte; }
static void sectionsPermises(void) {
    int i;
    for(i = 0; i < CONTENU_NB; i++) permis[i] = contenuPermis(instance, i);
    permis[SEC_PACKS] = 1; permis[SEC_VERIF] = permis[CONTENU_MODS];
}

static void decouper(const Ligne *l, char *mc, char *chargeur);
/* ---- la recherche par nom ---- */
/* Minuscules sans accents, pour comparer : « Créatif été » se trouve avec « creatif ete ». */
static void plier(const char *s, char *o, int max) {
    /* U+00C0 à U+00FF puis U+0100 à U+017F, par paires majuscule, minuscule ; « . » : gardé tel quel. */
    static const char latin1[] = "aaaaaaaceeeeiiiidnooooo.ouuuuy..aaaaaaaceeeeiiiidnooooo.ouuuuy.y";
    static const char latinA[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiii..jjkk.llllllllllnnnnnnnnnoooooo..rrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
    int n = 0;
    while(*s && n < max - 5) {
        const char *d = s;
        int c = signe(&s);
        if(c >= 'A' && c <= 'Z') o[n++] = c + 32;
        else if(c < 0x80) o[n++] = c;
        else if(c == 0x152 || c == 0x153) { o[n++] = 'o'; o[n++] = 'e'; }
        else if(c == 0xC6 || c == 0xE6) { o[n++] = 'a'; o[n++] = 'e'; }
        else if(c == 0x2019) o[n++] = '\'';
        else if(c >= 0xC0 && c < 0x100 && latin1[c - 0xC0] != '.') o[n++] = latin1[c - 0xC0];
        else if(c >= 0x100 && c < 0x180 && latinA[c - 0x100] != '.') o[n++] = latinA[c - 0x100];
        else if(c >= 0x300 && c < 0x370) ;          /* accents détachés */
        else while(d < s && n < max - 1) o[n++] = *d++;
    }
    o[n] = 0;
}
/* Refait listes[INSTANCES] ; la sélection reste sur la même instance si elle est gardée. */
static void filtrer(void) {
    int p = INSTANCES, i, c = choix[p];
    char id[128] = "", q[64], n[200];
    if(c >= 0 && c < nb[p]) snprintf(id, sizeof(id), "%s", listes[p][c].id);
    nb[p] = 0;
    if(!ntoutes) {
        filtre[0] = 0;
        entree(p, "", _T("Nouvelle instance"), _T("Choisir une version de Minecraft et un chargeur de mods")); listes[p][0].extra = 1;
        entree(p, "", _T("Modpacks"), _T("Ensembles de mods prêts à jouer, sur Modrinth")); listes[p][1].extra = 2;
        if(c >= nb[p]) c = nb[p] - 1;
    } else {
        plier(filtre, q, sizeof(q));
        for(i = 0; i < ntoutes; i++) { plier(toutes[i].nom, n, sizeof(n)); if(strstr(n, q)) listes[p][nb[p]++] = toutes[i]; }
        for(i = 0; i < nb[p] && !(*id && strcmp(listes[p][i].id, id) == 0); i++) ;
        if(i < nb[p]) c = i; else if(*filtre || c >= nb[p]) c = *filtre || nb[p] == 0 ? 0 : nb[p] - 1;
    }
    choix[p] = choixAvant = c < 0 ? 0 : c;
}
static void presentationLire(void) {
    char t[24] = ""; FILE *f = fopen(LANCEUR "/presentation.txt", "rb");
    if(f) { if(!fgets(t, sizeof(t), f)) t[0] = 0; fclose(f); }
    carrousel = strncmp(t, "carrousel", 9) == 0;
}
static void presentationChoisir(int c) {
    FILE *f = fopen(LANCEUR "/presentation.txt", "wb");
    carrousel = c;
    if(!f) { snprintf(message, sizeof(message), "%s", _T("Impossible d'écrire : vérifiez la place libre de la console.")); messageRouge = 1; return; }
    fprintf(f, "%s\n", c ? "carrousel" : "grille"); fclose(f);
}
static void entreesOutils(int p);          /* outils.c */
static void banderoleLire(void);           /* ecran_partage.c */
static void ouvrirReglages(int p);          /* ecran_reglages.c */
static int pluginsPrets(void);
static int pourProfil, majuscules;          /* le clavier écrit le nom d'un profil hors ligne */
static int partageAllume;
/* Les mods conseillés : jouer avec, jouer sans, puis un mod par ligne, à cocher. */
static void ouvrirConseils(void) {
    int i;
    nb[CONSEILS] = 0;
    entree(CONSEILS, "avec", _T("Installer et jouer"), _T("Installe les mods cochés, puis lance le jeu."));
    entree(CONSEILS, "sans", _T("Jouer sans"), _T("Lance le jeu tel quel. Cette page reste dans les options de l'instance."));
    for(i = 0; i < nconseilles; i++) { entree(CONSEILS, conseilles[i].projet, conseilles[i].nom, _T(conseilles[i].detail)); listes[CONSEILS][i + 2].installe = conseilles[i].installe; }
    if(choix[CONSEILS] >= nb[CONSEILS]) choix[CONSEILS] = 0;
    choixAvant = choix[CONSEILS];
}
static void ouvrir(int p) {
    arriver(p);
    if(p == INSTANCES) {
        ntoutes = instances(toutes, MAXI);
        if(ntoutes < 0) ntoutes = 0;
        qsort(toutes, ntoutes, sizeof(Ligne), parNom);
        filtrer();
        defilG = -1;
    } else if(p == OPTIONS) {               /* le choix est gardé quand on revient des mods */
        nb[p] = 0;
        entree(p, "jouer", _T("Jouer"), _T("Télécharge ce qui manque, puis lance le jeu."));
        if(strchr(fiche.detail, ',')) {
            entree(p, "mods", _T("Ajouter des mods"), _T("Chercher sur Modrinth les mods faits pour cette version et ce chargeur."));
            entree(p, "presents", _T("Mods installés"), _T("Voir les mods de cette instance, les éteindre ou les rallumer."));
            entree(p, "shaders", _T("Shaders et packs de ressources"), _T("Chercher, installer et activer des shaders et des packs de ressources."));
            entree(p, "conseils", _T("Mods conseillés"), _T("Des mods légers qui aident la PS4 : mémoire, démarrage et images par seconde."));
            entree(p, "verifier", _T("Vérifier les mods"), _T("Dépendances manquantes, doublons et incompatibilités."));
        } else entree(p, "ressources", _T("Packs de ressources"), _T("Chercher, installer et activer des packs de ressources."));
        entree(p, "jeu", _T("Réglages du jeu"), _T("Image, son et confort, sans lancer le jeu."));
        entree(p, "avances", _T("Réglages avancés"), _T("Moteur graphique, mémoire et plugins de cette instance."));
        {
            char mc[32], ch[64];
            decouper(&fiche, mc, ch);
            if(duoPossible(mc, ch)) entree(p, "duo", duoActif(instance, ch) ? _T("Écran partagé : oui") : _T("Écran partagé : non"),
                                                   _T("À deux sur la même console : une fois le monde chargé, le joueur 2 allume sa manette et appuie sur OPTIONS."));
        }
        entree(p, "supprimer", _T("Supprimer l'instance"), _T("Efface l'instance, ses mondes, ses mods et ses réglages."));
        if(choix[p] >= nb[p]) choix[p] = 0;
        choixAvant = choix[p];
        banderoleLire();
    } else if(p == PARAMETRES) {
        nb[p] = 0;
        entree(p, "gnmscale", "GnmScale", _T("Greffon GoldHEN d'agrandissement et d'images intermédiaires."));
        entree(p, "maj", _T("Mise à jour"), _T("Les nouvelles versions du launcher."));
        entree(p, "langue", _T("Langue"), _T("La langue du launcher et du jeu, dans toutes les instances."));
        entree(p, "vue", _T("Présentation"), _T("La façon d'afficher vos instances sur l'accueil."));
        entree(p, "deux", duoDefaut() ? _T("Écran partagé : oui") : _T("Écran partagé : non"), _T("À deux sur la même console, avec Minecraft 1.7.10 à 1.21.1. Ce choix vaut pour toutes les instances ; chacune peut avoir le sien dans ses options."));
        entree(p, "partage", _T("Partage de compatibilité"), "");
        partageAllume = partageActif(LANCEUR);
        entreesOutils(p);
        if(debugPresent(MAJ_RACINE)) entree(p, "debug", "Version Debug", "Outils de développement et accès à distance.");
        choix[p] = choixAvant = mv.etat != MAJ_RIEN;       /* une mise à jour attend : on tombe dessus */
        greffonLire(racineEssai(), &greffon);
    } else if(p == REGLAGES_JEU || p == REGLAGES_AVANCES) ouvrirReglages(p);
    else if(p == CONSEILS) ouvrirConseils();
    else if(p == COMPTES) {
        char noms[PROFILS_MAX][17];
        Compte c;
        int i, n = profils(noms, PROFILS_MAX);
        compteLire(&c);
        nb[p] = 0;
        entree(p, "@", c.nom, _T("Le joueur 1 peut rejoindre les serveurs en ligne sous ce nom."));
        for(i = 0; i < n; i++) entree(p, noms[i], noms[i], _T("Profil hors ligne : en solo sous ce nom, sans réseau."));
        entree(p, "+", _T("Ajouter un profil hors ligne"), _T("Un autre nom de joueur, pour le solo sans réseau."));
        entree(p, "-", _T("Se déconnecter"), _T("Retire le compte de la console."));
        if(choix[p] >= nb[p]) choix[p] = 0;
        choixAvant = choix[p];
    } else {
        nb[p] = 0; choix[p] = haut[p] = choixAvant = 0;
        if(p == PRESENTS) { nmajs = -1; nproblemes = 0; vueInstalles = 1; } else if(p == MODS) vueInstalles = 0; else if(p == VERIF) nproblemes = 0;
        demander(LIRE, p);
    }
}
/* Page d'où l'on vient. */
static int precedente(int p) {
    return p == COMPTES ? PARAMETRES : p == REGLAGES_JEU || p == REGLAGES_AVANCES || p == CONSEILS ? OPTIONS : p == FICHE ? retourFiche : p == PRESENTS ? retourPresents : p == CHARGEURS ? VERSIONS : p == MODS || p == VERIF || (p == PACKS && dansContenu) ? retourMods : INSTANCES;
}
/* La section voisine : de -1 à 1, en sautant celles que l'instance n'a pas. La vue (catalogue ou installés) reste. */
static void allerSection(int s) {
    sectionsPermises();
    recherche[0] = 0; categorie = 0; debutMods = 0; tri = TRI_TELECHARGEMENTS;
    if(s == SEC_VERIF) ouvrir(VERIF);
    else if(s == SEC_PACKS) ouvrir(PACKS);
    else { sorte = s; ouvrir(vueInstalles ? PRESENTS : MODS); }
}
static void sectionVoisine(int sens) {
    int s = section();
    do s = (s + SECTIONS + sens) % SECTIONS; while(!permis[s]);
    allerSection(s);
}
/* La mise à jour ou le problème d'un fichier installé ; NULL : aucun. */
static const MiseAJour *majDe(const char *fichier) {
    int i;
    for(i = 0; i < nmajs; i++) if(strcmp(majs[i].fichier, fichier) == 0) return &majs[i];
    return NULL;
}
static const Probleme *problemeDe(const char *fichier) {
    int i;
    for(i = 0; i < nproblemes; i++) if(strcmp(problemes[i].fichier, fichier) == 0) return &problemes[i];
    return NULL;
}
static void relirePresents(void) {
    int c = choix[PRESENTS];
    nb[PRESENTS] = contenuPresents(instance, sorte, listes[PRESENTS], MAXI);
    choix[PRESENTS] = choixAvant = c < nb[PRESENTS] ? c : nb[PRESENTS] > 0 ? nb[PRESENTS] - 1 : 0;
}
static int basculer(const char *fichier) {
    MiseAJour *m = (MiseAJour *)majDe(fichier);
    char *p;
    if(contenuBasculer(instance, sorte, fichier) != 0) return -1;
    if(m) { if((p = strstr(m->fichier, ".disabled")) != NULL) *p = 0; else strncat(m->fichier, ".disabled", sizeof(m->fichier) - strlen(m->fichier) - 1); }
    nproblemes = 0;             /* ils ne valent plus : la section Vérification les recalcule */
    return 0;
}

/* La liste d'où l'on vient est gardée telle quelle ; les mods installés sont relus sur disque. */
static void quitterFiche(void) {
    int c;
    ficheLiberer(&mf); ntraits = 0;
    arriver(retourFiche);
    if(retourFiche == PRESENTS) relirePresents();
    else if(retourFiche == MODS && sorte == CONTENU_MODS) modsMarquer(instance, listes[MODS], nb[MODS]);
    else if(retourFiche == MODS) {
        static Ligne l[MAXI];
        int i, k, n = contenuPresents(instance, sorte, l, MAXI);
        for(i = 0; i < nb[MODS]; i++) { listes[MODS][i].installe = 0; for(k = 0; k < n; k++) if(strcmp(l[k].projet, listes[MODS][i].projet) == 0 && listes[MODS][i].installe != 1) listes[MODS][i].installe = l[k].installe; }
    } else if(retourFiche == VERIF) { c = choix[VERIF]; (void)c; demander(LIRE, VERIF); }
}

static void revenir(void) {
    int p, c;
    if(page == FICHE) { quitterFiche(); return; }
    p = precedente(page); c = choix[p];
    ouvrir(p);
    if(p == VERSIONS && c > 0) choix[p] = choixAvant = c;      /* la liste revient à la version choisie */
}
#define TEXTE_L 730                     /* largeur de la description */
static float largeurDe(float taille, const char *s, int n) {
    char b[400];
    snprintf(b, sizeof(b), "%.*s", n, s);
    return texte(0, 0, taille, 0, 0, b);
}
static void trait1(const char *s, int n, char genre, char marque) {
    Trait *t;
    if(ntraits >= LIGNES_MAX) return;
    t = &traits[ntraits++]; t->s = s; t->n = n; t->genre = genre; t->marque = marque;
}
/* Une fois par fiche : la description coupée aux mots. */
static void decouperTexte(void) {
    const char *s = mf.texte;
    char avant = 0;
    ntraits = 0;
    while(s && *s && ntraits < LIGNES_MAX) {
        char genre = *s++;
        const char *fin = strchr(s, '\n');
        float taille = genre == 'T' ? 30 : 26, w = TEXTE_L - (genre == 'L' ? 30 : 0);
        int premier = 1;
        if(fin == NULL) fin = s + strlen(s);
        if(ntraits && avant != 'T' && !(genre == avant && (genre == 'L' || genre == 'C'))) trait1(s, 0, 'P', 0);
        avant = genre;
        while(s < fin) {
            int i = 0, pris = 0;
            while(s + i < fin && i < 300) {
                int j = i;
                while(s + j < fin && s[j] == ' ') j++;
                while(s + j < fin && s[j] != ' ' && j < 300) j++;
                if(largeurDe(taille, s, j) > w) break;
                pris = i = j;
            }
            if(pris == 0) {                 /* un mot plus large que la colonne : coupé entre deux caractères */
                for(i = 1; s + i < fin && i < 300 && largeurDe(taille, s, i + 1) <= w; i++) ;
                while(s + i < fin && (s[i] & 0xC0) == 0x80) i++;
                pris = i;
            }
            trait1(s, pris, genre, premier && genre == 'L'); premier = 0;
            for(s += pris; s < fin && *s == ' '; s++) ;
        }
        s = *fin ? fin + 1 : fin;
    }
}
static void voirFiche(const Ligne *l) {
    retourFiche = page;
    ficheLiberer(&mf); memset(&mf, 0, sizeof(mf)); ntraits = 0;
    mf.pack = page == PACKS;
    mfSorte = page == VERIF ? CONTENU_MODS : sorte;

    snprintf(mf.projet, sizeof(mf.projet), "%s", l->projet); snprintf(mf.titre, sizeof(mf.titre), "%s", l->nom); snprintf(mf.auteur, sizeof(mf.auteur), "%s", l->auteur);
    snprintf(mf.icone, sizeof(mf.icone), "%s", l->icone);
    if(page != PRESENTS) { snprintf(mf.resume, sizeof(mf.resume), "%s", l->detail); mf.telechargements = l->extra; }
    mfEtat = 0; mfOnglet = mfHaut = mfImage = mfGrand = 0;
    arriver(FICHE);
    if(tache != RIEN) return;       /* une fiche quittée se charge encore : la nôtre partira à la fin */
    memset(&mfNeuve, 0, sizeof(mfNeuve)); mfNeuve.pack = mf.pack;
    snprintf(voulu, sizeof(voulu), "%s", mf.projet); snprintf(vouluAuteur, sizeof(vouluAuteur), "%s", mf.auteur); snprintf(mfNeuve.auteur, sizeof(mfNeuve.auteur), "%s", mf.auteur);
    demander(VOIR, FICHE);
}
static void recevoirFiche(void) {
    if(page != FICHE) { ficheLiberer(&mfNeuve); return; }
    if(strcmp(voulu, mf.projet) != 0) {             /* c'était la précédente */
        ficheLiberer(&mfNeuve); memset(&mfNeuve, 0, sizeof(mfNeuve)); mfNeuve.pack = mf.pack;
        snprintf(voulu, sizeof(voulu), "%s", mf.projet); snprintf(vouluAuteur, sizeof(vouluAuteur), "%s", mf.auteur); snprintf(mfNeuve.auteur, sizeof(mfNeuve.auteur), "%s", mf.auteur);
        demander(VOIR, FICHE);
        return;
    }
    if(resultat < 0) { mfEtat = -1; return; }
    ficheLiberer(&mf); mf = mfNeuve; mfNeuve.texte = NULL; mfEtat = 1;
    decouperTexte();
}
/* 1 : le jeu est prêt. */
static int recolter(void) {
    int t = tache, i;
    if(t == RIEN || !finie) return 0;
    tache = RIEN;
    if(t == VOIR) { recevoirFiche(); return 0; }
    if(t == SUPPRIMER) {
        ouvrir(INSTANCES);
        messageRouge = resultat < 0;
        snprintf(message, sizeof(message), "%s", resultat < 0 ? tacheErreur : _T("Instance supprimée"));
        return 0;
    }
    if(t == METTRE_A_JOUR) {
        int r = resultat;
        messageRouge = r < 0;
        if(r < 0) snprintf(message, sizeof(message), "%s", tacheErreur[0] ? tacheErreur : _T("Échec")); else snprintf(message, sizeof(message), _T("Mises à jour faites : %d"), r);
        if(page == PRESENTS) { relirePresents(); nmajs = -1; demander(LIRE, PRESENTS); }
        return 0;
    }
    if(t == REPARER) {
        memcpy(problemes, problemesNeufs, sizeof(problemes)); nproblemes = nproblemesNeufs > 0 ? nproblemesNeufs : 0; horsLigne = horsLigneNeuf;
        nb[VERIF] = nproblemes; choix[VERIF] = choixAvant = haut[VERIF] = 0;
        messageRouge = resultat < 0;
        if(resultat < 0) snprintf(message, sizeof(message), "%s", tacheErreur[0] ? tacheErreur : _T("Échec")); else snprintf(message, sizeof(message), _T("Réparations faites : %d"), resultat);
        return 0;
    }
    if(resultat < 0) {
        snprintf(message, sizeof(message), "%s", tacheErreur[0] ? tacheErreur : _T("Échec")); messageRouge = 1;

        if(t == LIRE && page == tachePage && page != MODS && page != PACKS) { page = precedente(page); pageDepuis = maintenant; choixAvant = choix[page]; }
        return 0;
    }
    messageRouge = 0;
    if(t == LIRE) {
        int c = choix[tachePage];
        if(tachePage != VERIF) memcpy(listes[tachePage], neuve, sizeof(neuve));
        if(tachePage == PRESENTS) { memcpy(majs, majsNeuves, sizeof(majs)); nmajs = nmajsNeuves; }
        if(tachePage == PRESENTS || tachePage == VERIF) { memcpy(problemes, problemesNeufs, sizeof(problemes)); nproblemes = nproblemesNeufs > 0 ? nproblemesNeufs : 0; horsLigne = horsLigneNeuf; }
        if(tachePage == MODS || tachePage == PRESENTS) chargeurShaders = chargeurShadersNeuf;
        nb[tachePage] = resultat;
        choix[tachePage] = c < resultat ? c : 0;
        if(page == tachePage) { pageDepuis = maintenant; choixAvant = choix[page]; }
        if(resultat == 0 && tachePage != VERIF && tachePage != PRESENTS) snprintf(message, sizeof(message), "%s", _T("Aucun résultat"));

    } else if(t == CREER || t == PACK) {
        filtre[0] = 0;                      /* la nouvelle instance doit se voir */
        ouvrir(INSTANCES);
        for(i = 0; i < nb[INSTANCES]; i++) if(strcmp(listes[INSTANCES][i].id, instance) == 0) choix[INSTANCES] = choixAvant = i;
        snprintf(message, sizeof(message), "%s", t == PACK ? _T("Modpack installé : prêt à jouer") : _T("Instance créée"));
        { int m = t == PACK ? packManquants(instance, NULL, 0) : 0;
          if(m > 0) { snprintf(message, sizeof(message), _T("Modpack installé, mais des fichiers absents de Modrinth manquent : %d (voir fichiers_manquants.txt)"), m); messageRouge = 1; } }
    } else if(t == INSTALLER) {
        snprintf(message, sizeof(message), "%s", mfSorte == CONTENU_MODS ? _T("Mod installé, avec ce qu'il demande") : _T("Installé : à choisir ensuite dans les options du jeu"));
        if(page == FICHE) {
            mf.installe = 1; snprintf(mf.installeFichier, sizeof(mf.installeFichier), "%s", mf.fichier);
            static Ligne l[MAXI];
            int k, n = contenuPresents(instance, mfSorte, l, MAXI);
            for(k = 0; k < n; k++) {
                if(strcmp(l[k].projet, mf.projet) == 0 && l[k].installe == 1) snprintf(mf.installeFichier, sizeof(mf.installeFichier), "%s", l[k].id);
                for(i = 0; i < mf.ndeps; i++) if(strcmp(l[k].projet, mf.depsProjet[i]) == 0 && mf.depsInstalle[i] != 1) mf.depsInstalle[i] = l[k].installe;
            }
        }
    }
    if(t == CONSEILLER) {
        if(resultat > 0) { memcpy(conseilles, neuve, sizeof(conseilles)); nconseilles = resultat; choix[CONSEILS] = haut[CONSEILS] = 0; message[0] = 0; ouvrir(CONSEILS); return 0; }
        if(resultat == 0) conseilsMarquer(instance);        /* tout y est ; sans réponse de Modrinth, on redemandera */
        if(conseilsPuisJouer) demander(JOUER, page);
        else { messageRouge = resultat < 0; snprintf(message, sizeof(message), "%s", resultat < 0 ? _T("Échec") : _T("Rien à ajouter : cette instance a déjà l'essentiel.")); }
        return 0;
    }
    return t == JOUER || t == AJOUTER;
}

/* ---- manette ---- */
static volatile int distante;
void ecranTouche(const char *n) {
    static const struct { const char *n; int b; } t[] = { { "haut", HAUT }, { "bas", BAS }, { "gauche", GAUCHE }, { "droite", DROITE }, { "croix", CROIX }, { "rond", ROND },
                                                          { "triangle", TRIANGLE }, { "carre", CARRE }, { "l1", L1 }, { "r1", R1 }, { "l2", L2 }, { "r2", R2 }, { "options", REGLAGES } };
    unsigned i;
    for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) if(strcmp(t[i].n, n) == 0) distante = t[i].b;
}
/* Boutons nouvellement appuyés ; les directions se répètent si on les tient. */
static int appuis(void) {
    static int avant = -1; static unsigned long depuis;
    unsigned long t = sceKernelGetProcessTime();
    int v[5], b = 0, neufs;
    if(padLire(v)) { b = v[0]; if(v[1] < 60) b |= GAUCHE; if(v[1] > 196) b |= DROITE; if(v[2] < 60) b |= HAUT; if(v[2] > 196) b |= BAS; }
    if(avant < 0) avant = b;                /* ce qui était tenu à l'ouverture ne compte pas */
    neufs = b & ~avant;
    if(neufs) depuis = t + 400000;
    else if((b & (HAUT | BAS | GAUCHE | DROITE)) && t > depuis) { neufs = b & (HAUT | BAS | GAUCHE | DROITE); depuis = t + 90000; }
    avant = b;
    return neufs | __sync_lock_test_and_set(&distante, 0);
}
/* Clavier à l'écran : pavé croix pour choisir, croix pour écrire. */
#define RANGS 4
#define COLONNES 10
static const char touchesFr[RANGS][COLONNES + 1] = { "1234567890", "azertyuiop", "qsdfghjklm", "wxcvbn-'. " };
static const char touchesAutres[RANGS][COLONNES + 1] = { "1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm'. " };
/* un nom de joueur : lettres, chiffres et _ seulement */
static const char touchesNomFr[RANGS][COLONNES + 1] = { "1234567890", "azertyuiop", "qsdfghjklm", "wxcvbn_   " };
static const char touchesNom[RANGS][COLONNES + 1] = { "1234567890", "qwertyuiop", "asdfghjkl_", "zxcvbnm   " };
#define touches (pourProfil ? (langue() == L_FR ? touchesNomFr : touchesNom) : langue() == L_FR ? touchesFr : touchesAutres)
#define TOUCHE(y, x) (pourProfil && majuscules && touches[y][x] >= 'a' && touches[y][x] <= 'z' ? touches[y][x] - 32 : touches[y][x])
static void ouvrirClavier(void) { clavier = 1; pourProfil = 0; tx = 4; ty = 1; message[0] = 0; snprintf(saisie, sizeof(saisie), "%s", page == INSTANCES ? filtre : recherche); }
static void profilValider(void);
static void agirClavier(int b) {
    int n = strlen(saisie);
    if(b & HAUT) ty = (ty + RANGS - 1) % RANGS;
    if(b & BAS) ty = (ty + 1) % RANGS;
    if(b & GAUCHE) tx = (tx + COLONNES - 1) % COLONNES;
    if(b & DROITE) tx = (tx + 1) % COLONNES;
    if((b & CROIX) && n < (pourProfil ? 16 : (int)sizeof(saisie) - 1) && !(pourProfil && touches[ty][tx] == ' ')) { saisie[n] = TOUCHE(ty, tx); saisie[n + 1] = 0; message[0] = 0; }
    if((b & CARRE) && n > 0) { saisie[n - 1] = 0; message[0] = 0; }
    if(pourProfil) {
        if(b & (L1 | R1)) majuscules = !majuscules;
        if(b & ROND) { clavier = 0; message[0] = 0; }
        else if(b & TRIANGLE) profilValider();
        return;
    }
    if(page == INSTANCES) {                 /* l'accueil se filtre à chaque lettre ; Rond efface la recherche */
        if(b & ROND) saisie[0] = 0;
        if(b & (ROND | TRIANGLE)) clavier = 0;
        if(strcmp(filtre, saisie) != 0) { snprintf(filtre, sizeof(filtre), "%s", saisie); filtrer(); defilG = -1; }
        return;
    }
    if(b & ROND) clavier = 0;
    if(b & TRIANGLE) { clavier = 0; snprintf(recherche, sizeof(recherche), "%s", saisie); debutMods = 0; tri = *recherche ? TRI_PERTINENCE : TRI_TELECHARGEMENTS; ouvrir(page); }
}
static void choisir(int c) {
    if(c == choix[page]) return;
    choixAvant = choix[page]; choix[page] = c; choixDepuis = maintenant; message[0] = 0;
}
/* Ouvre le contenu de l'instance visée sur une section, au catalogue ou sur les installés. */
static void contenu(int depuis, int s, int installes) {
    retourMods = depuis; retourPresents = depuis; dansContenu = 1; vueInstalles = installes;
    allerSection(s);
}

static void viser(const Ligne *l) {        /* l'instance dont on ouvre les mods ou les options */
    fiche = *l;
    snprintf(instance, sizeof(instance), "%s", l->id); snprintf(instanceNom, sizeof(instanceNom), "%s", l->nom);
}
static void versCompte(void) {
    int i;
    ouvrir(PARAMETRES);
    for(i = 0; i < nb[PARAMETRES]; i++) if(!strcmp(listes[PARAMETRES][i].id, "compte")) choix[PARAMETRES] = choixAvant = i;
}
static void jouer(void) {
    message[0] = 0;
    if(compteManque()) { versCompte(); snprintf(message, sizeof(message), "%s", _T("Connectez une fois un compte Microsoft qui possède Minecraft Java pour jouer.")); messageRouge = 1; return; }
    if(!pluginsPrets()) return;
    /* des mods ne serviront pas : le joueur le sait avant de jouer */
    if(contenuPermis(instance, CONTENU_MODS) && modsEteints(instance, eteints, sizeof(eteints)) && !eteintsVus(instance, eteints)) { confirmer = 9; confChoix = 1; pageDepuis = maintenant; return; }
    /* au premier lancement d'une instance à mods : ce qui l'aiderait sur PS4 */
    if(contenuPermis(instance, CONTENU_MODS) && !conseilsVus(instance)) { conseilsPuisJouer = 1; demander(CONSEILLER, page); return; }
    demander(JOUER, page);
}
/* L'actif porte la coche : le compte, ou un profil. */
static int profilCoche(const char *id) {
    char a[17];
    return profilActif(a) ? !strcmp(id, a) : !strcmp(id, "@");
}
static void profilValider(void) {
    static const char *const refus[] = { "Nom refusé : 16 signes au plus, lettres, chiffres et _.", "Ce nom est déjà pris.", "Huit profils au plus : retirez-en un.",
        "Connectez une fois un compte Microsoft qui possède Minecraft Java pour jouer.", "Impossible d'écrire : vérifiez la place libre de la console." };
    int r = profilAjouter(saisie), i;
    messageRouge = r != 0;
    if(r != 0) { snprintf(message, sizeof(message), "%s", _T(refus[r < -5 || r > -1 ? 0 : -r - 1])); return; }     /* le clavier reste ouvert */
    clavier = 0; ouvrir(COMPTES);
    for(i = 0; i < nb[COMPTES]; i++) if(!strcmp(listes[COMPTES][i].id, saisie)) choix[COMPTES] = choixAvant = i;
    snprintf(message, sizeof(message), "%s", _T("Profil ajouté")); messageRouge = 0;
}
static void erreurEcran(void) { snprintf(message, sizeof(message), "%s", avance.erreur); messageRouge = 1; }
static void relireDependances(void) {
    static Ligne l[MAXI];
    int i, k, n = modsPresents(instance, l, MAXI);
    for(i = 0; i < mf.ndeps; i++) { mf.depsInstalle[i] = 0; for(k = 0; k < n; k++) if(strcmp(l[k].projet, mf.depsProjet[i]) == 0 && mf.depsInstalle[i] != 1) mf.depsInstalle[i] = l[k].installe; }
}
static int visibles(void) { return 11; }        /* lignes de la description à l'écran */
/* L'image des lettres : la page de base, puis celle de la langue si elle en a une. */
static void chargerLettres(void) {
    int pas, x, y, l = langue(), h;
    uint32_t *p;
    unsigned char *a;
    const PageLettres *g;
    pageActive = l >= L_JA && l <= L_ZH_TW ? &pagesLettres[l - L_JA] : NULL;
    if(tex <= 0) return;
    p = gfxTexPixels(tex, &pas);
    for(y = 0; y < LETTRE_TEX_H; y++) for(x = 0; x < LETTRE_L; x++) p[y * pas + x] = 0xFFFFFF | (uint32_t)(x >= LETTRE_L - 4 && y >= LETTRE_TEX_H - 4 ? 255 : 0) << 24;
    for(g = &pageBase, h = 0; g; h = LETTRE_BASE, g = g == &pageBase ? pageActive : NULL) {
        uLongf n = (uLongf)LETTRE_L * g->h;
        if((a = malloc(n)) == NULL || uncompress(a, &n, g->z, g->zn) != Z_OK) { free(a); printf("launcher: police absente\n"); return; }
        for(y = 0; y < g->h; y++) for(x = 0; x < LETTRE_L; x++) p[(y + h) * pas + x] = 0xFFFFFF | (uint32_t)a[y * LETTRE_L + x] << 24;
        free(a);
    }
}
/* Le choix de la langue : « automatique » en haut, puis les langues sur une grille. */
#define GRILLE 5
#include "outils.c"
static void symbole(float x, float y, int niveau);
#include "ecran_partage.c"
#include "ecran_reglages.c"
#include "attente.c"
static void agirLangue(int b) {
    int c = curseurLangue;
    if(b & GAUCHE) c = (c + L_NB) % (L_NB + 1);
    if(b & DROITE) c = (c + 1) % (L_NB + 1);
    if(b & BAS) c = c == 0 ? 1 : c + GRILLE <= L_NB ? c + GRILLE : 0;
    if(b & HAUT) c = c == 0 ? L_NB - GRILLE + 1 : c > GRILLE ? c - GRILLE : 0;
    curseurLangue = c;
    if(b & ROND) dialogueLangue = 0;
    else if(b & CROIX) {
        dialogueLangue = 0;
        langueChoisir(c - 1);
        chargerLettres();
        ouvrir(PARAMETRES);
        choix[PARAMETRES] = choixAvant = 2;
    }
}
/* L'accueil : grille (4 colonnes) ou carrousel, avec les mêmes touches. */
static void agirAccueil(int b) {
    int n = nb[INSTANCES], c = choix[INSTANCES], v = c;
    Ligne *l;
    if(b & REGLAGES) { ouvrir(PARAMETRES); return; }
    if(b & L2) { ouvrir(VERSIONS); return; }
    if(b & R2) { recherche[0] = 0; debutMods = 0; categorie = 0; tri = TRI_TELECHARGEMENTS; dansContenu = 0; ouvrir(PACKS); return; }

    if((b & TRIANGLE) && ntoutes > 0) { ouvrirClavier(); return; }
    if((b & ROND) && filtre[0]) { filtre[0] = 0; message[0] = 0; filtrer(); defilG = -1; return; }
    if(n == 0) return;
    if(carrousel) {
        if(b & (BAS | DROITE)) v = (c + 1) % n; else if(b & (HAUT | GAUCHE)) v = (c + n - 1) % n;
        else if(b & R1) v = c + 5 < n ? c + 5 : n - 1; else if(b & L1) v = c >= 5 ? c - 5 : 0;
    } else {
        if(b & DROITE) v = (c + 1) % n; else if(b & GAUCHE) v = (c + n - 1) % n;
        else if(b & BAS) v = c + COLS < n ? c + COLS : c / COLS < (n - 1) / COLS ? n - 1 : c % COLS;     /* dernière rangée : on revient en haut */
        else if(b & HAUT) { if(c >= COLS) v = c - COLS; else { v = (n - 1) / COLS * COLS + c; if(v >= n) v = n - 1; } }
        else if(b & R1) v = c + PAGE_G < n ? c + PAGE_G : n - 1; else if(b & L1) v = c >= PAGE_G ? c - PAGE_G : 0;
    }
    choisir(v);
    l = &listes[INSTANCES][choix[INSTANCES]];
    if(SPECIALE(l)) { if(b & CROIX) { if(l->extra == 1) ouvrir(VERSIONS); else { recherche[0] = 0; debutMods = 0; categorie = 0; dansContenu = 0; ouvrir(PACKS); } } return; }

    if(b & CROIX) { viser(l); jouer(); }
    else if(b & CARRE) { viser(l); choix[OPTIONS] = 0; ouvrir(OPTIONS); }
}
static void agirFiche(int b) {
    int fin = ntraits - visibles();
    if(b & ROND) { if(mfGrand) mfGrand = 0; else revenir(); return; }
    if(mfGrand) {
        if(b & (GAUCHE | DROITE)) mfImage = (mfImage + mf.nvues + (b & DROITE ? 1 : -1)) % mf.nvues;
        if(b & (TRIANGLE | CROIX)) mfGrand = 0;
        return;
    }
    if(b & (L1 | R1)) { mfOnglet = (mfOnglet + ONGLETS + (b & R1 ? 1 : -1)) % ONGLETS; message[0] = 0; }
    if(mfOnglet == DESCRIPTION) {
        if(b & BAS) mfHaut += 2;
        if(b & HAUT) mfHaut -= 2;
        if(b & R2) mfHaut += visibles() - 1;
        if(b & L2) mfHaut -= visibles() - 1;
        if(mfHaut > fin) mfHaut = fin;
        if(mfHaut < 0) mfHaut = 0;
    } else if(mfOnglet == GALERIE && mf.nvues > 0) {
        if(b & (GAUCHE | DROITE | HAUT | BAS)) mfImage = (mfImage + mf.nvues + (b & (DROITE | BAS) ? 1 : -1)) % mf.nvues;
        if(b & TRIANGLE) mfGrand = 1;
    }
    if(mfEtat != 1 || tache != RIEN) return;
    if((b & CARRE) && !mf.pack && mf.installe) { confirmer = 2; confChoix = 0; message[0] = 0; pageDepuis = maintenant; return; }
    if(!(b & CROIX)) return;
    message[0] = 0;
    if(mf.pack) { if(mf.compatible > 0) { snprintf(projet, sizeof(projet), "%s", mf.projet); snprintf(projetNom, sizeof(projetNom), "%s", mf.titre); demander(PACK, page); } }
    else if(mf.installe) {
        if(contenuBasculer(instance, mfSorte, mf.installeFichier) != 0) { erreurEcran(); return; }

        if(mf.installe == 1) strncat(mf.installeFichier, ".disabled", sizeof(mf.installeFichier) - strlen(mf.installeFichier) - 1);
        else { char *p = strstr(mf.installeFichier, ".disabled"); if(p) *p = 0; }
        mf.installe = mf.installe == 1 ? 2 : 1;
    } else if(mf.compatible > 0) { snprintf(projet, sizeof(projet), "%s", mf.projet); demander(INSTALLER, page); }
}
static void agir(int b) {
    Ligne *l = &listes[page][choix[page]];
    int n = nb[page];
    if(clavier) { agirClavier(b); return; }
    if(dialogueLangue) { agirLangue(b); return; }
    if(partageOuvert) { agirPartage(b); return; }
    if(page == OPTIONS && aPartager && !confirmer && tache == RIEN && (b & TRIANGLE)) { partageOuvrir(); return; }
    if(tache == VOIR) { if(page != FICHE) b &= HAUT | BAS | CROIX | ROND; }      /* une fiche se charge : rien d'autre à demander */
    else if(tache != RIEN) {                /* une suppression ne s'interrompt pas */
        if((b & ROND) && tache != SUPPRIMER) { avance.arret = 1; if(tache == LIRE && page != INSTANCES) { page = precedente(page); pageDepuis = maintenant; choixAvant = choix[page]; } }
        return;
    }
    if(outil != O_RIEN && outil != O_MESURER && !confirmer) { if((b & ROND) && outil != O_VIDER) outilArreter(); return; }
    if(confirmer) {
        if(b & (GAUCHE | HAUT)) confChoix = 0;
        if(b & (DROITE | BAS)) confChoix = 1;
        if(b & ROND) confirmer = 0;
        else if(b & CROIX) {
            int quoi = confirmer;
            confirmer = 0;
            if(!confChoix) return;
            if(quoi == 3) redemarrer();
            else if(quoi == 7) { compteOublier(); versCompte(); }
            else if(quoi == 8) { if(profilRetirer(retirerFichier) == 0) { ouvrir(COMPTES); snprintf(message, sizeof(message), "%s", _T("Profil retiré")); messageRouge = 0; } else { snprintf(message, sizeof(message), "%s", _T("Impossible d'écrire : vérifiez la place libre de la console.")); messageRouge = 1; } }
            else if(quoi == 9) { eteintsMarquer(instance, eteints); jouer(); }
            else if(quoi == 5) { int i; ouvrir(PARAMETRES); for(i = 0; i < nb[PARAMETRES]; i++) if(!strcmp(listes[PARAMETRES][i].id, "rapport")) choix[PARAMETRES] = choixAvant = i; outilLancer(O_COMPOSER); }
            else if(quoi == 6) outilLancer(O_ENVOYER);
            else if(quoi == 1) demander(SUPPRIMER, page);
            else if(quoi == 4) {
                if(contenuRetirer(instance, sorte, retirerFichier) != 0) { erreurEcran(); return; }
                nproblemes = 0; relirePresents(); snprintf(message, sizeof(message), "%s", _T("Fichier retiré")); messageRouge = 0;
            }
            else if(contenuRetirer(instance, mfSorte, mf.installeFichier) != 0) erreurEcran();
            else { mf.installe = 0; mf.installeFichier[0] = 0; relireDependances(); snprintf(message, sizeof(message), "%s", mfSorte == CONTENU_MODS ? _T("Mod retiré") : _T("Fichier retiré")); messageRouge = 0; }

        }
        return;
    }
    if(page == FICHE) { agirFiche(b); return; }
    if(page == INSTANCES) { agirAccueil(b); return; }
    if(n > 0) {
        int sens = b & BAS ? 1 : b & HAUT ? -1 : 0;
        if(sens) choisir((choix[page] + n + sens) % n);
        if(page == VERSIONS && (b & (L1 | R1))) {
            int saut = VUES, c = choix[page] + (b & R1 ? saut : -saut);

            choisir(c < 0 ? 0 : c >= n ? n - 1 : c);
        }
        l = &listes[page][choix[page]];
    }
    if(page == PARAMETRES) {
        if(estOutil(l->id) && agirOutil(l->id, b)) return;
        if(b & ROND) revenir();
        else if(estOutil(l->id)) return;
        else if(strcmp(l->id, "maj") == 0) {
            if(b & CARRE) majAutomatique(!mv.automatique);
            else if(b & TRIANGLE) majVerifier();
            else if((b & CROIX) && mv.etat == MAJ_NOUVELLE) { majReportee = 0; majInstaller(); }
            else if((b & CROIX) && mv.etat == MAJ_PRETE) redemarrer();
        }
        else if(strcmp(l->id, "langue") == 0) { if(b & CROIX) { dialogueLangue = 1; curseurLangue = langueChoisie() + 1; message[0] = 0; } }
        else if(strcmp(l->id, "deux") == 0) { if(b & CROIX) { int ici = choix[PARAMETRES]; duoDefautRegler(!duoDefaut()); ouvrir(PARAMETRES); choix[PARAMETRES] = choixAvant = ici; } }
        else if(strcmp(l->id, "vue") == 0) { if(b & (CROIX | GAUCHE | DROITE)) { message[0] = 0; presentationChoisir(b & CROIX ? !carrousel : b & DROITE ? 1 : 0); } }
        else if(strcmp(l->id, "partage") == 0) { if(b & CROIX) { message[0] = 0; partageChoisir(!partageAllume); } }
        else if(strcmp(l->id, "debug") == 0) {
            if(b & CROIX) {
                if(debugRegler(MAJ_RACINE, !debugActif(MAJ_RACINE)) == 0) redemarrer();
                else { snprintf(message, sizeof(message), "Le réglage n'a pas pu être écrit"); messageRouge = 1; }
            }
        }
        else if(b & TRIANGLE) { greffonLire(racineEssai(), &greffon); message[0] = 0; }
        else if((b & CROIX) && greffon.etat != GREFFON_ABSENT && !greffon.partout && !greffon.illisible) {
            char e[400] = "";
            int actif = greffon.etat != GREFFON_ACTIF;
            messageRouge = greffonActiver(racineEssai(), actif, e, sizeof(e)) != 0;
            snprintf(message, sizeof(message), "%s", messageRouge ? e : actif ? _T("Activé : vaut au prochain démarrage de l'application") : _T("Coupé : vaut au prochain démarrage de l'application"));
            greffonLire(racineEssai(), &greffon);
        }
        return;
    }
    if(page == REGLAGES_JEU || page == REGLAGES_AVANCES) { agirReglages(b); return; }
    if(page == COMPTES) {
        if(b & ROND) { versCompte(); return; }
        if((b & CARRE) && strcmp(l->id, "@") && strcmp(l->id, "+") && strcmp(l->id, "-")) {
            snprintf(retirerFichier, sizeof(retirerFichier), "%s", l->id); snprintf(retirerNom, sizeof(retirerNom), "%s", l->nom);
            confirmer = 8; confChoix = 0; message[0] = 0; pageDepuis = maintenant;
        } else if(b & CROIX) {
            message[0] = 0;
            if(!strcmp(l->id, "+")) { clavier = pourProfil = 1; majuscules = 0; saisie[0] = 0; tx = 4; ty = 1; }
            else if(!strcmp(l->id, "-")) { confirmer = 7; confChoix = 0; pageDepuis = maintenant; }
            else if(profilChoisir(strcmp(l->id, "@") ? l->id : NULL) != 0) { snprintf(message, sizeof(message), "%s", _T("Impossible d'écrire : vérifiez la place libre de la console.")); messageRouge = 1; }
        }
        return;
    }
    if(b & ROND) { revenir(); return; }
    if(pageContenu()
 && (b & (L2 | R2))) { sectionVoisine(b & R2 ? 1 : -1); return; }
    if(page == VERIF) {
        const Probleme *x = n > 0 ? &problemes[choix[VERIF]] : NULL;
        int i, reparables = 0;
        for(i = 0; i < nproblemes; i++) reparables += problemes[i].reparable;
        if(b & TRIANGLE) ouvrir(VERIF);
        else if((b & CARRE) && reparables) demander(REPARER, VERIF);
        else if((b & CROIX) && x) {
            sorte = CONTENU_MODS;
            if(x->sorte == PB_MANQUANTE) {
                if(x->projet[0]) { Ligne v; memset(&v, 0, sizeof(v)); snprintf(v.projet, sizeof(v.projet), "%s", x->projet); snprintf(v.nom, sizeof(v.nom), "%s", x->cible); voirFiche(&v); }
                else { snprintf(recherche, sizeof(recherche), "%.47s", x->slug); tri = TRI_PERTINENCE; categorie = 0; debutMods = 0; vueInstalles = 0; ouvrir(MODS); }
            } else {
                /* rien n'est effacé : on allume la dépendance, ou on éteint le fichier en cause */
                if(contenuBasculer(instance, CONTENU_MODS, x->sorte == PB_ETEINTE ? x->cibleFichier : x->fichier) != 0) erreurEcran();
                else ouvrir(VERIF);
            }
        }
        return;
    }
    if((page == MODS || page == PACKS) && (b & TRIANGLE)) { ouvrirClavier(); return; }
    if((page == MODS || page == PACKS) && (b & (L1 | R1))) { if((b & R1) && n == 30) debutMods += 30; else if((b & L1) && debutMods >= 30) debutMods -= 30; else return; ouvrir(page); return; }
    if(page == MODS && (b & CARRE)) { retourPresents = MODS; ouvrir(PRESENTS); return; }
    if((page == MODS || page == PACKS) && (b & (GAUCHE | DROITE | REGLAGES)) && tache == RIEN) {
        int k = nbCategories();
        if(b & REGLAGES) tri = (tri + 1) % TRI_NB; else categorie = (categorie + k + (b & DROITE ? 1 : -1)) % k;
        debutMods = 0; ouvrir(page); return;
    }
    if(page == PRESENTS && n > 0 && (b & TRIANGLE)) {
        if(l->projet[0]) voirFiche(l); else { snprintf(message, sizeof(message), "%s", _T("Ce fichier n'est pas reconnu par Modrinth : pas de fiche")); messageRouge = 1; }
        return;
    }
    if(page == PRESENTS && (b & CARRE) && n > 0 && majDe(l->id)) { snprintf(majFichier, sizeof(majFichier), "%s", l->id); demander(METTRE_A_JOUR, PRESENTS); return; }
    if(page == PRESENTS && (b & REGLAGES) && nmajs > 0) { majFichier[0] = 0; demander(METTRE_A_JOUR, PRESENTS); return; }
    if(page == PRESENTS && (b & R1) && n > 0) {
        snprintf(retirerFichier, sizeof(retirerFichier), "%s", l->id); snprintf(retirerNom, sizeof(retirerNom), "%s", l->nom);
        confirmer = 4; confChoix = 0; message[0] = 0; pageDepuis = maintenant; return;
    }
    if(n == 0) return;
    if(b & CROIX) switch(page) {
        case VERSIONS: snprintf(minecraft, sizeof(minecraft), "%s", l->id); ouvrir(CHARGEURS); break;
        case CHARGEURS:
            snprintf(ideeUid, sizeof(ideeUid), "%s", l->extra == 1 ? "net.minecraftforge" : l->extra == 2 ? "net.neoforged" : l->extra == 3 ? "net.fabricmc.fabric-loader" : l->extra == 4 ? "org.quiltmc.quilt-loader" : ""); snprintf(ideeVersion, sizeof(ideeVersion), "%s", l->id);
            demander(CREER, page); break;
        case CONSEILS:
            message[0] = 0;
            if(choix[CONSEILS] > 1) { conseilles[choix[CONSEILS] - 2].installe ^= 1; l->installe ^= 1; }
            else { conseilsMarquer(instance); demander(choix[CONSEILS] ? JOUER : AJOUTER, page); }
            break;
        case MODS: case PACKS: voirFiche(l); break;
        case PRESENTS: if(basculer(l->id) != 0) { erreurEcran(); break; }
            message[0] = 0; relirePresents(); break;

        case OPTIONS:
            if(strcmp(l->id, "jouer") == 0) jouer();
            else if(strcmp(l->id, "duo") == 0) { char mc[32], ch[64]; decouper(&fiche, mc, ch); duoRegler(instance, !duoActif(instance, ch)); ouvrir(OPTIONS); }
            else if(strcmp(l->id, "mods") == 0) contenu(OPTIONS, CONTENU_MODS, 0);
            else if(strcmp(l->id, "presents") == 0) contenu(OPTIONS, CONTENU_MODS, 1);
            else if(strcmp(l->id, "shaders") == 0) contenu(OPTIONS, CONTENU_SHADERS, 0);
            else if(strcmp(l->id, "ressources") == 0) contenu(OPTIONS, CONTENU_RESSOURCES, 0);
            else if(strcmp(l->id, "conseils") == 0) { conseilsPuisJouer = 0; message[0] = 0; demander(CONSEILLER, page); }
            else if(strcmp(l->id, "verifier") == 0) contenu(OPTIONS, SEC_VERIF, 0);
            else if(strcmp(l->id, "jeu") == 0 || strcmp(l->id, "avances") == 0) { int q = l->id[0] == 'j' ? REGLAGES_JEU : REGLAGES_AVANCES; choix[q] = haut[q] = 0; ouvrir(q); }

            else { confirmer = 1; confChoix = 0; message[0] = 0; pageDepuis = maintenant; }
            break;
    }
}
static int majBloquee(void) { return majVerrou == 1 && maintenant - majRecuDepuis > MAJ_FIGEE; }
const char *ecranOu(void) {
    static char t[500];
    static const char *const p[] = { "instances", "versions", "chargeurs", "mods", "presents", "modpacks", "options", "fiche", "parametres", "verification", "comptes", "reglages du jeu", "reglages avances", "conseils" };

    if(majVerrou) { snprintf(t, sizeof(t), "maj %s verrouillée, état %d, sortie %d", mv.version, mv.etat, majBloquee()); return t; }
    if(partageOuvert) { snprintf(t, sizeof(t), "partage, avis %d, réglages %d, qr %d", partageAvisChoisi, partageReglages, coteQr); return t; }
    if(clavier) { snprintf(t, sizeof(t), "clavier « %s », touche « %c »", saisie, touches[ty][tx]); return t; }
    if(confirmer == 5 || confirmer == 6) { snprintf(t, sizeof(t), "%s, choix « %s »", confirmer == 5 ? "arrêt brutal, voir le rapport ?" : "rapport, publier ?", confChoix ? "oui" : "non"); return t; }
    if(page == PARAMETRES && !confirmer && tache == RIEN && estOutil(listes[page][choix[page]].id)) { snprintf(t, sizeof(t), "parametres, %s, tache %d, message « %s »", listes[page][choix[page]].id, outil, message); return t; }
    if(confirmer == 9) { snprintf(t, sizeof(t), "mods éteints « %s », choix « %s »", eteints, confChoix ? "Jouer" : "Annuler"); return t; }
    if(confirmer == 7 || confirmer == 8) { snprintf(t, sizeof(t), "comptes, %s, choix « %s »", confirmer == 7 ? "se déconnecter ?" : "retirer le profil ?", confChoix ? "oui" : "non"); return t; }
    if(confirmer == 3) { snprintf(t, sizeof(t), "maj, redémarrer ?, choix « %s »", confChoix ? "Redémarrer" : "Plus tard"); return t; }
    if(confirmer == 2) { snprintf(t, sizeof(t), "fiche, retirer « %s » ?, choix « %s »", mf.titre, confChoix ? "Retirer" : "Annuler"); return t; }
    if(dialogueLangue) { snprintf(t, sizeof(t), "langues, choix %d « %s »", curseurLangue, curseurLangue ? langueNom(curseurLangue - 1) : "auto"); return t; }
    const char *id = page == PARAMETRES ? listes[page][choix[page]].id : "";
    if(!strcmp(id, "maj")) { snprintf(t, sizeof(t), "parametres, Mise à jour %s, état %d, auto %d", mv.version, mv.etat, mv.automatique); return t; }
    if(!strcmp(id, "deux")) { snprintf(t, sizeof(t), "parametres, deux %d", duoDefaut()); return t; }
    if(!strcmp(id, "vue")) { snprintf(t, sizeof(t), "parametres, Présentation %s", carrousel ? "carrousel" : "grille"); return t; }
    if(!strcmp(id, "langue")) { snprintf(t, sizeof(t), "parametres, Langue « %s », choisie %d", langueNom(langue()), langueChoisie()); return t; }
    if(!strcmp(id, "partage")) { snprintf(t, sizeof(t), "parametres, Partage %s", partageAllume ? "activé" : "coupé"); return t; }
    if(!strcmp(id, "debug")) { snprintf(t, sizeof(t), "parametres, Version Debug %s", debugActif(MAJ_RACINE) ? "active" : "coupée"); return t; }
    if(page == PARAMETRES) { static const char *const e[] = { "pas installé", "installé, coupé", "installé, actif" }; snprintf(t, sizeof(t), "parametres, GnmScale %s, message « %s »", e[greffon.etat], message); return t; }
    if(page == FICHE) { snprintf(t, sizeof(t), "fiche, onglet %d, ligne %d/%d, image %d/%d%s, etat %d, installe %d « %s », tache %d, message « %s »", mfOnglet, mfHaut, ntraits, mfImage + 1, mf.nvues, mfGrand ? " en grand" : "", mfEtat, mf.installe, mf.titre, tache, message); return t; }
    if(confirmer == 4) { snprintf(t, sizeof(t), "presents, retirer « %s » ?, choix « %s »", retirerNom, confChoix ? "Retirer" : "Annuler"); return t; }
    if(confirmer) { snprintf(t, sizeof(t), "options, supprimer « %s » ?, choix « %s »", instanceNom, confChoix ? "Supprimer" : "Annuler"); return t; }
    snprintf(t, sizeof(t), "%s, %d/%d « %s », tache %d, %s %d/%d, message « %s », section %d, majs %d, problemes %d", p[page], choix[page] + 1, nb[page],
             !nb[page] ? "" : page == VERIF ? problemes[choix[page]].mod : listes[page][choix[page]].nom, tache, avance.etape, avance.faits, avance.total, message, pageContenu() ? section() : -1, nmajs, nproblemes);
    if(page == COMPTES) { char a[17]; if(profilActif(a)) { strncat(t, ", actif ", sizeof(t) - strlen(t) - 1); strncat(t, a, sizeof(t) - strlen(t) - 1); } }
    if((page == REGLAGES_JEU || page == REGLAGES_AVANCES) && nb[page]) { strncat(t, ", valeur ", sizeof(t) - strlen(t) - 1); strncat(t, listes[page][choix[page]].auteur, sizeof(t) - strlen(t) - 1); }
    if(page == OPTIONS && aPartager) strncat(t, ", banderole", sizeof(t) - strlen(t) - 1);

    return t;
}

/* ---- image ---- */
/* 0 au départ, 1 à la fin ; rapide puis doux. */
static float avancee(unsigned long depuis, unsigned long duree) {
    float t = maintenant - depuis >= duree ? 1 : (float)(maintenant - depuis) / duree;
    return t * (2 - t);
}
static void arrierePlan(void) {
    int i;
    degrade(0, 0, 1280, 720, 0xFF332A22u, 0xFF14110Eu);
    for(i = 0; i < 9; i++) {                /* quelques blocs à peine visibles */
        float x = 80 + i * 150, y = 640 - (i * 5 % 3) * 16, a = 75;
        float p[8] = { x, y - a / 2, x + a, y, x, y + a / 2, x - a, y };
        forme(p, 0x07FFFFFFu);
        rect(x - a, y, a, 720 - y, 0x04FFFFFFu);
    }
}
/* « Minecraft 1.8.9, Forge 11.15 » -> version et chargeur (vide sans mods). */
static void decouper(const Ligne *l, char *mc, char *chargeur) {
    const char *d = strncmp(l->detail, "Minecraft ", 10) == 0 ? l->detail + 10 : l->detail, *v = strchr(d, ',');
    snprintf(mc, 32, "%.*s", v ? (int)(v - d) : (int)strlen(d), d);
    snprintf(chargeur, 64, "%s", v ? v + (v[1] == ' ' ? 2 : 1) : "");
}
/* Carte de l'accueil. genre : 0 instance, 1 nouvelle, 2 modpacks. f : 0 petite .. 1 choisie. */
static void carte(const Ligne *l, int genre, float x, float y, float s, float f) {
    float k = s / CARTE;
    if(f > 0) {
        rect(x - 10, y - 4, s + 20, s + 18, opacite(0xFF000000u, .35f * f));
        contour(x - 6, y - 6, s + 12, s + 12, 4, opacite(CLAIR, f));
        triangle(x + s / 2 - 12, y + s + 9, x + s / 2 + 12, y + s + 9, x + s / 2, y + s + 20, opacite(CLAIR, f));
    }
    if(genre == 0) {
        char mc[32], ch[64], nom[16];
        const Theme *t;
        decouper(l, mc, ch);
        t = themeDe(ch);
        degrade(x, y, s, s, t->ciel, t->sol);
        relief(x + s / 2, y + s * .38f, s * .11f, 4, hache(l->nom), t);
        degrade(x, y, s, s * .34f, 0xA0000000u, 0);
        texte(x + 12, y + 8, 38 * k, CLAIR, s - 24, mc);
        rect(x, y + s - 40 * k, s, 40 * k, 0xD8100D0Bu);
        texte(x + 10, y + s - 34 * k, 26 * k, CLAIR, s - 20, l->nom);
        if(*ch) {
            float w;
            snprintf(nom, sizeof(nom), "%.*s", (int)strcspn(ch, " "), ch);
            w = largeur(24, nom) + 16;
            rect(x + s - w, y + s - 40 * k - 30, w, 30, 0xC0100D0Bu);
            texte(x + s - w + 8, y + s - 40 * k - 28, 24, CLAIR, 0, nom);
        }
    } else {
        degrade(x, y, s, s, 0xFF453D34u, 0xFF231F1Au);
        contour(x + 10, y + 10, s - 20, s - 20, 2, 0x60FFFFFFu);
        if(genre == 1) {
            rect(x + s / 2 - 36 * k, y + s * .42f - 8 * k, 72 * k, 16 * k, VERT);
            rect(x + s / 2 - 8 * k, y + s * .42f - 36 * k, 16 * k, 28 * k, VERT);
            rect(x + s / 2 - 8 * k, y + s * .42f + 8 * k, 16 * k, 28 * k, VERT);
        } else {
            relief(x + s / 2 - s * .2f, y + s * .3f, s * .09f, 2, 0x1234, &themes[1]);
            relief(x + s / 2 + s * .2f, y + s * .3f, s * .09f, 2, 0x99, &themes[3]);
            relief(x + s / 2, y + s * .42f, s * .09f, 2, 0x5555, &themes[4]);
        }
        centre(x + s / 2, y + s - 52 * k, 28 * k, CLAIR, s - 24, l->nom);
    }
    if(f < 1) rect(x, y, s, s, opacite(0xFF100D0Bu, .28f * (1 - f)));
}
static float defilement(int i, int n) {        /* décalage de la rangée quand la carte i est choisie */
    float total = n * CARTE + (n - 1) * ECART + GRANDE - CARTE, s;
    if(total <= 1152) return (total - 1280) / 2;
    s = i * (CARTE + ECART) + GRANDE / 2.f - 640;
    return s < -70 ? -70 : s > total - 1210 ? total - 1210 : s;
}
static const char *compatMot(int niveau, int emu, float place);
/* Le titre, à droite la recherche, le compte et l'adresse ; le bandeau de mise à jour entre les deux. */
static void enteteAccueil(const char *adresse) {
    char s[200];
    float fin = 1216, debut = 64 + texte(64, 30, 48, CLAIR, 0, _T("Mes instances"));
    if(adresse && *adresse) { droite(fin, 45, 24, GRIS, adresse); fin -= largeur(24, adresse) + 28; }
    if(ntoutes) {
        if(filtre[0]) snprintf(s, sizeof(s), "%d / %d", nb[INSTANCES], ntoutes); else snprintf(s, sizeof(s), ntoutes > 1 ? _T("%d instances") : _T("%d instance"), ntoutes);
        droite(fin, 42, 28, GRIS, s); fin -= largeur(28, s) + 20;
    }
    if(filtre[0]) {
        float w;
        snprintf(s, sizeof(s), "« %s »", filtre);
        w = largeur(28, s); if(w > 260) w = 260;
        contour(fin - w - 24, 34, w + 24, 44, 2, VERT); texte(fin - w - 12, 42, 28, CLAIR, 260, s); fin -= w + 44;
    }
    if(mv.etat != MAJ_RIEN) {
        float wm, place = fin - debut - 88, mx;
        snprintf(s, sizeof(s), mv.etat == MAJ_PRETE ? _T("Mise à jour %s prête  ·  OPTIONS") : mv.etat == MAJ_ENCOURS ? _T("Mise à jour %s en cours  ·  OPTIONS") : _T("Mise à jour %s disponible  ·  OPTIONS"), mv.version);
        wm = largeur(24, s); if(wm > place) wm = place;
        mx = 652;
        if(mx - wm / 2 - 26 < debut + 16) mx = debut + 42 + wm / 2;
        if(mx + wm / 2 + 14 > fin - 16) mx = fin - 30 - wm / 2;
        rect(mx - wm / 2 - 26, 38, wm + 40, 36, PANNEAU); disque(mx - wm / 2 - 10, 56, 5, VERT);
        centre(mx, 43, 24, CLAIR, wm + 1, s);
    }
}
static void rienTrouve(float y) {
    char s[200];
    snprintf(s, sizeof(s), _T("Aucune instance ne correspond à « %s »"), filtre);
    centre(640, y, 32, CLAIR, 1152, s);
}
/* Comme texte(), mais jamais rétréci : en grille, rien sous 24 points. */
static void coupe(float x, float y, float taille, unsigned c, float max, const char *s) { entier = 1; texte(x, y, taille, c, max, s); entier = 0; }
#define CARTE_L 276.f
#define CARTE_H 172.f
static void carteGrille(const Ligne *l, float x, float y, int ici, float f) {
    float e = ici ? 5 * f : 0, w = CARTE_L + 2 * e, h = CARTE_H + 2 * e;
    unsigned fort = ici ? FOND : CLAIR, faible = ici ? 0xFF4A423Cu : GRIS;
    x -= e; y -= e;
    if(ici) { rect(x - 8, y - 4, w + 16, h + 16, 0x60000000u); contour(x - 4, y - 4, w + 8, h + 8, 4, VERT); }
    if(!SPECIALE(l)) {
        char mc[32], ch[64], nom[16];
        const Theme *t;
        Niveau k;
        float wn;
        decouper(l, mc, ch);
        t = themeDe(ch); k = niveauDe(mc, ch);
        degrade(x, y, w, 84, t->ciel, t->sol);
        relief(x + w * .66f, y + 30, 10, 4, hache(l->nom), t);
        degrade(x, y, w, 52, 0xA0000000u, 0);
        texte(x + 12, y + 8, 38, CLAIR, 150, mc);
        if(*ch) snprintf(nom, sizeof(nom), "%.*s", (int)strcspn(ch, " "), ch); else snprintf(nom, sizeof(nom), "Vanilla");
        wn = largeur(24, nom) + 16;
        rect(x + w - wn, y + 54, wn, 30, 0xD0100D0Bu); texte(x + w - wn + 8, y + 56, 24, CLAIR, 0, nom);
        rect(x, y + 84, w, h - 84, ici ? CLAIR : PANNEAU);
        coupe(x + 12, y + 92, 28, fort, w - 24, l->nom);
        if(l->installe) texte(x + 12, y + 134, 24, ROUGE, w - 24, _T("Installation à terminer"));
        else {
            symbole(x + 12, y + 134, k.niveau);
            coupe(x + 46, y + 134, 24, faible, w - 52, compatMot(k.niveau, k.emu, CARTE_L - 52));
        }
    } else {
        degrade(x, y, w, h, 0xFF453D34u, 0xFF231F1Au);
        contour(x + 8, y + 8, w - 16, h - 16, 2, 0x60FFFFFFu);
        if(l->extra == 1) {
            rect(x + w / 2 - 30, y + 62, 60, 14, VERT); rect(x + w / 2 - 7, y + 39, 14, 23, VERT); rect(x + w / 2 - 7, y + 76, 14, 23, VERT);
        } else {
            relief(x + w / 2 - 52, y + 48, 14, 2, 0x1234, &themes[1]);
            relief(x + w / 2 + 52, y + 48, 14, 2, 0x99, &themes[3]);
            relief(x + w / 2, y + 66, 14, 2, 0x5555, &themes[4]);
        }
        centre(x + w / 2, y + 128, 28, CLAIR, w - 24, l->nom);
    }
}
static void grille(void) {
    int n = nb[INSTANCES], c = choix[INSTANCES], i, rangs = (n + COLS - 1) / COLS;
    float t = choixAvant == c ? 1 : avancee(choixDepuis, DUREE_CARTE), cible;
    if(c / COLS < rangeeHaute) rangeeHaute = c / COLS;
    if(c / COLS >= rangeeHaute + PAGE_G / COLS) rangeeHaute = c / COLS - PAGE_G / COLS + 1;
    if(rangeeHaute > rangs - PAGE_G / COLS) rangeeHaute = rangs - PAGE_G / COLS;
    if(rangeeHaute < 0) rangeeHaute = 0;
    cible = rangeeHaute * 184.f;
    if(defilG < 0) defilG = cible;
    else defilG += (cible - defilG) * (1 - expf(-(float)(maintenant - defilT) / 70000.f));
    defilT = maintenant;
    for(i = 0; i < n; i++) {
        float y = 100 + i / COLS * 184 - defilG;
        if(i != c && y > -CARTE_H && y < 650) carteGrille(&listes[INSTANCES][i], 58 + i % COLS * 296, y, 0, 0);
    }
    if(c < n) carteGrille(&listes[INSTANCES][c], 58 + c % COLS * 296, 100 + c / COLS * 184 - defilG, 1, t);
    if(rangs > PAGE_G / COLS) {
        float H = 540, h = H * (PAGE_G / COLS) / rangs;
        if(h < 24) h = 24;
        rect(1244, 100, 6, H, PANNEAU); rect(1244, 100 + (H - h) * defilG / ((rangs - PAGE_G / COLS) * 184.f), 6, h, GRIS);
    }
    if(!ntoutes) paragraphe(140, 320, 28, GRIS, 1000, 3, _T("Aucune instance pour l'instant : créez-en une, ou choisissez un modpack."));
    else if(!n) rienTrouve(320);
}
static void accueil(const char *adresse) {
    int n = nb[INSTANCES], c = choix[INSTANCES], i;
    Ligne *l = &listes[INSTANCES][c];
    float t = avancee(choixDepuis, DUREE_CARTE), defil, x = 0, w, cx = 640;
    char s[200], mc[32], ch[64];
    if(!carrousel) {
        grille();
        degrade(0, 0, 1280, 90, 0xFF332A22u, 0xFF2F261Fu);        /* ce qui défile passe sous le titre et la légende */
        rect(0, 646, 1280, 6, 0xFF17130Fu);
        enteteAccueil(adresse);
        return;
    }
    enteteAccueil(adresse);
    if(n == 0) { rienTrouve(300); return; }
    if(choixAvant >= n) choixAvant = c;
    if(!ntoutes) centre(640, 116, 28, GRIS, 1100, _T("Aucune instance pour l'instant : créez-en une, ou choisissez un modpack."));
    defil = defilement(choixAvant, n) * (1 - t) + defilement(c, n) * t;
    for(i = 0; i < n; i++) {
        float f = i == c ? (c == choixAvant ? 1 : t) : i == choixAvant ? 1 - t : 0, cote = CARTE + (GRANDE - CARTE) * f, gx = x - defil;
        x += cote + ECART;
        if(gx > 1290 || gx + cote < -10) continue;
        if(i != c) carte(&listes[INSTANCES][i], listes[INSTANCES][i].id[0] ? 0 : listes[INSTANCES][i].extra, gx, 282 - cote / 2, cote, f);
    }
    {   /* la carte choisie par-dessus ses voisines */
        float f = c == choixAvant ? 1 : t, cote = CARTE + (GRANDE - CARTE) * f, gx = c * (CARTE + ECART) + (choixAvant < c ? (GRANDE - CARTE) * (1 - t) : 0) - defil;
        carte(l, SPECIALE(l) ? l->extra : 0, gx, 282 - cote / 2, cote, f);
    }
    if(defil > -60) { disque(30, 282, 20, 0xE0100D0Bu); flecheG(21, 282, 11, CLAIR); }
    if(defil + 1210 < n * CARTE + (n - 1) * ECART + GRANDE - CARTE - 1) { disque(1250, 282, 20, 0xE0100D0Bu); flecheD(1259, 282, 11, CLAIR); }
    centre(cx, 433, 46, CLAIR, 1152, l->nom);
    if(!SPECIALE(l)) {
        decouper(l, mc, ch);
        snprintf(s, sizeof(s), "Minecraft %s  ·  %s", mc, *ch ? ch : "Vanilla");
        if(l->installe) {
            char t[240];
            snprintf(t, sizeof(t), "%s  ·  %s", s, _T("Installation à terminer"));
            centre(cx, 481, 28, ROUGE, 1152, t);
        } else {   /* la version, puis le symbole et la compatibilité écrite en entier */
            Niveau k = niveauDe(mc, ch);
            const char *m = compatMot(k.niveau, k.emu, 700);
            float wm = largeur(28, m);
            w = largeur(28, s); if(w > 1100 - wm - 70) w = 1100 - wm - 70;
            x = cx - (w + wm + 70) / 2;
            texte(x, 481, 28, GRIS, w + 1, s);
            symbole(x + w + 36, 481 + 2, k.niveau);
            texte(x + w + 70, 481, 28, CLAIR, 0, m);
        }
        w = actionLargeur(_T("Jouer")) + actionLargeur(_T("Options")) - 16;
        x = action(cx - w / 2, 516, CROIX, _T("Jouer"), 1);
        action(x, 516, CARRE, _T("Options"), 0);
    } else {
        const char *r = l->extra == 1 ? _T("Créer") : _T("Voir");
        centre(cx, 481, 28, GRIS, 1152, l->detail);
        action(cx - (actionLargeur(r) - 16) / 2, 516, CROIX, r, 1);
    }
}
/* Le signe des décimales, et une date « jj/mm/aaaa » écrite comme on la lit dans la langue. */
static char virgule(void) { int l = langue(); return l == L_EN || l == L_AR || l >= L_JA ? '.' : ','; }
static const char *date(const char *d, char o[16]) {
    int l = langue();
    if((l != L_EN && l != L_HU && (l < L_JA || l == L_AR)) || strlen(d) < 10) return d;
    snprintf(o, 16, "%.4s-%.2s-%.2s", d + 6, d + 3, d);
    return o;
}
static void nombre(char *o, int max, int v) {
    char *p;
    snprintf(o, max, v >= 1000000 ? "%.1f M" : v >= 1000 ? "%.0f k" : "%.0f", v >= 1000000 ? v / 1e6 : v >= 1000 ? v / 1e3 : (double)v);
    if((p = strchr(o, '.')) != NULL) *p = virgule();
}
static void coche(float x, float y, unsigned c) { trait(x, y, x + 6, y + 6, 4, c); trait(x + 4, y + 6, x + 16, y - 7, 4, c); }
/* par niveau : pas testée, cassé, bronze, argent, or, platine */
static const unsigned teintes[] = { GRIS, ROUGE, 0xFF3C82CDu, 0xFFD8D0C8u, 0xFF3CC8F4u, 0xFFF4DC9Cu };
/* Compatibilité : la forme dit le niveau autant que la couleur. « ? » pas testée, pastille barrée d'une croix (cassé),
 * triangle « ! » (bronze), anneau coché (argent), pastille cochée (or), pastille à étoile (platine). y : haut du texte voisin. */
static void symbole(float x, float y, int niveau) {
    float cx = x + 13, cy = y + 14;
    unsigned c;
    int i;
    if(niveau < 0 || niveau > 5) niveau = 0;
    c = teintes[niveau];
    if(niveau == 2) {
        triangle(cx, cy - 17, cx + 17, cy + 13, cx - 17, cy + 13, FOND);         /* liseré : lisible aussi sur la ligne claire */
        triangle(cx, cy - 14, cx + 14, cy + 11, cx - 14, cy + 11, c);
        rect(cx - 2, cy - 6, 4, 10, FOND); rect(cx - 2, cy + 6, 4, 4, FOND);
        return;
    }
    disque(cx, cy, 15, FOND);
    disque(cx, cy, 13, c);
    if(niveau == 5) for(i = 0; i < 5; i++) {            /* une étoile */
        float a = i * 1.2566f - 1.5708f;
        triangle(cx + 11 * cosf(a), cy + 11 * sinf(a), cx + 4.5f * cosf(a - .628f), cy + 4.5f * sinf(a - .628f), cx + 4.5f * cosf(a + .628f), cy + 4.5f * sinf(a + .628f), FOND);
        triangle(cx, cy, cx + 4.5f * cosf(a - .628f), cy + 4.5f * sinf(a - .628f), cx + 4.5f * cosf(a + .628f), cy + 4.5f * sinf(a + .628f), FOND);
    }
    else if(niveau == 4) { trait(cx - 7, cy, cx - 2, cy + 5, 4, FOND); trait(cx - 3, cy + 5, cx + 7, cy - 5, 4, FOND); }
    else if(niveau == 3) { disque(cx, cy, 10, FOND); trait(cx - 6, cy, cx - 2, cy + 4, 3, c); trait(cx - 3, cy + 4, cx + 6, cy - 4, 3, c); }
    else if(niveau == 1) { trait(cx - 5, cy - 5, cx + 5, cy + 5, 4, CLAIR); trait(cx + 5, cy - 5, cx - 5, cy + 5, 4, CLAIR); }
    else centre(cx, y + 2, 24, FOND, 0, "?");
}
/* « Compatibilité : Or » si les libellés de la langue tiennent tous dans la place, sinon le mot seul : un même écran ne mélange
 * pas les deux. emu : la seule source est l'émulateur, on le dit. */
static const char *compatMot(int niveau, int emu, float place) {
    static const char *const longs[] = { "Compatibilité : non testée", "Compatibilité : Cassé", "Compatibilité : Bronze", "Compatibilité : Argent", "Compatibilité : Or", "Compatibilité : Platine" };
    static char t[4][160];
    static int k;
    const char *m;
    int i;
    if(niveau < 0 || niveau > 5) niveau = 0;
    for(i = 0; i < 6 && largeur(24, _T(longs[i])) <= place; i++) ;
    m = i < 6 ? _T(compatNom(niveau)) : _T(longs[niveau]);
    if(!emu) return m;
    k = (k + 1) % 4;
    snprintf(t[k], sizeof(t[k]), "%s · " COMPAT_SHADPS4, m);
    if(largeur(24, t[k]) > place) snprintf(t[k], sizeof(t[k]), "%s · " COMPAT_SHADPS4, _T(compatNom(niveau)));
    return t[k];
}
static void compatLigne(float x, float y, float w, const char *mc, const char *ch, const char *nom) {
    Niveau k = niveauDe(mc, ch);
    char s[160];
    int v = k.niveau;
    symbole(x, y, v);
    if(nom) texte(x + 40, y, 24, v ? CLAIR : GRIS, 130, nom);
    {   /* sans nom de chargeur devant, le libellé entier */
        const char *m = v == 0 ? _T("Pas testée, peut marcher") : nom ? _T(compatNom(v)) : compatMot(v, 0, w - 200);
        if(v > 1 && k.ips) snprintf(s, sizeof(s), _T("%s, %d images/s"), m, k.ips); else snprintf(s, sizeof(s), "%s", m);
        if(k.emu) strncat(s, " · " COMPAT_SHADPS4, sizeof(s) - strlen(s) - 1);
        else if(k.robot && k.niveau) { strncat(s, " · ", sizeof(s) - strlen(s) - 1); strncat(s, _T(COMPAT_AUTO), sizeof(s) - strlen(s) - 1); }
    }
    texte(x + (nom ? 176 : 40), y, 24, v ? CLAIR : GRIS, w - (nom ? 176 : 40), s);
}
static void rangees(void);
static void liste(void) {
    int n = nb[page], c = choix[page], i;
    float t = avancee(choixDepuis, DUREE_LIGNE), py, w = n > VUES ? 488 : 496;
    if(page == MODS || page == PACKS || page == PRESENTS) { rangees(); return; }
    if(c < haut[page]) haut[page] = c;
    if(c >= haut[page] + VUES) haut[page] = c - VUES + 1;
    if(n > 0 && haut[page] > n - 1) haut[page] = 0;
    py = LISTE_Y + (c - haut[page]) * LIGNE_PAS;
    if(t < 1 && choixAvant >= haut[page] && choixAvant < haut[page] + VUES) py = LISTE_Y + (choixAvant - haut[page] + (c - choixAvant) * t) * LIGNE_PAS;
    for(i = 0; i < VUES && haut[page] + i < n; i++) rect(64, LISTE_Y + i * LIGNE_PAS, w, 64, 0xB02B2520u);
    if(n > 0) {                             /* la sélection : une plaque claire et une pointe, pas seulement une couleur */
        rect(64, py, w, 64, CLAIR); rect(64, py, 8, 64, VERT);
        flecheD(64 + w + 10, py + 32, 10, CLAIR);
    }
    for(i = 0; i < VUES && haut[page] + i < n; i++) {
        Ligne *l = &listes[page][haut[page] + i];
        float y = LISTE_Y + i * LIGNE_PAS, d = 0;
        int sous = fabsf(y - py) < 34;
        unsigned fort = sous ? FOND : CLAIR, faible = sous ? 0xFF4A423Cu : GRIS;
        if(page == VERSIONS) {
            Niveau k = niveauMeilleur(l->nom);
            int v = k.niveau;
            {
                const char *m = compatMot(v, k.emu, 300);
                droite(64 + w - 16, y + 19, 24, faible, m);
                d = largeur(24, m) + 56;
                symbole(64 + w - d, y + 19, v);
                d += 8;
            }
        }
        else if(page == CHARGEURS && l->extra) { droite(64 + w - 16, y + 19, 24, faible, l->id); d = largeur(24, l->id) + 16; }
        if((page == REGLAGES_JEU || page == REGLAGES_AVANCES) && l->auteur[0]) { float v = largeur(26, l->auteur); if(v > 200) v = 200; texte(64 + w - 16 - v, y + 18, 26, faible, 200, l->auteur); d = v + 8; }
        if(page == COMPTES && profilCoche(l->id)) { coche(64 + w - 38, y + 32, sous ? FOND : VERT); d = 48; }
        if(page == CONSEILS && l->installe) { coche(64 + w - 38, y + 32, sous ? FOND : VERT); d = 48; }
        texte(88, y + 16, 30, fort, w - 40 - d, l->nom);
    }
    if(n > VUES) {
        float H = VUES * LIGNE_PAS - 4, h = H * VUES / n;
        rect(562, LISTE_Y, 6, H, PANNEAU); rect(562, LISTE_Y + (H - h) * haut[page] / (n - VUES), 6, h, GRIS);
    }
}
static void banniere(const Theme *t, unsigned graine, float x, float y, float w, float h) {
    degrade(x, y, w, h, t->ciel, t->sol);
    relief(x + w * .72f, y + h * .2f, h * .095f, 6, graine, t);
    relief(x + w * .24f, y + h * .46f, h * .08f, 4, graine * 31 + 7, t);
}
/* GnmScale : état, installation à faire soi-même ou interrupteur, et à qui il est. */
static void panneauGreffon(float x, float w) {
    const char *const etapes[] = { _T("Copiez son PKG dans /data/pkg, ou sur une clé USB."), _T("Installez-le avec le Package Installer de GoldHEN."), _T("Ouvrez l'application GnmScale une fois.") };
    int actif = greffon.etat == GREFFON_ACTIF, i;
    unsigned c = actif ? VERT : greffon.etat == GREFFON_COUPE ? 0xFF4FB4F0u : GRIS;
    float y = 180;
    texte(x, 118, 40, CLAIR, w, "GnmScale");
    disque(x + 9, y + 15, 9, c);
    texte(x + 30, y, 28, CLAIR, w - 30, greffon.etat == GREFFON_ABSENT ? _T("Pas installé") : actif ? _T("Installé, actif pour Minecraft") : _T("Installé, coupé"));
    rect(x, 222, w, 2, RELIEF);
    y = 236;
    if(greffon.etat == GREFFON_ABSENT) {
        for(i = 0; i < 3; i++) {
            char n[2] = { '1' + i, 0 };
            disque(x + 14, y + 15, 14, RELIEF); centre(x + 14, y + 2, 24, CLAIR, 0, n);
            y += paragraphe(x + 40, y + 1, 24, CLAIR, w - 40, 2, etapes[i]) + 14;
        }
        paragraphe(x, y + 8, 24, greffon.pkg ? VERT : GRIS, w, 2, greffon.pkg ? _T("Un PKG GnmScale est déjà dans /data/pkg : passez à l'étape 2.") : _T("Aucun PKG GnmScale trouvé dans /data/pkg."));
    } else {
        if(greffon.illisible) y += paragraphe(x, y, 24, ROUGE, w, 3, _T("plugins.ini est illisible ou inattendu : le launcher n'y touche pas.")) + 10;
        else if(greffon.partout) y += paragraphe(x, y, 24, CLAIR, w, 3, _T("Sa ligne est dans [default] : toutes les applications le chargent. Le launcher ne modifie pas cette section.")) + 10;
        else {                          /* interrupteur */
            rect(x, y, 84, 40, actif ? VERT : RELIEF); disque(actif ? x + 64 : x + 20, y + 20, 16, CLAIR);
            texte(x + 100, y + 6, 28, CLAIR, w - 100, _T("Pour Minecraft"));
            y += 56;
        }
        y += paragraphe(x, y, 24, CLAIR, w, 2, _T("Le changement vaut au prochain démarrage de l'application.")) + 8;
        y += paragraphe(x, y, 24, GRIS, w, 3, _T("Les réglages fins se font dans l'application GnmScale. Les plugins doivent être activés dans GoldHEN.")) + 8;
        paragraphe(x, y, 24, GRIS, w, 2, _T("Compatibilité avec ce launcher pas encore vérifiée."));
    }
    rect(x, 506, w, 2, RELIEF);
    paragraphe(x, 514, 24, GRIS, w, 2, _T("GnmScale, par son développeur ; projet indépendant, non fourni avec ce launcher."));
}
/* La mise à jour : versions, notes, avancement, et l'installation d'office. */
static void panneauMaj(float x, float w) {
    char s[160];
    float y = 180;
    texte(x, 118, 40, CLAIR, w, _T("Mise à jour"));
    snprintf(s, sizeof(s), _T("Version installée : %s"), VERSION_LANCEUR);
    texte(x, y, 28, GRIS, w, s);
    if(mv.etat == MAJ_RIEN) paragraphe(x, 236, 28, CLAIR, w, 3, _T("Aucune mise à jour disponible."));
    else {
        snprintf(s, sizeof(s), _T("Version proposée : %s"), mv.version);
        texte(x, 216, 28, CLAIR, w, s);
        if(mv.taille > 0) { snprintf(s, sizeof(s), _T("À télécharger : %.1f Mo"), mv.taille / 1048576.); texte(x, 252, 24, GRIS, w, s); }
        rect(x, 290, w, 2, RELIEF);
        paragraphe(x, 300, 24, CLAIR, w, 5, mv.notes);
        if(mv.etat == MAJ_ENCOURS) {
            float part = mv.taille > 0 ? (float)mv.recu / mv.taille : 0;
            snprintf(s, sizeof(s), _T("Téléchargement : %.1f sur %.1f Mo"), mv.recu / 1048576., mv.taille / 1048576.);
            texte(x, 450, 24, CLAIR, w, s);
            rect(x, 482, w, 14, FOND); rect(x, 482, w * (part > 1 ? 1 : part), 14, VERT);
        } else if(mv.etat == MAJ_PRETE) paragraphe(x, 450, 24, VERT, w, 2, _T("Prête : elle sera mise en place au prochain démarrage."));
        else if(mv.erreur[0]) paragraphe(x, 444, 24, ROUGE, w, 2, mv.erreur);
        else if(mv.ratee) paragraphe(x, 444, 24, ROUGE, w, 2, _T("Cette version n'a pas démarré : l'ancienne a été remise."));
    }
    rect(x, 506, w, 2, RELIEF);
    rect(x, 520, 84, 40, mv.automatique ? VERT : RELIEF); disque(mv.automatique ? x + 64 : x + 20, 540, 16, CLAIR);
    texte(x + 100, 526, 28, CLAIR, w - 100, _T("Installer automatiquement"));
}
static void panneauLangue(float x, float w) {
    char s[160];
    texte(x, 118, 40, CLAIR, w, _T("Langue"));
    snprintf(s, sizeof(s), _T("Langue actuelle : %s"), langueNom(langue()));
    texte(x, 180, 28, CLAIR, w, s);
    if(langueChoisie() < 0) texte(x, 218, 24, GRIS, w, _T("Automatique (langue de la console)"));
    rect(x, 264, w, 2, RELIEF);
    paragraphe(x, 280, 28, CLAIR, w, 3, _T("La langue du launcher et du jeu, dans toutes les instances."));
}
/* La présentation de l'accueil : les deux, en petit, celle qui sert entourée. */
static void panneauVue(float x, float w) {
    int i, k;
    paragraphe(x, 118, 40, CLAIR, w, 2, _T("Présentation des instances"));
    for(i = 0; i < 2; i++) {
        float x0 = x + i * (w / 2 + 8), l = w / 2 - 8;
        rect(x0, 230, l, 150, FOND);
        if(i == carrousel) contour(x0 - 4, 226, l + 8, 158, 4, VERT);
        if(i == 0) for(k = 0; k < 8; k++) rect(x0 + 22 + k % 4 * (l - 36) / 4, 262 + k / 4 * 46, (l - 36) / 4 - 8, 40, k ? RELIEF : CLAIR);
        else { rect(x0 + 16, 275, 50, 50, RELIEF); rect(x0 + l / 2 - 36, 264, 72, 72, CLAIR); rect(x0 + l - 66, 275, 50, 50, RELIEF); }
        centre(x0 + l / 2, 394, 28, i == carrousel ? CLAIR : GRIS, l, i ? _T("Carrousel") : _T("Grille"));
    }
    rect(x, 450, w, 2, RELIEF);
    paragraphe(x, 468, 28, CLAIR, w, 3, _T("La façon d'afficher vos instances sur l'accueil."));
}
static void panneauDeux(float x, float w) {
    int oui = duoDefaut();
    paragraphe(x, 118, 40, CLAIR, w, 2, oui ? _T("Écran partagé : oui") : _T("Écran partagé : non"));
    rect(x + w / 2 - 140, 224, 280, 158, oui ? VERT : RELIEF); rect(x + w / 2 - 134, 230, 268, 146, FOND);     /* une télévision, un joueur en haut, l'autre en bas */
    rect(x + w / 2 - 128, 236, 256, oui ? 65 : 134, oui ? VERT : RELIEF);
    if(oui) rect(x + w / 2 - 128, 305, 256, 65, RELIEF);
    rect(x, 410, w, 2, RELIEF);
    paragraphe(x, 428, 28, CLAIR, w, 4, listes[page][choix[page]].detail);
}
/* Seulement si une version Debug est posée sur la console : textes pour qui développe, non traduits. */
static void panneauDebug(float x, float w) {
    int actif = debugActif(MAJ_RACINE);
    texte(x, 118, 40, CLAIR, w, "Version Debug");
    rect(x, 184, 84, 40, actif ? VERT : RELIEF); disque(actif ? x + 64 : x + 20, 204, 16, CLAIR);
    texte(x + 100, 190, 28, CLAIR, w - 100, actif ? "En marche" : "Coupée");
    rect(x, 264, w, 2, RELIEF);
    paragraphe(x, 280, 28, CLAIR, w, 3, "Ouvre l'accès SSH à la clé du développeur, avec les outils d'essai et le journal.");
    paragraphe(x, 390, 24, GRIS, w, 2, "Les mises à jour automatiques attendent le retour à la version normale.");
    paragraphe(x, 470, 24, GRIS, w, 2, "Si elle ne démarre pas, la version normale revient au lancement suivant.");
}
static void panneauDetail(void) {
    Ligne *l = &listes[page][choix[page]];
    const float x = 584, w = 632, tx0 = 608, tw = 584;
    float y;
    char s[256], mc[32], ch[64];
    rect(x, LISTE_Y, w, 472, 0xC0231F1Au);
    if(nb[page] == 0) { centre(x + w / 2, 320, 30, GRIS, 560, _T("Rien à afficher ici.")); return; }
    if(page == PARAMETRES) { if(strcmp(l->id, "maj") == 0) panneauMaj(tx0, tw); else if(strcmp(l->id, "langue") == 0) panneauLangue(tx0, tw); else if(strcmp(l->id, "debug") == 0) panneauDebug(tx0, tw); else if(strcmp(l->id, "vue") == 0) panneauVue(tx0, tw); else if(strcmp(l->id, "deux") == 0) panneauDeux(tx0, tw); else if(!strcmp(l->id, "rapport")) panneauRapport(tx0, tw); else if(!strcmp(l->id, "stockage")) panneauStockage(tx0, tw); else if(!strcmp(l->id, "compte")) panneauCompte(tx0, tw); else if(!strcmp(l->id, "github")) panneauGithub(tx0, tw); else if(!strcmp(l->id, "partage")) panneauPartage(tx0, tw); else panneauGreffon(tx0, tw); return; }
    if(page == REGLAGES_JEU || page == REGLAGES_AVANCES) { panneauReglage(l, tx0, tw); return; }
    if(page == COMPTES) {
        y = 118 + paragraphe(tx0, 118, 40, CLAIR, tw, 2, l->nom) + 20;
        rect(tx0, y, tw, 2, RELIEF);
        y += 24 + paragraphe(tx0, y + 24, 28, strcmp(l->id, "-") ? CLAIR : ROUGE, tw, 4, l->detail);
        if(profilCoche(l->id)) paragraphe(tx0, y + 24, 26, VERT, tw, 2, _T("Les parties se jouent sous ce nom."));
    } else if(page == CONSEILS) {
        y = 118 + paragraphe(tx0, 118, 40, CLAIR, tw, 2, l->nom) + 20;
        rect(tx0, y, tw, 2, RELIEF);
        paragraphe(tx0, y + 24, 28, CLAIR, tw, 5, l->detail);
    } else if(page == OPTIONS) {
        decouper(&fiche, mc, ch);
        banniere(themeDe(ch), hache(fiche.nom), x, LISTE_Y, w, 200);
        y = 320 + paragraphe(tx0, 320, 40, CLAIR, tw, 2, fiche.nom);
        snprintf(s, sizeof(s), "Minecraft %s  ·  %s", mc, *ch ? ch : "Vanilla");
        texte(tx0, y + 4, 28, GRIS, tw, s);
        rect(tx0, y + 48, tw, 2, RELIEF);
        paragraphe(tx0, y + 64, 28, strcmp(l->id, "supprimer") == 0 ? ROUGE : CLAIR, tw, 3, l->detail);
    } else if(page == VERSIONS) {
        banniere(&themes[0], hache(l->nom), x, LISTE_Y, w, 200);
        snprintf(s, sizeof(s), "Minecraft %s", l->nom); texte(tx0, 320, 48, CLAIR, tw, s);
        if(strlen(l->detail) >= 10 && l->detail[4] == '-') {
            char d[16], o[16];
            snprintf(d, sizeof(d), "%.2s/%.2s/%.4s", l->detail + 8, l->detail + 5, l->detail);
            snprintf(s, sizeof(s), _T("Sortie le %s"), date(d, o)); texte(tx0, 376, 28, GRIS, tw, s);
        }
        rect(tx0, 410, tw, 2, RELIEF);
        if(mcImpossible(l->nom)) {
            snprintf(s, sizeof(s), _T("Minecraft %s demande des bibliothèques que ce launcher n'a pas encore : elle ne peut pas démarrer."), l->nom);
            paragraphe(tx0, 432, 28, CLAIR, tw, 5, s);
        } else if(niveauMeilleur(l->nom).niveau) {
            int i;
            texte(tx0, 416, 24, VERT, tw, _T("Compatibilité PS4"));
            for(i = 0; i < 5; i++) compatLigne(tx0, 445 + i * 26, tw, l->nom, nomsChargeurs[i][0], _T(nomsChargeurs[i][1]));
        } else paragraphe(tx0, 446, 30, CLAIR, tw, 2, _T("Pas testée sur PS4 : elle peut marcher."));
    } else if(page == CHARGEURS) {
        const Theme *t = themeDe(l->nom);
        const char *quoi = l->extra == 1 ? _T("Le plus répandu pour les mods des versions 1.7 à 1.20.1.") : l->extra == 2 ? _T("Le successeur de Forge, courant à partir de 1.20.2.") : l->extra == 3 ? _T("Chargeur léger, courant à partir de 1.14.")
                         : l->extra == 4 ? _T("Proche de Fabric, dont il reprend la plupart des mods.") : _T("Minecraft tel quel. Aucun mod ne pourra être ajouté.");
        banniere(t, hache(l->nom), x, LISTE_Y, w, 200);
        texte(tx0, 320, 48, CLAIR, tw, l->nom);
        texte(tx0, 376, 28, GRIS, tw, l->detail);
        rect(tx0, 424, tw, 2, RELIEF);
        paragraphe(tx0, 440, 28, CLAIR, tw, 2, quoi);
        texte(tx0, 510, 24, GRIS, tw, _T("Compatibilité mesurée sur PS4, sans mods ajoutés :"));
        compatLigne(tx0, 542, tw, minecraft, l->extra ? l->nom : "", NULL);
    }
}
/* ---- images de Modrinth ---- */
static void quadImage(int t, float x, float y, float w, float h, float u0, float v0, float u1, float v1) {
    float p[8] = { x, y, x + w, y, x + w, y + h, x, y + h };
    unsigned q[4] = { 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu };
    vider(); courante = t;
    quad4(p, u0, v0, u1, v1, q);
    vider(); courante = 0;
}
/* couvrir : la case est remplie, l'image rognée ; sinon elle y tient entière. 0 : pas (encore) d'image. */
static int image(const char *url, int genre, float x, float y, float w, float h, int couvrir) {
    int l = 0, hl = 0, t = url && *url ? imagesTex(url, genre, &l, &hl) : 0;
    float r, c;
    if(t <= 0 || l <= 0 || hl <= 0) return 0;
    r = (float)l / hl; c = w / h;
    if(couvrir) {
        float du = r > c ? (1 - c / r) / 2 : 0, dv = r < c ? (1 - r / c) / 2 : 0;
        quadImage(t, x, y, w, h, du, dv, 1 - du, 1 - dv);
    } else {
        float ow = r > c ? w : h * r, oh = r > c ? w / r : h;
        quadImage(t, x + (w - ow) / 2, y + (h - oh) / 2, ow, oh, 0, 0, 1, 1);
    }
    return 1;
}
/* L'icône d'un projet, sinon un bloc aux couleurs tirées de son nom. */
static void icone(const char *url, const char *nom, float x, float y, float c) {
    unsigned h = hache(nom);
    const Theme *t = &themes[h % 6];
    rect(x, y, c, c, 0xFF100D0Bu);
    if(image(url, IMG_ICONE, x, y, c, c, 0)) return;
    degrade(x, y, c, c, t->ciel, t->sol);
    relief(x + c / 2, y + c * .51f, c * .18f, 2, h, t);
}

/* ---- listes de mods et de modpacks ---- */
#define RANGEE_PAS 96
static float pastille(float x, float y, const char *s, unsigned fond, unsigned encre) {
    float w = largeur(24, s) + 20;
    rect(x, y, w, 30, fond); texte(x + 10, y + 2, 24, encre, 0, s);
    return w;
}
/* Les sections du contenu : L2, les onglets que l'instance permet, R2. */
static void onglets(void) {
    int i, s = section();
    float x = 64, total = 0, taille, marge = 36;
    for(taille = 26; ; marge -= 4) {
        for(total = 0, i = 0; i < SECTIONS; i++) if(permis[i]) total += largeur(taille, _T(nomsSection[i])) + marge + 6;
        if(total <= 1060 || marge <= 12) break;
        if(taille > 24) taille = 24;
    }
    rect(x, 99, 36, 26, RELIEF); centre(x + 18, 100, 24, CLAIR, 0, "L2"); x += 46;
    for(i = 0; i < SECTIONS; i++) if(permis[i]) {
        const char *nom = _T(nomsSection[i]);
        float w = largeur(taille, nom) + marge;
        rect(x, 92, w, 40, i == s ? CLAIR : PANNEAU);
        if(i == s) rect(x, 132, w, 4, VERT);
        centre(x + w / 2, 98, taille, i == s ? FOND : GRIS, 0, nom);
        x += w + 6;
    }
    rect(x + 4, 99, 36, 26, RELIEF); centre(x + 22, 100, 24, CLAIR, 0, "R2");
}
/* Catégories en pastilles (celles d'à côté restent en vue) ; le tri à droite. */
static void barreFiltres(void) {
    int s = page == PACKS ? SEC_PACKS : sorte, k = nbCategories(), i, debut = 0;
    float y = page == PACKS && !dansContenu ? 92 : 142, x, w, place;
    char t[160];
    snprintf(t, sizeof(t), _T("Tri : %s"), _T(nomsTri[tri]));
    w = largeur(24, t) + 152;
    x = 1216 - w;
    rect(x, y, w, 36, PANNEAU);
    rect(x + 8, y + 5, 112, 26, RELIEF); centre(x + 64, y + 6, 24, CLAIR, 0, "OPTIONS");
    texte(x + 132, y + 5, 24, CLAIR, 0, t);
    place = x - 16 - 64 - 56;
    for(;;) {
        float somme = 0;
        for(i = debut; i <= categorie; i++) somme += largeur(24, _T(categorieDe(s, i, 1))) + 30;
        if(somme <= place || debut >= categorie) break;
        debut++;
    }
    flecheG(66, y + 18, 9, debut || categorie ? CLAIR : GRIS);
    for(x = 88, i = debut; i < k; i++) {
        const char *nom = _T(categorieDe(s, i, 1));
        w = largeur(24, nom) + 24;
        if(x + w > 88 + place && i > categorie) break;
        rect(x, y, w, 36, i == categorie ? VERT : PANNEAU);
        texte(x + 12, y + 5, 24, i == categorie ? FOND : CLAIR, 0, nom);
        x += w + 6;
    }
    flecheD(x + 16, y + 18, 9, CLAIR);
}
/* Une ligne d'avertissement ou de conseil sous les filtres ; rend le haut de la liste. */
static float annonce(float y) {
    const char *t = NULL;
    int alerteS = 0, deux;
    if(page == PACKS) t = dansContenu ? _T("Installer un modpack crée une nouvelle instance.") : NULL;
    else if(sorte == CONTENU_SHADERS && tache == RIEN) { t = shadersAvis(chargeurShaders); alerteS = 1; }
    else if(sorte == CONTENU_RESSOURCES) t = _T("Après installation, le pack se choisit dans les options du jeu.");
    if(!t) return y;
    deux = largeur(24, t) > 1096;
    rect(64, y, 1152, deux ? 62 : 34, 0xC0231F1Au);
    rect(64, y, 6, deux ? 62 : 34, alerteS ? 0xFF3CC8F0u : VERT);
    if(alerteS) { triangle(92, y + 5, 106, y + 29, 78, y + 29, 0xFF3CC8F0u); rect(90, y + 12, 4, 8, FOND); rect(90, y + 23, 4, 4, FOND); }
    paragraphe(116, y + 3, 24, CLAIR, 1096, 2, t);
    return y + (deux ? 68 : 40);
}
static const char *etatDe(const Ligne *l, unsigned *fond) {
    const Probleme *x = problemeDe(l->id);
    if(x) { *fond = x->gravite > 1 ? 0xFF3A3AA8u : 0xFF1E6E9Au; return x->gravite > 1 ? _T("Problème") : _T("À surveiller"); }
    if(majDe(l->id)) { *fond = 0xFF9A5A1Eu; return _T("Mise à jour"); }
    *fond = 0xFF55504Au;
    if(nmajs < 0) return "";
    return l->projet[0] ? _T("À jour") : _T("Non reconnu");
}
static void rangees(void) {
    int n = nb[page], c = choix[page], i, mods = page != PRESENTS, r;
    float y0, t = avancee(choixDepuis, DUREE_LIGNE), py, w, pas, h, cote;
    char s[240], v[32];
    if(mods) barreFiltres();
    y0 = !pageContenu() ? 142 : annonce(mods ? 184 : 146);
    pas = (int)((646 - y0) / RANGEES);
    if(pas > RANGEE_PAS) pas = RANGEE_PAS;
    h = pas - 6; cote = h - 14 > 76 ? 76 : h - 14; r = RANGEES;
    w = n > r ? 1134 : 1152;
    if(n == 0) { centre(640, 370, 30, GRIS, 1100, tache != RIEN ? "" : page != PRESENTS ? _T("Rien à afficher ici.") : sorte == CONTENU_MODS ? _T("Aucun mod dans cette instance.") : sorte == CONTENU_SHADERS ? _T("Aucun shader dans cette instance.") : _T("Aucun pack de ressources dans cette instance.")); return; }
    if(c < haut[page]) haut[page] = c;
    if(c >= haut[page] + r) haut[page] = c - r + 1;
    if(haut[page] > n - 1) haut[page] = 0;
    py = y0 + (c - haut[page]) * pas;
    if(t < 1 && choixAvant >= haut[page] && choixAvant < haut[page] + r) py = y0 + (choixAvant - haut[page] + (c - choixAvant) * t) * pas;
    for(i = 0; i < r && haut[page] + i < n; i++) rect(64, y0 + i * pas, w, h, 0xD02B2520u);
    rect(64, py, w, h, CLAIR); rect(64, py, 8, h, VERT);
    for(i = 0; i < r && haut[page] + i < n; i++) {
        Ligne *l = &listes[page][haut[page] + i];
        float y = y0 + i * pas, fin = 64 + w - 16, tx1 = 98 + cote, x, haut1 = y + (h - 68) / 2, place;
        int sous = fabsf(y - py) < pas / 2;
        unsigned fort = sous ? FOND : CLAIR, faible = sous ? 0xFF4A423Cu : GRIS, fe = 0;
        const char *marque = !l->installe ? "" : l->installe == 1 ? _T("Installé") : _T("Éteint"), *etat = "", *detail = l->detail;
        float wm, we;
        if(page == PRESENTS) {
            const Probleme *pb = problemeDe(l->id);
            const MiseAJour *m = majDe(l->id);
            marque = l->installe == 2 ? _T("Éteint") : "";
            etat = etatDe(l, &fe);
            if(pb) detail = pb->texte; else if(m) { snprintf(s, sizeof(s), _T("Nouvelle version : %s"), m->nouvelle); detail = s; }
        }
        wm = *marque ? largeur(24, marque) + 20 : 0; we = *etat ? largeur(24, etat) + 20 : 0;
        icone(l->icone, l->nom, 82, y + (h - cote) / 2, cote);
        if(mods && l->extra > 0) {
            nombre(v, sizeof(v), l->extra);
            droite(fin, haut1 + 4, 30, fort, v); droite(fin, haut1 + 40, 24, faible, _T("téléchargements"));
            fin -= 210;
        }
        if(detail[0]) texte(tx1, haut1 + 40, 24, faible, fin - tx1, detail);
        place = fin - tx1 - (wm ? wm + 12 : 0) - (we ? we + 12 : 0);
        x = tx1 + texte(tx1, haut1, 30, fort, place * (l->auteur[0] ? .72f : 1), l->nom);
        if(l->auteur[0]) { char a[80]; snprintf(a, sizeof(a), _T("par %s"), l->auteur); texte(x + 14, haut1 + 5, 24, faible, tx1 + place - x - 14, a); }
        if(we) { pastille(fin - we, haut1 + 1, etat, fe, CLAIR); fin -= we + 12; }
        if(wm) pastille(fin - wm, haut1 + 1, marque, l->installe == 1 ? 0xFF2F6A28u : 0xFF55504Au, CLAIR);
    }
    if(n > r) {
        float H = r * pas - 6, g = H * r / n;
        if(g < 24) g = 24;
        rect(1210, y0, 6, H, PANNEAU); rect(1210, y0 + (H - g) * haut[page] / (n - r), 6, g, GRIS);
    }
}
static const char *actionProbleme(const Probleme *x) {
    return x->sorte == PB_MANQUANTE ? x->projet[0] ? _T("Voir") : _T("Chercher") : x->sorte == PB_ETEINTE ? _T("Rallumer") : _T("Éteindre");
}
static void verification(void) {
    int n = nb[VERIF], c = choix[VERIF], i;
    const float y0 = 186, pas = 90, h = 84;
    char s[200];
    float x;
    if(tache == LIRE || tache == REPARER) return;
    if(n == 0) {
        rect(340, 240, 600, 220, PANNEAU); rect(340, 240, 600, 4, VERT);
        disque(640, 310, 38, 0xFF2F6A28u); trait(622, 310, 636, 325, 7, CLAIR); trait(636, 325, 662, 296, 7, CLAIR);
        centre(640, 366, 32, CLAIR, 560, _T("Aucun problème trouvé."));
        centre(640, 412, 24, GRIS, 560, horsLigne ? _T("Vérifié hors ligne, sans Modrinth.") : _T("Dépendances, doublons et versions : tout est en ordre."));
        return;
    }
    snprintf(s, sizeof(s), _T("Problèmes trouvés : %d"), n);
    x = 64 + texte(64, 148, 28, CLAIR, 0, s) + 24;
    if(horsLigne) texte(x, 150, 24, GRIS, 1216 - x, _T("Vérifié hors ligne, sans Modrinth."));
    if(c < haut[VERIF]) haut[VERIF] = c;
    if(c >= haut[VERIF] + RANGEES) haut[VERIF] = c - RANGEES + 1;
    if(haut[VERIF] > n - 1) haut[VERIF] = 0;
    for(i = 0; i < RANGEES && haut[VERIF] + i < n; i++) {
        const Probleme *p = &problemes[haut[VERIF] + i];
        float y = y0 + i * pas, w = n > RANGEES ? 1134 : 1152, fin = 64 + w - 14, wa;
        int sous = haut[VERIF] + i == c;
        unsigned fort = sous ? FOND : CLAIR, faible = sous ? 0xFF4A423Cu : GRIS, signe1 = p->gravite > 1 ? ROUGE : 0xFF3CC8F0u;
        const char *a = actionProbleme(p);
        rect(64, y, w, h, sous ? CLAIR : 0xD02B2520u);
        rect(64, y, 8, h, p->gravite > 1 ? ROUGE : 0xFF3CC8F0u);
        triangle(108, y + 22, 130, y + 60, 86, y + 60, signe1); rect(106, y + 34, 4, 13, FOND); rect(106, y + 51, 4, 4, FOND);
        wa = largeur(24, a) + 20;
        pastille(fin - wa, y + 12, a, sous ? 0xFF2F6A28u : RELIEF, CLAIR);
        coupe(150, y + 10, 30, fort, fin - wa - 166, p->mod);
        texte(150, y + 48, 24, faible, fin - 150, p->texte);
    }
    if(n > RANGEES) {
        float H = RANGEES * pas - 6, g = H * RANGEES / n;
        if(g < 24) g = 24;
        rect(1210, y0, 6, H, PANNEAU); rect(1210, y0 + (H - g) * haut[VERIF] / (n - RANGEES), 6, g, GRIS);
    }
}

/* ---- la fiche ---- */
static const char *actionFiche(void) {
    if(mfEtat != 1) return NULL;
    if(mf.pack) return mf.compatible > 0 ? _T("Installer") : NULL;
    if(mf.installe) return mf.installe == 1 ? _T("Éteindre") : _T("Rallumer");
    return mf.compatible > 0 ? _T("Installer") : NULL;
}
static void taille(char *o, int max, long n) {
    char *p;
    if(n >= 1 << 20) snprintf(o, max, _T("%.1f Mo"), n / 1048576.); else snprintf(o, max, _T("%ld Ko"), (n + 1023) / 1024);
    if((p = strchr(o, '.')) != NULL && p[1] >= '0' && p[1] <= '9') *p = virgule();
}
static void enteteFiche(void) {
    const char *a = actionFiche();
    float x = 216, wa = 0;
    char s[240], v[32], v2[32];
    unsigned h = hache(mf.titre);
    degrade(0, 0, 1280, 212, themes[h % 6].ciel, themes[h % 6].sol);
    image(mf.entete, IMG_ENTETE, 0, 0, 1280, 212, 1);
    degrade(0, 0, 1280, 212, 0xA8100D0Bu, 0xD814110Eu);         /* le texte reste lisible sur n'importe quelle image */
    icone(mf.icone, mf.titre, 64, 36, 128);
    if(a) { wa = actionLargeur(a) - 16; action(1216 - wa, 34, CROIX, a, !mf.installe); }
    texte(x, 28, 44, CLAIR, 1216 - x - (wa ? wa + 24 : 0), mf.titre);
    if(mf.auteur[0]) { snprintf(s, sizeof(s), _T("par %s"), mf.auteur); x += texte(216, 80, 26, GRIS, 520, s) + 20; }
    if(mf.installe) pastille(x, 79, mf.installe == 1 ? _T("Installé") : _T("Installé, éteint"), mf.installe == 1 ? 0xFF2F6A28u : 0xFF55504Au, CLAIR);
    paragraphe(216, 114, 24, CLAIR, 1000, 2, mf.resume);
    if(mf.telechargements > 0) {
        nombre(v, sizeof(v), mf.telechargements);
        char d[16];
        if(mfEtat == 1) { nombre(v2, sizeof(v2), mf.abonnes); snprintf(s, sizeof(s), _T("%s téléchargements  ·  %s abonnés  ·  mis à jour le %s"), v, v2, date(mf.maj, d)); }
        else snprintf(s, sizeof(s), _T("%s téléchargements"), v);
        texte(216, 176, 24, GRIS, 1000, s);
    }
}
static void ongletsFiche(void) {
    char g[32];
    const char *noms[ONGLETS] = { _T("Description"), g, _T("Détails") };
    float x = 64;
    int i;
    if(mfEtat == 1) snprintf(g, sizeof(g), _T("Galerie (%d)"), mf.nvues); else snprintf(g, sizeof(g), "%s", _T("Galerie"));
    for(i = 0; i < ONGLETS; i++) {
        float w = largeur(28, noms[i]) + 40;
        rect(x, 224, w, 42, i == mfOnglet ? CLAIR : PANNEAU);
        if(i == mfOnglet) rect(x, 266, w, 4, VERT);
        centre(x + w / 2, 231, 28, i == mfOnglet ? FOND : GRIS, 0, noms[i]);
        x += w + 8;
    }
}
static float rubrique(float x, float y, const char *s) { texte(x, y, 24, VERT, 0, s); return y + 30; }
static void colonneFiche(void) {
    const float x = 840, w = 344;
    char mc[32] = "", ch[64] = "", s[240], v[32];
    float y = 234;
    int i;
    rect(824, 224, 392, 416, 0xD0231F1Au);
    y = rubrique(x, y, _T("Compatibilité PS4"));
    int connu;
    if(mf.pack) connu = compatFiche(x, &y, w, mf.vmc, mf.vch);
    else { decouper(&fiche, mc, ch); connu = compatFiche(x, &y, w, mc, ch); }
    if(mf.alerte[0]) {
        triangle(x + 14, y + 2, x + 28, y + 28, x, y + 28, ROUGE); rect(x + 12, y + 10, 4, 9, FOND); rect(x + 12, y + 22, 4, 4, FOND);
        y += paragraphe(x + 40, y, 24, CLAIR, w - 40, 3, mf.alerte);
    } else if(!mf.pack && mfSorte == CONTENU_SHADERS) {
        triangle(x + 14, y + 2, x + 28, y + 28, x, y + 28, 0xFF3CC8F0u); rect(x + 12, y + 10, 4, 9, FOND); rect(x + 12, y + 22, 4, 4, FOND);
        y += paragraphe(x + 40, y, 24, CLAIR, w - 40, 5, shadersAvis(chargeurShaders));
    } else if(!connu) {
        symbole(x, y, 0); y += paragraphe(x + 40, y, 24, CLAIR, w - 40, 2, mf.pack ? _T("Modpack pas testé, peut marcher") : mfSorte == CONTENU_RESSOURCES ? _T("Pas testée, peut marcher") : _T("Mod pas testé, peut marcher")) + 3;
    }

    if(!mf.pack && mfSorte == CONTENU_MODS && !connu) {          /* la jauge de l'instance, mesurée sans mods ajoutés */

        Niveau k;
        decouper(&fiche, mc, ch);
        k = niveauDe(mc, ch);
        symbole(x, y, k.niveau);
        snprintf(s, sizeof(s), _T("Jeu seul : %s"), _T(k.niveau ? compatNom(k.niveau) : "Pas testée, peut marcher"));
        if(k.emu) strncat(s, " · " COMPAT_SHADPS4, sizeof(s) - strlen(s) - 1);
        else if(k.robot && k.niveau) { strncat(s, " · ", sizeof(s) - strlen(s) - 1); strncat(s, _T(COMPAT_AUTO), sizeof(s) - strlen(s) - 1); }
        texte(x + 40, y, 24, GRIS, w - 40, s); y += 29;
    }
    y += 8;
    y = rubrique(x, y, mf.pack ? _T("Version proposée") : _T("Pour votre instance"));
    if(mf.compatible > 0) {
        texte(x, y, 24, CLAIR, w, mf.version); y += 29;
        char d[16];
        taille(v, sizeof(v), mf.taille); snprintf(s, sizeof(s), "%s  ·  %s", v, date(mf.date, d)); texte(x, y, 24, GRIS, w, s); y += 29;
        texte(x, y, 24, GRIS, w, mf.fichier); y += 29;
    } else y += paragraphe(x, y, 24, ROUGE, w, 2, mf.compatible < 0 ? _T("Versions non reçues : vérifiez le réseau.") : mf.pack ? _T("Aucune version pour le launcher.") : _T("Aucune version compatible."));
    y += 8;
    if(mf.pack) { paragraphe(x, y, 24, GRIS, w, 3, _T("L'installer crée une nouvelle instance.")); return; }
    if(mfSorte != CONTENU_MODS) { paragraphe(x, y, 24, GRIS, w, 3, _T("À choisir ensuite dans les options du jeu.")); return; }
    y = rubrique(x, y, _T("Dépendances obligatoires"));

    if(!mf.ndeps) texte(x, y, 24, GRIS, w, mf.compatible > 0 ? _T("Aucune") : _T("Inconnues"));
    for(i = 0; i < mf.ndeps && y < 606; i++, y += 29) {
        if(y + 29 >= 606 && i < mf.ndeps - 1) { snprintf(s, sizeof(s), _T("et %d autres"), mf.ndeps - i); texte(x, y, 24, GRIS, w, s); break; }
        if(mf.depsInstalle[i]) coche(x + 2, y + 12, mf.depsInstalle[i] == 1 ? VERT : GRIS); else disque(x + 9, y + 13, 4, GRIS);
        texte(x + 28, y, 24, CLAIR, w - 28, mf.deps[i]);
    }
}
static void descriptionFiche(void) {
    int i, n = visibles();
    float y = 284;
    char b[400];
    if(ntraits == 0) { paragraphe(64, y, 26, GRIS, TEXTE_L, 3, _T("Pas de description.")); return; }
    for(i = 0; i < n && mfHaut + i < ntraits; i++, y += 32) {
        Trait *t = &traits[mfHaut + i];
        snprintf(b, sizeof(b), "%.*s", t->n, t->s);
        if(t->genre == 'L') { if(t->marque) disque(72, y + 15, 4, VERT); texte(94, y, 26, CLAIR, 0, b); }
        else if(t->genre == 'T') texte(64, y - 2, 30, VERT, 0, b);
        else texte(64, y, 26, t->genre == 'C' ? GRIS : CLAIR, 0, b);
    }
    if(ntraits > n) {
        float H = 352, h = H * n / ntraits;
        if(h < 24) h = 24;
        rect(806, 284, 6, H, PANNEAU); rect(806, 284 + (H - h) * mfHaut / (ntraits - n), 6, h, GRIS);
    }
}
/* Une grande image de la galerie : l'originale si elle passe les bornes, sinon la réduite. */
static void vueFiche(float x, float y, float w, float h) {
    const Vue *v = &mf.vues[mfImage];
    const char *u = v->brute[0] && !imagesEchec(v->brute, IMG_GRANDE) ? v->brute : v->url;
    rect(x, y, w, h, 0xFF100D0Bu);
    if(!image(u, IMG_GRANDE, x, y, w, h, 0)) centre(x + w / 2, y + h / 2 - 14, 28, GRIS, w - 40, imagesEchec(u, IMG_GRANDE) ? _T("Image indisponible") : _T("Chargement de l'image\xE2\x80\xA6"));
}
static void galerieFiche(void) {
    char s[160];
    int i, k = mf.nvues < 3 ? mf.nvues : 3, premier = mfImage - 1;
    if(mf.nvues == 0) { centre(640, 420, 30, GRIS, 1100, _T("Ce projet n'a pas d'image dans sa galerie.")); return; }
    vueFiche(64, 280, 912, 322);
    if(premier > mf.nvues - k) premier = mf.nvues - k;
    if(premier < 0) premier = 0;
    for(i = 0; i < k; i++) {
        float y = 280 + i * 110;
        if(premier + i == mfImage) rect(1000, y - 4, 216, 110, VERT);
        rect(1004, y, 208, 102, 0xFF100D0Bu);
        image(mf.vues[premier + i].url, IMG_VIGNETTE, 1004, y, 208, 102, 1);
    }
    snprintf(s, sizeof(s), "%d / %d%s%s", mfImage + 1, mf.nvues, mf.vues[mfImage].titre[0] ? "  ·  " : "", mf.vues[mfImage].titre);
    texte(64, 612, 24, CLAIR, 1152, s);
}
/* Les noms de Modrinth, traduits quand ils sont dans les filtres. */
static void categoriesFrancais(char *o, int max) {
    const char *s = mf.categories;
    int n = 0, i;
    o[0] = 0;
    while(*s && n < max - 1) {
        int k = strcspn(s, ",");
        const char *nom = NULL;
        for(i = 1; i < NB_CAT_MODS && !nom; i++) if((int)strlen(categoriesMods[i][0]) == k && strncmp(s, categoriesMods[i][0], k) == 0) nom = categoriesMods[i][1];
        for(i = 1; i < NB_CAT_PACKS && !nom; i++) if((int)strlen(categoriesPacks[i][0]) == k && strncmp(s, categoriesPacks[i][0], k) == 0) nom = categoriesPacks[i][1];
        if(nom) n += snprintf(o + n, max - n, "%s%s", n ? ", " : "", _T(nom)); else n += snprintf(o + n, max - n, "%s%.*s", n ? ", " : "", k, s);
        for(s += k; *s == ',' || *s == ' '; s++) ;
    }
}
static void detailsFiche(void) {
    char t[32], a[32], cat[400], d1[16], d2[16];
    const char *cles[] = { "Minecraft", _T("Chargeurs"), _T("Fonctionne côté"), _T("Catégories"), _T("Licence"), _T("Publié le"), _T("Mis à jour le"), _T("Téléchargements"), _T("Abonnés") };
    const char *val[] = { mf.minecraft, mf.chargeurs, mf.cote, cat, mf.licence, date(mf.creee, d1), date(mf.maj, d2), t, a };
    float y = 282;
    int i;
    nombre(t, sizeof(t), mf.telechargements); nombre(a, sizeof(a), mf.abonnes);
    categoriesFrancais(cat, sizeof(cat));
    for(i = 0; i < 9; i++) {
        float h;
        texte(64, y, 24, GRIS, 210, cles[i]);
        h = paragraphe(290, y, 24, CLAIR, 510, i < 2 || i == 3 ? 2 : 1, *val[i] ? val[i] : _T("Non précisé"));
        y += h + 8;
    }
}
static void pageFiche(void) {
    if(mfGrand && mf.nvues) {
        char s[160];
        vueFiche(0, 0, 1280, 612);
        snprintf(s, sizeof(s), "%d / %d%s%s", mfImage + 1, mf.nvues, mf.vues[mfImage].titre[0] ? "  ·  " : "", mf.vues[mfImage].titre);
        centre(640, 620, 24, CLAIR, 1200, s);
        return;
    }
    enteteFiche();
    ongletsFiche();
    if(mfEtat != 1) {
        centre(640, 400, 30, mfEtat < 0 ? CLAIR : GRIS, 1100, mfEtat < 0 ? _T("La fiche n'a pas pu être chargée.") : _T("Chargement de la fiche\xE2\x80\xA6"));
        if(mfEtat < 0) centre(640, 446, 24, GRIS, 1100, _T("Vérifiez la connexion de la console, puis revenez en arrière et réessayez."));
        return;
    }
    if(mfOnglet == GALERIE) { galerieFiche(); return; }
    colonneFiche();
    if(mfOnglet == DESCRIPTION) descriptionFiche(); else detailsFiche();
}

static void titre(void) {
    static const char *const titres[] = { "", "Nouvelle instance", "Nouvelle instance", "Mods de Modrinth", "Mods installés", "Modpacks de Modrinth", "Options de l'instance", "", "Paramètres", "", "Compte Microsoft", "Réglages du jeu", "Réglages avancés", "Mods conseillés" };
    char s[220];
    float x, fin = 1216;
    if(pageContenu()) { entier = 1; x = 64 + texte(64, 30, 48, CLAIR, 620, instanceNom) + 24; entier = 0; }
    else x = 64 + texte(64, 30, 48, CLAIR, 0, _T(titres[page])) + 24;
    if(page == MODS || page == PACKS) {

        if(debutMods || nb[page] == 30) { snprintf(s, sizeof(s), _T("Page %d"), debutMods / 30 + 1); droite(fin, 42, 28, GRIS, s); fin -= largeur(28, s) + 24; }
        if(recherche[0]) {
            float w;
            snprintf(s, sizeof(s), "« %s »", recherche);
            w = largeur(28, s); if(w > 300) w = 300;
            contour(fin - w - 24, 34, w + 24, 44, 2, VERT); texte(fin - w - 12, 42, 28, CLAIR, 300, s); fin -= w + 48;
        }
    } else if(nb[page] > VUES) { snprintf(s, sizeof(s), "%d / %d", choix[page] + 1, nb[page]); droite(fin, 42, 28, GRIS, s); fin -= largeur(28, s) + 24; }
    if(page == VERSIONS) snprintf(s, sizeof(s), "%s", _T("Étape 1 sur 2 : la version"));
    else if(page == CHARGEURS) snprintf(s, sizeof(s), _T("Étape 2 sur 2 : le chargeur de mods pour %s"), minecraft);
    else if(pageContenu()) {
        char mc[32], ch[64];
        decouper(&fiche, mc, ch);
        ch[strcspn(ch, " ")] = 0;
        snprintf(s, sizeof(s), "Minecraft %s  ·  %s%s%s", mc, *ch ? ch : "Vanilla", page == PRESENTS ? "  ·  " : "", page == PRESENTS ? _T("Installés") : "");
    }
    else if(page == REGLAGES_JEU || page == REGLAGES_AVANCES || page == CONSEILS) snprintf(s, sizeof(s), "%s", instanceNom);
    else if(page == PARAMETRES) snprintf(s, sizeof(s), _T("Version %s"), VERSION_LANCEUR);

    else s[0] = 0;
    if(fin - x > 80) texte(x, 44, 28, GRIS, fin - x, s);
    if(pageContenu()) onglets();
}

static void bandeau(void) {
    float w, x, y, h;
    if(!message[0]) return;
    w = largeur(26, message); h = w > 1060 ? 76 : 46; y = 644 - h;     /* une erreur longue tient sur deux lignes */
    if(w > 1060) w = 1060;
    x = 640 - (w + 72) / 2;
    rect(x, y, w + 72, h, 0xF4100D0Bu);
    rect(x, y, 6, h, messageRouge ? ROUGE : VERT);
    if(messageRouge) { triangle(x + 30, y + 9, x + 45, y + 36, x + 15, y + 36, ROUGE); rect(x + 28, y + 18, 4, 9, FOND); rect(x + 28, y + 30, 4, 4, FOND); }
    else coche(x + 20, y + 23, VERT);
    paragraphe(x + 58, y + 10, 26, CLAIR, 1060, 2, message);
}
/* Les boutons du bas ; renvoie où ils s'arrêtent. */
static float boutonsBas(void) {
    float x = 64;
    int n = nb[page];
    if(dialogueLangue) { x = bouton(x, 660, CROIX, _T("Valider")); x = bouton(x, 660, ROND, _T("Annuler")); }
    else if(partageOuvert) { x = bouton(x, 660, GAUCHE, _T("Avis")); x = bouton(x, 660, TRIANGLE, _T("Ne pas partager")); x = bouton(x, 660, CROIX, _T("C'est envoyé")); x = bouton(x, 660, ROND, _T("Retour")); }
    else if(confirmer) { x = bouton(x, 660, GAUCHE, _T("Choisir")); x = bouton(x, 660, CROIX, _T("Valider")); x = bouton(x, 660, ROND, _T("Annuler")); }
    else if((tache != RIEN && tache != VOIR) || clavier) ;
    else if(page == INSTANCES) {
        const Ligne *l = &listes[page][choix[page]];
        ecartRole = 22;
        if(n > 0) x = bouton(x, 660, CROIX, !SPECIALE(l) ? _T("Jouer") : l->extra == 1 ? _T("Créer") : _T("Voir"));
        if(ntoutes) x = bouton(x, 660, TRIANGLE, _T("Chercher"));
        if(filtre[0]) x = bouton(x, 660, ROND, _T("Effacer"));
        if(n > 0 && !SPECIALE(l)) x = bouton(x, 660, CARRE, _T("Options"));
        if(!filtre[0]) { x = bouton(x, 660, L2, _T("Nouvelle instance")); x = bouton(x, 660, R2, _T("Modpacks")); }
        x = bouton(x, 660, REGLAGES, _T("Paramètres"));
        x += 34 - ecartRole; ecartRole = 34;
    }
    else if(page == COMPTES) {
        const char *id = listes[page][choix[page]].id;
        x = bouton(x, 660, CROIX, _T("Choisir"));
        if(strcmp(id, "@") && strcmp(id, "+") && strcmp(id, "-")) x = bouton(x, 660, CARRE, _T("Retirer"));
        x = bouton(x, 660, ROND, _T("Retour"));
    }
    else if(page == REGLAGES_JEU || page == REGLAGES_AVANCES) {
        if(n > 0) x = bouton(x, 660, GAUCHE, _T("Changer"));
        if(n > 0) x = bouton(x, 660, CARRE, page == REGLAGES_JEU ? _T("Réglages conseillés") : _T("Tout automatique"));
        if(page == REGLAGES_JEU && n > VUES) x = bouton(x, 660, L1, _T("Sauter"));
        x = bouton(x, 660, ROND, _T("Retour"));
    }
    else if(page == PARAMETRES && estOutil(listes[page][choix[page]].id)) x = boutonsOutil(x, listes[page][choix[page]].id);
    else if(page == PARAMETRES && !strcmp(listes[page][choix[page]].id, "debug")) { x = bouton(x, 660, CROIX, debugActif(MAJ_RACINE) ? "Version normale" : "Lancer la version Debug"); x = bouton(x, 660, ROND, _T("Retour")); }
    else if(page == PARAMETRES && !strcmp(listes[page][choix[page]].id, "partage")) { x = bouton(x, 660, CROIX, partageAllume ? _T("Couper") : _T("Activer")); x = bouton(x, 660, ROND, _T("Retour")); }
    else if(page == PARAMETRES && (!strcmp(listes[page][choix[page]].id, "langue") || !strcmp(listes[page][choix[page]].id, "vue") || !strcmp(listes[page][choix[page]].id, "deux"))) { x = bouton(x, 660, CROIX, _T("Changer")); x = bouton(x, 660, ROND, _T("Retour")); }
    else if(page == PARAMETRES && !strcmp(listes[page][choix[page]].id, "maj")) {
        if(mv.etat == MAJ_NOUVELLE || mv.etat == MAJ_PRETE) x = bouton(x, 660, CROIX, mv.etat == MAJ_PRETE ? _T("Redémarrer") : _T("Installer"));
        x = bouton(x, 660, CARRE, _T("Automatique")); x = bouton(x, 660, TRIANGLE, _T("Vérifier"));
        x = bouton(x, 660, ROND, _T("Retour"));
    }
    else if(page == PARAMETRES) {
        if(greffon.etat != GREFFON_ABSENT && !greffon.partout && !greffon.illisible) x = bouton(x, 660, CROIX, greffon.etat == GREFFON_ACTIF ? _T("Couper") : _T("Activer"));
        x = bouton(x, 660, TRIANGLE, _T("Vérifier à nouveau"));
        x = bouton(x, 660, ROND, _T("Retour"));
    }
    else if(page == FICHE) {
        if(mfGrand) { x = bouton(x, 660, GAUCHE, _T("Image")); x = bouton(x, 660, ROND, _T("Retour")); }
        else {
            const char *a = actionFiche();
            if(a) x = bouton(x, 660, CROIX, a);
            if(mfEtat == 1 && !mf.pack && mf.installe) x = bouton(x, 660, CARRE, _T("Retirer"));
            if(mfOnglet == GALERIE && mf.nvues) { x = bouton(x, 660, TRIANGLE, _T("Agrandir")); x = bouton(x, 660, GAUCHE, _T("Image")); }
            x = bouton(x, 660, L1, _T("Onglet"));
            if(mfOnglet == DESCRIPTION && ntraits > visibles()) x = bouton(x, 660, L2 | R2, _T("Défiler"));
            x = bouton(x, 660, ROND, _T("Retour"));
        }
    } else if(page == MODS || page == PACKS) {      /* le filtre et le tri sont écrits sur leur barre */
        if(n > 0) x = bouton(x, 660, CROIX, _T("Voir"));
        x = bouton(x, 660, TRIANGLE, _T("Chercher"));
        if(page == MODS) x = bouton(x, 660, CARRE, _T("Installés"));
        if(n == 30 || debutMods) x = bouton(x, 660, L1, _T("Page"));
        x = bouton(x, 660, ROND, _T("Retour"));
    } else if(page == VERIF) {
        int i, reparables = 0;
        for(i = 0; i < nproblemes; i++) reparables += problemes[i].reparable;
        if(n > 0) x = bouton(x, 660, CROIX, actionProbleme(&problemes[choix[VERIF]]));
        if(reparables) x = bouton(x, 660, CARRE, _T("Tout réparer"));
        x = bouton(x, 660, TRIANGLE, _T("Vérifier à nouveau"));
        x = bouton(x, 660, ROND, _T("Retour"));
    } else if(page == PRESENTS) {
        if(n > 0) {
            const Ligne *l = &listes[page][choix[page]];
            ecartRole = 24;
            x = bouton(x, 660, CROIX, l->extra ? _T("Éteindre") : _T("Rallumer"));
            x = bouton(x, 660, TRIANGLE, _T("Fiche"));
            if(majDe(l->id)) x = bouton(x, 660, CARRE, _T("Mettre à jour"));
            if(nmajs > 0) x = bouton(x, 660, REGLAGES, _T("Tout mettre à jour"));
            x = bouton(x, 660, R1, _T("Retirer"));
        }
        x = bouton(x, 660, ROND, _T("Retour"));
        x += 34 - ecartRole; ecartRole = 34;
    } else {
        if(n > 0) x = bouton(x, 660, CROIX, _T("Choisir"));
        if(page == VERSIONS && n > VUES) x = bouton(x, 660, L1, _T("Sauter"));
        x = bouton(x, 660, ROND, _T("Retour"));
    }

    return x - 34;
}
static void legende(const char *bas) {
    float place;
    if(page == INSTANCES || page == PRESENTS || page == VERIF) bas = "";        /* ces pages ont besoin de toute la ligne */

    place = 1216 - (*bas ? largeur(24, bas) + 24 : 0);
    rect(0, 652, 1280, 68, 0xC8100D0Bu);
    muet = 1;                   /* les libellés longs de certaines langues : plus petits pour ne pas couvrir l'adresse */
    for(tailleRole = 28; tailleRole > 18 && boutonsBas() > place; tailleRole -= 1) ;
    muet = 0;
    boutonsBas();
    tailleRole = 28;
    droite(1216, 664, 24, GRIS, bas);
}
static void dialogueLangues(void) {
    int i;
    rect(0, 0, 1280, 652, 0xC0000000u);
    rect(40, 40, 1200, 572, RELIEF); rect(40, 40, 1200, 4, VERT);
    texte(72, 60, 40, CLAIR, 700, _T("Langue"));
    for(i = 0; i <= L_NB; i++) {
        float x = i ? 72 + (i - 1) % GRILLE * 229 : 72, y = i ? 194 + (i - 1) / GRILLE * 80 : 120, w = i ? 220 : 1136;
        int ici = i == curseurLangue;
        if(ici) { contour(x - 4, y - 4, w + 8, 66, 4, VERT); rect(x, y, w, 58, CLAIR); }
        else rect(x, y, w, 58, PANNEAU);
        if(i == langueChoisie() + 1) rect(x + 10, y + 50, w - 20, 4, VERT);
        centre(x + w / 2, y + 13, 26, ici ? FOND : CLAIR, w - 16, i ? langueNom(i - 1) : _T("Automatique (langue de la console)"));
    }
}
/* Sur l'accueil, le clavier est bas et le voile léger : la grille se filtre au-dessus, à la frappe. */
static void dialogueClavier(void) {
    int i, bas = page == INSTANCES, pas = bas ? 50 : 60, th = bas ? 44 : 54;
    float x, y0 = bas ? 300 : 150, champ = bas ? 50 : 60, cles0 = bas ? 110 : 134, pied = bas ? 314 : 390;
    rect(0, 0, 1280, 652, bas ? 0x50000000u : 0xC0000000u);
    rect(230, y0, 820, bas ? 352 : 440, bas ? 0xF83A332Cu : RELIEF); rect(230, y0, 820, 4, VERT);
    texte(262, y0 + (bas ? 12 : 18), 30, pourProfil && message[0] ? ROUGE : GRIS, 756, pourProfil ? message[0] ? message : _T("Nom du profil hors ligne") : bas ? _T("Chercher une instance") : page == PACKS ? _T("Chercher un modpack") : sorte == CONTENU_SHADERS ? _T("Chercher un shader") : sorte == CONTENU_RESSOURCES ? _T("Chercher un pack de ressources") : _T("Chercher un mod"));

    rect(262, y0 + champ, 756, bas ? 50 : 58, FOND); x = 278 + texte(278, y0 + champ + (bas ? 6 : 10), 36, CLAIR, 720, saisie);
    if((maintenant / 500000 & 1) == 0) rect(x + 3, y0 + champ + (bas ? 7 : 11), 3, 36, VERT);
    for(i = 0; i < RANGS * COLONNES; i++) {
        char k[8] = { TOUCHE(i / COLONNES, i % COLONNES), 0 };
        float kx = 262 + i % COLONNES * 76, ky = y0 + cles0 + i / COLONNES * pas;
        int ici = i / COLONNES == ty && i % COLONNES == tx;
        if(ici) { rect(kx - 4, ky - 4, 80, th + 8, VERT); rect(kx, ky, 72, th, CLAIR); }
        else rect(kx, ky, 72, th, PANNEAU);
        if(k[0] == ' ' && pourProfil) ;
        else if(k[0] == ' ') centre(kx + 36, ky + th / 2 - 14, 28, ici ? FOND : CLAIR, 66, _T("esp."));
        else centre(kx + 36, ky + th / 2 - 19, 36, ici ? FOND : CLAIR, 0, k);
    }
    for(muet = 1, tailleRole = 28; ; tailleRole -= 1) {
        x = bouton(262, y0 + pied, CROIX, _T("Écrire")); x = bouton(x, y0 + pied, CARRE, _T("Effacer")); x = bouton(x, y0 + pied, TRIANGLE, bas || pourProfil ? _T("Valider") : _T("Chercher")); x = bouton(x, y0 + pied, ROND, bas || pourProfil ? _T("Annuler") : _T("Fermer")); if(pourProfil) x = bouton(x, y0 + pied, L1, _T("Majuscules"));
        if(!muet) break;
        if(x - 34 <= 1018 || tailleRole <= 18) { muet = 0; tailleRole += 1; }
    }
    tailleRole = 28;
}
static void dialogueTache(void) {
    float part = avance.attendus > 0 ? (float)avance.octets / avance.attendus : avance.total > 0 ? (float)avance.faits / avance.total : 0;
    char t[240];
    rect(0, 0, 1280, 652, 0xB0000000u);
    rect(320, 228, 640, 244, RELIEF); rect(320, 228, 640, 4, VERT);
    texte(360, 254, 36, CLAIR, 560, avance.etape);
    if(tache == JOUER || tache == INSTALLER || tache == PACK || tache == METTRE_A_JOUR || tache == REPARER)

        texte(360, 300, 24, GRIS, 560, tache == PACK ? projetNom : instanceNom);
    rect(360, 338, 560, 18, FOND);
    if(avance.total > 0) rect(360, 338, 560 * (part > 1 ? 1 : part), 18, VERT);
    else rect(360 + 440 * (.5f + .5f * sinf(maintenant / 4e5f)), 338, 120, 18, VERT);
    if(avance.total > 0) {
        snprintf(t, sizeof(t), _T("%d fichiers sur %d"), avance.faits, avance.total); texte(360, 368, 28, GRIS, 340, t);
        if(avance.attendus > 0) { snprintf(t, sizeof(t), _T("%.0f / %.0f Mo"), avance.octets / 1048576., avance.attendus / 1048576.); droite(920, 368, 28, GRIS, t); }
    }
    if(tache != SUPPRIMER) bouton(360, 420, ROND, _T("Annuler"));
}
/* Rend les boutons encore permis : aucun, sauf rond quand plus rien n'arrive. */
static int majVerrouiller(int b) {
    if(mv.etat == MAJ_ENCOURS && !majReportee && tache == RIEN && outil == O_RIEN) {
        if(majVerrou != 1 || mv.recu != majRecuVu) { majRecuVu = mv.recu; majRecuDepuis = maintenant; }
        majVerrou = 1;
        if((b & ROND) && majBloquee()) { majReportee = 1; majVerrou = 0; majArreter(); }
        return 0;
    }
    if(majVerrou && mv.etat == MAJ_PRETE) {
        if(majVerrou == 1) { majVerrou = 2; majFinie = maintenant; }
        else if(maintenant - majFinie > 2000000) {      /* le temps de lire ; si le système refuse, l'accueil revient */
            majVerrou = 0; majAnnoncee = 1;
            if(!mv.automatique || majRedemarrerSeul()) redemarrer();
        }
        return 0;
    }
    if(majVerrou) { majVerrou = 0; return 0; }          /* arrêtée ou en erreur : rien n'a été changé */
    return b;
}
static void ecranMaj(void) {
    float part = majVerrou == 2 ? 1 : mv.taille > 0 ? (float)mv.recu / mv.taille : 0;
    char t[200];
    if(part > 1) part = 1;
    degrade(0, 0, 1280, 720, 0xFF8A3400u, 0xFF3A1200u);
    centre(640, 168, 48, CLAIR, 1100, _T("Mise à jour de l'Atelier"));
    snprintf(t, sizeof(t), _T("Version %s"), mv.version); centre(640, 236, 28, 0xFFE8D8C8u, 1000, t);
    rect(290, 330, 700, 14, 0x50FFFFFFu); rect(290, 330, 700 * part, 14, CLAIR);
    snprintf(t, sizeof(t), "%d %%", (int)(part * 100)); centre(640, 362, 36, CLAIR, 300, t);
    if(majVerrou == 2) snprintf(t, sizeof(t), "%s", _T("Installation, puis redémarrage…"));
    else snprintf(t, sizeof(t), _T("Téléchargement : %.1f sur %.1f Mo"), (mv.recu > mv.taille ? mv.taille : mv.recu) / 1048576., mv.taille / 1048576.);
    centre(640, 418, 26, 0xFFE8D8C8u, 1000, t);
    if(majBloquee()) { centre(640, 510, 28, CLAIR, 1100, _T("Plus rien n'arrive : la connexion est peut-être coupée.")); bouton(640 - (largeur(28, _T("Continuer sans mettre à jour")) + 40) / 2, 580, ROND, _T("Continuer sans mettre à jour")); }
    else { centre(640, 510, 28, CLAIR, 1100, _T("N'éteignez pas la console et ne fermez pas l'application.")); centre(640, 556, 24, 0xFFE8D8C8u, 1100, _T("En cas de coupure, la version actuelle reste en place.")); }
}
#define CONF_VERT (confirmer == 3 || confirmer == 5 || confirmer == 6 || confirmer == 9)
static void dialogueSuppression(void) {
    float f = avancee(pageDepuis, DUREE_PAGE);
    char t[200];
    int i;
    rect(0, 0, 1280, 652, opacite(0xFF000000u, .72f * f));
    voile = f;
    rect(260, 180, 760, 340, RELIEF); rect(260, 180, 760, 4, CONF_VERT ? VERT : ROUGE);
    if(confirmer == 3) snprintf(t, sizeof(t), _T("Mise à jour %s prête"), mv.version);
    else if(confirmer == 5) snprintf(t, sizeof(t), "%s", _T("Le jeu s'est arrêté brutalement"));
    else if(confirmer == 6) snprintf(t, sizeof(t), "%s", _T("Publier ce rapport ?"));
    else if(confirmer == 7) snprintf(t, sizeof(t), "%s", _T("Se déconnecter ?"));
    else if(confirmer == 9) snprintf(t, sizeof(t), "%s", _T("Mods éteints sur PS4"));
    else if(confirmer == 2 || confirmer == 4 || confirmer == 8) snprintf(t, sizeof(t), _T("Retirer « %s » ?"), confirmer == 2 ? mf.titre : retirerNom);

    else snprintf(t, sizeof(t), _T("Supprimer « %s » ?"), instanceNom);
    paragraphe(300, 204, 40, CLAIR, 680, 2, t);
    if(confirmer == 3) paragraphe(300, 310, 28, CLAIR, 680, 3, _T("Redémarrer maintenant ? Sinon, elle sera mise en place au prochain démarrage."));
    else if(confirmer == 5) paragraphe(300, 310, 28, CLAIR, 680, 3, _T("Un rapport peut aider à comprendre pourquoi. Voulez-vous le voir ?"));
    else if(confirmer == 6) paragraphe(300, 270, 26, CLAIR, 680, 4, _T("Toute personne qui a le lien pourra le lire. Les noms de compte, adresses et mots de passe sont retirés, mais pas les noms des mods et des instances."));
    else if(confirmer == 9) { float y = 262; y += paragraphe(300, y, 26, CLAIR, 680, 2, eteints) + 8; paragraphe(300, y, 24, GRIS, 680, 3, _T("Ils ne marchent pas encore sur PS4 : le jeu s'ouvre sans eux et sera incomplet.")); }
    else if(confirmer == 7) paragraphe(300, 310, 28, CLAIR, 680, 3, _T("Les profils hors ligne seront effacés de la console. Les mondes restent."));
    else if(confirmer == 8) paragraphe(300, 310, 28, CLAIR, 680, 3, _T("Le profil est retiré ; les mondes restent."));
    else if(confirmer == 2 || confirmer == 4) paragraphe(300, 310, 28, CLAIR, 680, 3, (confirmer == 4 ? sorte : mfSorte) == CONTENU_MODS ? _T("Son fichier sera effacé de l'instance. Les mods qu'il demandait restent en place.") : _T("Son fichier sera effacé de l'instance."));

    else paragraphe(300, 310, 28, CLAIR, 680, 3, _T("Ses mondes, ses mods et ses réglages seront effacés de la console. C'est définitif."));
    for(i = 0; i < 2; i++) {
        float x = 300 + i * 350, y = 420;
        int ici = i == confChoix;
        if(ici) { contour(x - 6, y - 6, 342, 76, 4, i ? CONF_VERT ? VERT : ROUGE : CLAIR); rect(x, y, 330, 64, CLAIR); }
        else rect(x, y, 330, 64, PANNEAU);
        centre(x + 165, y + 15, 32, ici ? FOND : CLAIR, 300, i ? confirmer == 3 ? _T("Redémarrer") : confirmer == 5 ? _T("Voir le rapport") : confirmer == 6 ? _T("Publier") : confirmer == 9 ? _T("Jouer") : confirmer == 7 ? _T("Se déconnecter") : confirmer == 2 || confirmer == 4 || confirmer == 8 ? _T("Retirer") :
 _T("Supprimer") : confirmer == 3 || confirmer == 5 ? _T("Plus tard") : _T("Annuler"));
    }
    voile = 1;
}
void ecranInit(void) {
    int console = 1;
    if(sceSystemServiceParamGetInt(1, &console) != 0) console = 1;       /* sans réponse : l'anglais */
    langueInit(LANCEUR, console);
    dialogueLangue = 0; clavier = 0; filtre[0] = 0; rangeeHaute = 0; partageOuvert = aPartager = 0; majVerrou = majReportee = 0;
    presentationLire();
    coeurInit(LANCEUR);
    imagesInit(LANCEUR);
    majInit(MAJ_RACINE, "/app0");
    majVerifier();
    majVoir(&mv);
    if((tex = gfxTexCreate(LETTRE_L, LETTRE_TEX_H)) <= 0) { printf("launcher: police absente\n"); return; }
    chargerLettres();
    maintenant = sceKernelGetProcessTime();
    ouvrir(INSTANCES);
    accidentVu = accident();
    partageDemarrer();
}
int ecranImage(const char *bas, char *args, int max) {
    static unsigned long repos;
    int b;
    static const float fond[4] = { 0x14 / 255.f, 0x18 / 255.f, 0x1C / 255.f, 1 };
    GfxState s;
    float f;
    maintenant = sceKernelGetProcessTime();
    imagesTour(); outilRelever();
    if(githubPartis && !message[0]) { githubPartis = 0; snprintf(message, sizeof(message), "%s", _T("Votre résultat a été envoyé sur GitHub. Merci pour les autres joueurs !")); messageRouge = 0; }
    if(preparee) { preparee = 0; banderoleLire(); }
    majTour(!majReportee && tache == RIEN && outil == O_RIEN && !clavier && !dialogueLangue, tache == JOUER);
    majVoir(&mv);
    b = appuis();
    b = majVerrouiller(b);
    if(mv.etat != MAJ_PRETE) majAnnoncee = 0;
    if(b || repos == 0) repos = maintenant;
    if(mv.etat == MAJ_PRETE && !majVerrou && !majAnnoncee && page == INSTANCES && tache == RIEN && !confirmer && !clavier && !dialogueLangue) {
        if(!mv.automatique) { confirmer = 3; confChoix = 0; majAnnoncee = 1; message[0] = 0; }
        else if(maintenant - repos > 5000000) { majAnnoncee = 1; if(majRedemarrerSeul()) redemarrer(); }      /* personne ne touche la manette */
    }
    if(accidentVu && page == INSTANCES && tache == RIEN && !confirmer && !clavier && !dialogueLangue) { accidentVu = 0; confirmer = 5; confChoix = 1; message[0] = 0; b = 0; }
    agir(b);
    if(recolter()) { majArreter(); snprintf(args, max, "%s", lancement); imagesFin(); gfxTexFree(tex); return 1; }

    gfxDefaults(&s); gfxClear(&s, fond, 1, 1, 0);
    if(majVerrou) { voile = 1; decal = 0; ecranMaj(); vider(); return gfxEnd() == 0 ? 0 : -1; }
    arrierePlan();
    f = confirmer ? 1 : avancee(pageDepuis, DUREE_PAGE);      /* la page entre en glissant */
    voile = f; decal = (1 - f) * 18;
    if(page == INSTANCES) accueil(bas);
    else if(page == FICHE) pageFiche();
    else if(page == VERIF) { titre(); verification(); }
    else { titre(); liste(); if(page != MODS && page != PACKS && page != PRESENTS) panneauDetail(); }

    voile = 1; decal = 0;
    if(page == OPTIONS && aPartager && !message[0]) banderole();
    legende(bas);
    if(dialogueLangue) dialogueLangues();
    else if(partageOuvert) dialoguePartage();
    else if(clavier) dialogueClavier();
    else if(tache != RIEN && tache != VOIR) dialogueTache();
    else if(confirmer) dialogueSuppression();
    else bandeau();
    vider();
    return gfxEnd() == 0 ? 0 : -1;
}

/* ---- pendant que le jeu démarre : l'étape en cours, au lieu d'un écran noir ---- */
static unsigned long attenteDebut;
int ecranAttenteOuvrir(void) {
    int console = 1;
    if(sceSystemServiceParamGetInt(1, &console) != 0) console = 1;
    langueInit(LANCEUR, console);       /* venu d'un autre moteur, le launcher ne s'est pas ouvert ici */
    if((tex = gfxTexCreate(LETTRE_L, LETTRE_TEX_H)) <= 0) return -1;
    chargerLettres(); attenteZero(); attenteDebut = sceKernelGetProcessTime();
    return 0;
}
void ecranAttenteFermer(void) { gfxTexFree(tex); }
/* Une image. echec, 1 : Java s'est arrêté avant d'ouvrir le jeu ; 2 : le jeu prend l'écran, cette image y restera figée. Rend 1 si l'on veut revenir au launcher, -1 si l'affichage est perdu. */
int ecranAttente(int echec) {
    static const float fond[4] = { 0x14 / 255.f, 0x18 / 255.f, 0x1C / 255.f, 1 };
    const char *e = attenteEtape();
    float x;
    char t[80];
    GfxState s;
    int retour = echec == 1 ? appuis() & (CROIX | ROND) : 0, p = attentePourcent(), d;
    maintenant = sceKernelGetProcessTime(); d = (int)((maintenant - attenteDebut) / 1000000);
    gfxDefaults(&s); gfxClear(&s, fond, 1, 1, 0); voile = 1; decal = 0;
    if(echec == 1) {
        centre(640, 220, 44, CLAIR, 1140, _T("Le jeu s'est arrêté avant de s'ouvrir"));
        paragraphe(180, 320, 28, 0xFFE8D8C8u, 920, 4, _T("Rien n'est perdu : relancez-le. Si cela recommence, l'Atelier propose un rapport."));
        action(640 - (actionLargeur(_T("Retour")) - 16) / 2, 516, CROIX, _T("Retour"), 1);
    } else {
        centre(640, 168, 48, CLAIR, 1100, _T("Préparation du jeu"));
        centre(640, 244, 28, 0xFFE8D8C8u, 1100, _T(echec == 2 ? "Ouverture du jeu" : e));
        rect(290, 330, 700, 14, 0x50FFFFFFu); rect(290, 330, 7.f * p, 14, VERT);
        x = (float)(maintenant % 1600000) / 1600000 * 760 - 60;       /* un reflet qui passe : l'écran vit même quand l'étape est longue */
        if(echec == 2) ; else if(x < 0) rect(290, 330, x + 60, 14, 0x60FFFFFFu); else rect(290 + x, 330, x > 640 ? 700 - x : 60, 14, 0x60FFFFFFu);
        snprintf(t, sizeof(t), "%d %%", p); centre(640, 362, 36, CLAIR, 300, t);
        if(echec != 2) { snprintf(t, sizeof(t), "%d:%02d", d / 60, d % 60); centre(640, 414, 24, 0xFFB0A8A0u, 300, t); }
        if(echec == 2) paragraphe(180, 490, 28, CLAIR, 920, 4, _T("Le jeu se charge. Cette image peut rester immobile deux minutes, c'est normal."));
        else if(strncmp(e, "Forge", 5) == 0) paragraphe(180, 490, 28, CLAIR, 920, 4, _T("Premier lancement : Forge prépare le jeu sur la console. Cela prend plusieurs minutes, une seule fois. Ne fermez pas l'application."));
        else centre(640, 510, 28, CLAIR, 1100, _T("Le jeu s'ouvrira tout seul."));
    }
    vider();
    return gfxEnd() != 0 ? -1 : retour != 0;
}
