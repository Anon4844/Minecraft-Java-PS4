#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "options_jeu.h"

#define TAILLE_MAXI (1 << 20)
typedef struct {
    char *t;                /* le fichier en mémoire, terminé par un zéro */
    size_t n;
    int joue, version;      /* le jeu a écrit son fichier (lignes key_) ; une ligne version: */
    int marque, mineur;     /* .reglages_ps4 déjà là ; 1.MINEUR, 100 pour 26 et après */
    char dossier[800];      /* .../.minecraft */
} Fichier;

/* ---- les lignes « cle:valeur » ; tout ce qu'on ne change pas reste à l'octet près ---- */
/* La prochaine ligne de cette clé à partir de pos : début de sa valeur et longueur sans la fin de ligne. */
static int suivante(const Fichier *f, const char *cle, size_t *pos, size_t *debut, size_t *lon) {
    size_t k = strlen(cle);
    while(*pos < f->n) {
        size_t d = *pos, e = d, v;
        while(e < f->n && f->t[e] != '\n') e++;
        *pos = e + 1;
        if(e - d <= k || memcmp(f->t + d, cle, k) != 0 || f->t[d + k] != ':') continue;
        v = d + k + 1;
        if(e > v && f->t[e - 1] == '\r') e--;
        *debut = v; *lon = e - v;
        return 1;
    }
    return 0;
}
/* Valeur de la dernière ligne (celle que le jeu retient), sans les guillemets. -1 : clé absente. */
static int trouver(const Fichier *f, const char *cle, char *o, size_t max) {
    size_t pos = 0, d, n, vd = 0, vn = 0;
    int la = 0, guillemets;
    while(suivante(f, cle, &pos, &d, &n)) { vd = d; vn = n; la = 1; }
    if(!la) return -1;
    guillemets = vn >= 2 && f->t[vd] == '"' && f->t[vd + vn - 1] == '"';
    if(guillemets) { vd++; vn -= 2; }
    if(vn >= max) vn = max - 1;
    memcpy(o, f->t + vd, vn); o[vn] = 0;
    return guillemets;
}
static int remplacer(Fichier *f, size_t debut, size_t lon, const char *par) {
    size_t p = strlen(par), n = f->n - lon + p;
    char *t;
    if(n > TAILLE_MAXI || (t = malloc(n + 1)) == NULL) return -1;
    memcpy(t, f->t, debut); memcpy(t + debut, par, p); memcpy(t + debut + p, f->t + debut + lon, f->n - debut - lon);
    t[n] = 0; free(f->t); f->t = t; f->n = n;
    return 0;
}
/* Change toutes les lignes de la clé, en gardant leurs guillemets ; absente, l'ajoute (entre guillemets si demandé). */
static int poser(Fichier *f, const char *cle, const char *valeur, int guillemets) {
    size_t pos = 0, d, n;
    char v[80], ligne[160];
    const char *fin;
    int la = 0;
    while(suivante(f, cle, &pos, &d, &n)) {
        int g = n >= 2 && f->t[d] == '"' && f->t[d + n - 1] == '"';
        snprintf(v, sizeof(v), g ? "\"%s\"" : "%s", valeur);
        if(remplacer(f, d, n, v) != 0) return -1;
        pos = d + strlen(v); la = 1;
        while(pos < f->n && f->t[pos] != '\n') pos++;
        pos++;
    }
    if(la) return 0;
    fin = memchr(f->t, '\n', f->n);
    fin = fin != NULL && fin > f->t && fin[-1] == '\r' ? "\r\n" : "\n";
    snprintf(v, sizeof(v), guillemets ? "\"%s\"" : "%s", valeur);
    snprintf(ligne, sizeof(ligne), "%s%s:%s%s", f->n && f->t[f->n - 1] != '\n' ? fin : "", cle, v, fin);
    return remplacer(f, f->n, 0, ligne);
}

/* ---- le disque ---- */
static int nomSur(const char *n) { return n != NULL && *n && strlen(n) < 200 && strchr(n, '/') == NULL && strstr(n, "..") == NULL && strcmp(n, ".") != 0; }
/* 0 : chargé, ou pas encore de fichier ; -1 : instance absente, fichier trop gros, binaire ou illisible. */
static int charger(const char *racine, const char *instance, const char *mc, Fichier *f) {
    char p[900], v[8];
    struct stat s;
    size_t i;
    ssize_t r;
    int fd;
    memset(f, 0, sizeof(*f));
    if(racine == NULL || !*racine || mc == NULL || !nomSur(instance)) return -1;
    if(snprintf(p, sizeof(p), "%s/instances/%s", racine, instance) >= 700 || stat(p, &s) != 0 || !S_ISDIR(s.st_mode)) return -1;
    snprintf(f->dossier, sizeof(f->dossier), "%.700s/.minecraft", p);
    f->mineur = strncmp(mc, "1.", 2) == 0 ? atoi(mc + 2) : atoi(mc) >= 26 ? 100 : 7;       /* inconnue : le minimum */
    snprintf(p, sizeof(p), "%s/.reglages_ps4", f->dossier);
    f->marque = stat(p, &s) == 0;
    snprintf(p, sizeof(p), "%s/options.txt", f->dossier);
    if(lstat(p, &s) != 0) return (f->t = calloc(1, 1)) != NULL ? 0 : -1;
    if(!S_ISREG(s.st_mode) || s.st_size > TAILLE_MAXI || (fd = open(p, O_RDONLY)) < 0) return -1;
    if((f->t = malloc(s.st_size + 1)) == NULL) { close(fd); return -1; }
    while(f->n < (size_t)s.st_size && (r = read(fd, f->t + f->n, s.st_size - f->n)) > 0) f->n += r;
    close(fd);
    if(f->n != (size_t)s.st_size || memchr(f->t, 0, f->n) != NULL) { free(f->t); f->t = NULL; return -1; }
    f->t[f->n] = 0;
    for(i = 0; i + 4 <= f->n; i++) if((i == 0 || f->t[i - 1] == '\n') && memcmp(f->t + i, "key_", 4) == 0) { f->joue = 1; break; }
    f->version = trouver(f, "version", v, sizeof(v)) >= 0;
    return 0;
}
/* À côté puis renommage : le fichier est entier ou inchangé. */
static int ecrire(const char *chemin, const char *t, size_t n) {
    char tmp[900];
    size_t fait = 0;
    ssize_t r;
    int fd, ok;
    if(snprintf(tmp, sizeof(tmp), "%s.tmp", chemin) >= (int)sizeof(tmp)) return -1;
    unlink(tmp);
    if((fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0666)) < 0) return -1;
    while(fait < n && (r = write(fd, t + fait, n - fait)) > 0) fait += r;
    ok = fait == n && fsync(fd) == 0;
    ok &= close(fd) == 0;
    if(!ok || rename(tmp, chemin) != 0) { unlink(tmp); return -1; }
    return 0;
}
/* Les réglages puis la marque : au premier lancement, reglages() (coeur.c) n'écrasera pas les choix faits ici. */
static int enregistrer(Fichier *f) {
    char p[900];
    mkdir(f->dossier, 0777);
    snprintf(p, sizeof(p), "%s/options.txt", f->dossier);
    if(ecrire(p, f->t, f->n) != 0) return -1;
    if(f->marque) return 0;
    snprintf(p, sizeof(p), "%s/.reglages_ps4", f->dossier);
    return ecrire(p, "1\n", 2);
}

/* ---- les valeurs conseillées : celles de reglages(), écrites dans la forme que le fichier a déjà ---- */
static int conseiller(Fichier *f, int ajouter, int demande) {       /* demande : le joueur les réclame */
    static const char *const r[][2] = { { "maxFps", "60" }, { "enableVsync", "true" }, { "renderDistance", "8" }, { "fancyGraphics", "false" }, { "ao", "1" },
        { "particles", "1" }, { "renderClouds", "false" }, { "entityShadows", "false" }, { "snooperEnabled", "false" }, { "pauseOnLostFocus", "false" } };
    static const char *const plus[][2] = { { "graphicsMode", "0" }, { "graphicsPreset", "fast" }, { "cutoutLeaves", "false" },
        { "improvedTransparency", "false" }, { "clouds", "false" } };       /* les noms d'autres versions, seulement s'ils sont là */
    char v[32];
    size_t i;
    for(i = 0; i < sizeof(r) / sizeof(r[0]); i++) {
        const char *val = r[i][1];
        int la = trouver(f, r[i][0], v, sizeof(v)) >= 0;
        if(!la && !ajouter) continue;
        if(la && strcmp(r[i][0], "ao") == 0 && (strcmp(v, "true") == 0 || strcmp(v, "false") == 0)) val = "true";
        if(poser(f, r[i][0], val, 0) != 0) return -1;
    }
    /* à partir de 1.18 seulement ; sans demande du joueur, une valeur déjà là reste */
    if(f->mineur >= 18) {
        int la = trouver(f, "simulationDistance", v, sizeof(v)) >= 0;
        if((la ? demande : ajouter) && poser(f, "simulationDistance", "6", 0) != 0) return -1;
    }
    for(i = 0; i < sizeof(plus) / sizeof(plus[0]); i++)
        if(trouver(f, plus[i][0], v, sizeof(v)) >= 0 && poser(f, plus[i][0], plus[i][1], 0) != 0) return -1;
    return 0;
}

/* ---- les réglages montrés ---- */
enum { OUINON, ENTIER, POURCENT, VISION, IPS, TAILLE, GRAPHISMES, LUMIERE, PARTICULES, NUAGES };
typedef struct {
    const char *cle, *nom, *detail, *defaut;
    int groupe, genre, depuis, avant;       /* versions 1.depuis à 1.(avant-1) où la clé est sûre sur un fichier jamais écrit par le jeu */
    int mini, maxi, pas;
} Reglage;
#define SON(c, nom, detail, v) { "soundCategory_" c, nom, detail, "1.0", OPT_SON, POURCENT, v, 999, 0, 100, 10 }
static const Reglage reglage[] = {
    { "renderDistance", "Distance d'affichage", "Jusqu'où on voit le monde. Moins loin, le jeu est plus fluide.", "8", OPT_IMAGE, ENTIER, 7, 999, 2, 16, 1 },
    { "simulationDistance", "Distance de simulation", "Jusqu'où les animaux et les machines bougent. Moins loin, le jeu est plus fluide.", "12", OPT_IMAGE, ENTIER, 18, 999, 5, 16, 1 },
    { "maxFps", "Images par seconde", "Le plus d'images que le jeu dessine chaque seconde.", "60", OPT_IMAGE, IPS, 7, 999, 20, 60, 10 },
    { "enableVsync", "Synchronisation verticale", "Évite que l'image se coupe en deux quand on tourne.", "true", OPT_IMAGE, OUINON, 0, 999, 0, 0, 0 },
    { "graphicsPreset", "Graphismes", "Rapides : le jeu est plus fluide. Détaillés : il est plus joli.", "fast", OPT_IMAGE, GRAPHISMES, 999, 999, 0, 0, 0 },
    { "graphicsMode", "Graphismes", "Rapides : le jeu est plus fluide. Détaillés : il est plus joli.", "0", OPT_IMAGE, GRAPHISMES, 999, 999, 0, 0, 0 },
    { "fancyGraphics", "Graphismes", "Rapides : le jeu est plus fluide. Détaillés : il est plus joli.", "false", OPT_IMAGE, GRAPHISMES, 0, 999, 0, 0, 0 },
    { "ao", "Lumière douce", "Adoucit les ombres dans les coins.", "1", OPT_IMAGE, LUMIERE, 0, 999, 0, 0, 0 },
    { "particles", "Particules", "Les petits effets : fumée, étincelles, éclaboussures.", "1", OPT_IMAGE, PARTICULES, 0, 999, 0, 0, 0 },
    { "renderClouds", "Nuages", "Les nuages dans le ciel.", "false", OPT_IMAGE, NUAGES, 8, 999, 0, 0, 0 },
    { "clouds", "Nuages", "Les nuages dans le ciel.", "false", OPT_IMAGE, OUINON, 0, 8, 0, 0, 0 },
    { "entityShadows", "Ombres des créatures", "Une petite ombre sous les personnages et les animaux.", "false", OPT_IMAGE, OUINON, 8, 999, 0, 0, 0 },
    { "mipmapLevels", "Lissage des textures", "Rend les blocs lointains moins scintillants.", "4", OPT_IMAGE, ENTIER, 7, 999, 0, 4, 1 },
    { "gamma", "Luminosité", "Éclaircit les endroits sombres.", "0.5", OPT_IMAGE, POURCENT, 0, 999, 0, 100, 10 },
    SON("master", "Volume général", "Le volume de tout le jeu.", 7),
    SON("music", "Musique", "La musique de fond.", 7),
    SON("record", "Juke-box et blocs musicaux", "La musique des disques et des blocs à notes.", 7),
    SON("weather", "Pluie et orage", "Le bruit du temps qu'il fait.", 7),
    SON("block", "Blocs", "Les bruits quand on casse ou pose des blocs.", 7),
    SON("hostile", "Monstres", "Les bruits des créatures dangereuses.", 7),
    SON("neutral", "Animaux", "Les bruits des créatures paisibles.", 7),
    SON("player", "Joueurs", "Vos bruits et ceux des autres joueurs.", 7),
    SON("ambient", "Ambiance", "Les bruits des grottes et des lieux.", 7),
    SON("voice", "Voix", "Les paroles et les voix.", 12),
    { "fov", "Champ de vision", "Plus grand, on voit plus large autour de soi.", "0.0", OPT_CONFORT, VISION, 0, 999, 30, 110, 5 },
    { "guiScale", "Taille des menus", "La taille des menus et de la barre d'objets.", "0", OPT_CONFORT, TAILLE, 0, 999, 0, 4, 1 },
    { "bobView", "Balancement en marchant", "L'image bouge à chaque pas. Coupez-le si cela donne mal au cœur.", "true", OPT_CONFORT, OUINON, 0, 999, 0, 0, 0 },
    { "autoJump", "Saut automatique", "Le personnage monte les blocs tout seul.", "true", OPT_CONFORT, OUINON, 10, 999, 0, 0, 0 },
    { "showSubtitles", "Sous-titres", "Écrit à l'écran les bruits que l'on entend.", "false", OPT_CONFORT, OUINON, 9, 999, 0, 0, 0 },
    { "invertYMouse", "Inverser haut et bas", "Pousser vers le haut fait regarder vers le bas.", "false", OPT_CONFORT, OUINON, 0, 999, 0, 0, 0 },
    { "mouseSensitivity", "Vitesse du regard", "La vitesse à laquelle la vue tourne.", "0.5", OPT_CONFORT, POURCENT, 0, 999, 0, 200, 10 },
};
#define NREGLAGES (int)(sizeof(reglage) / sizeof(reglage[0]))

/* Ce réglage existe-t-il ici ? Le jeu a écrit son fichier : ce qui n'y est pas n'existe pas dans cette version. */
static int existe(const Fichier *f, const Reglage *r) {
    char v[32];
    int la = trouver(f, r->cle, v, sizeof(v)) >= 0;
    if(r->genre == GRAPHISMES) {       /* un seul des trois noms : le plus récent que le jeu lira */
        int neuf = f->joue || f->version;
        if(neuf && trouver(f, "graphicsPreset", v, sizeof(v)) >= 0) return strcmp(r->cle, "graphicsPreset") == 0;
        if(neuf && trouver(f, "graphicsMode", v, sizeof(v)) >= 0) return strcmp(r->cle, "graphicsMode") == 0;
        return strcmp(r->cle, "fancyGraphics") == 0 && (!f->joue || la);       /* sans version: le jeu le convertit */
    }
    /* reglages() ajoute ces deux-là même aux versions qui ne les connaissent pas */
    if(f->joue) return la && (f->mineur >= 8 || (strcmp(r->cle, "renderClouds") != 0 && strcmp(r->cle, "entityShadows") != 0));
    return f->mineur >= r->depuis && f->mineur < r->avant;
}
static int nombre(const char *v, double *x) {
    char *fin;
    *x = strtod(v, &fin);
    return fin != v && *fin == 0 && *x > -1e6 && *x < 1e6;
}
static double echelle(const Reglage *r, double x) {       /* du fichier vers ce qu'on montre */
    if(r->genre == VISION) return 70 + 40 * x;
    if(r->genre == POURCENT) return x * (r->maxi == 200 ? 200 : 100);       /* le jeu montre la vitesse de 0 à 200 % */
    return x;
}
static int arrondi(double x) { return (int)(x < 0 ? x - .5 : x + .5); }
static int vraiFaux(const char *v) { return strcmp(v, "true") == 0 ? 1 : strcmp(v, "false") == 0 ? 0 : -1; }
/* Les choix d'une liste, dans l'ordre : valeur du fichier et phrase montrée. */
typedef struct { const char *v, *phrase; } Choix;
static int choix(const Fichier *f, const Reglage *r, const char *v, const Choix **c) {
    static const Choix ouinon[] = { { "false", "Non" }, { "true", "Oui" } };
    static const Choix fancy[] = { { "false", "Rapides" }, { "true", "Détaillés" } };
    static const Choix mode[] = { { "0", "Rapides" }, { "1", "Détaillés" }, { "2", "Fabuleux" } };
    static const Choix preset[] = { { "fast", "Rapides" }, { "fancy", "Détaillés" }, { "fabulous", "Fabuleux" }, { "custom", "Personnalisés" } };
    static const Choix lumiere[] = { { "0", "Non" }, { "1", "Minimale" }, { "2", "Maximale" } };
    static const Choix lumiereNeuve[] = { { "0", "Non" }, { "1", "Oui" }, { "2", "Oui" } };
    static const Choix particules[] = { { "0", "Toutes" }, { "1", "Réduites" }, { "2", "Minimales" } };
    static const Choix nuages[] = { { "false", "Non" }, { "fast", "Rapides" }, { "true", "Détaillés" } };
    switch(r->genre) {
    case OUINON: *c = ouinon; return 2;
    case GRAPHISMES:
        if(strcmp(r->cle, "fancyGraphics") == 0) { *c = fancy; return 2; }
        if(strcmp(r->cle, "graphicsMode") == 0) { *c = mode; return 3; }
        *c = preset; return 4;
    case LUMIERE:
        if(vraiFaux(v) >= 0) { *c = ouinon; return 2; }
        if(!f->joue && f->mineur >= 20) { *c = lumiereNeuve; return 3; }
        *c = lumiere; return 3;
    case PARTICULES: *c = particules; return 3;
    case NUAGES: *c = nuages; return 3;
    }
    return 0;
}
/* Une valeur inconnue est montrée telle quelle, sans signes illisibles ni lettre coupée. */
static void telle(char *o, size_t max, const char *v) {
    size_t n = 0;
    for(; v[n] && n < max - 1; n++) o[n] = (unsigned char)v[n] < 32 || v[n] == 127 ? '?' : v[n];
    if(v[n]) while(n > 0 && ((unsigned char)v[n] & 0xC0) == 0x80) n--;
    o[n] = 0;
}
static void montrer(const Fichier *f, const Reglage *r, OptionJeu *o) {
    char v[80];
    const Choix *c;
    double x;
    int i, n;
    memset(o, 0, sizeof(*o));
    snprintf(o->cle, sizeof(o->cle), "%s", r->cle);
    o->nom = r->nom; o->detail = r->detail; o->groupe = r->groupe; o->permis = 3;
    if(trouver(f, r->cle, v, sizeof(v)) < 0) snprintf(v, sizeof(v), "%s", r->genre == POURCENT && strcmp(r->cle, "gamma") == 0 && f->mineur < 19 ? "0.0" : r->defaut);
    if((n = choix(f, r, v, &c)) != 0) {
        for(i = 0; i < n; i++) if(strcmp(c[i].v, v) == 0) { snprintf(o->valeur, sizeof(o->valeur), "%s", c[i].phrase); o->traduire = 1; return; }
        telle(o->valeur, sizeof(o->valeur), v);
        return;
    }
    if(!nombre(v, &x)) { telle(o->valeur, sizeof(o->valeur), v); return; }
    n = arrondi(echelle(r, x));
    o->permis = (n > r->mini ? 1 : 0) | (n < r->maxi ? 2 : 0);
    if(r->genre == TAILLE && n == 0) { strcpy(o->valeur, "Automatique"); o->traduire = 1; }
    else if(r->genre == IPS && n >= 260) { strcpy(o->valeur, "Sans limite"); o->traduire = 1; }
    else snprintf(o->valeur, sizeof(o->valeur), r->genre == POURCENT ? "%d %%" : "%d", n);
}
/* La valeur d'après, toujours dans les bornes ; une valeur inconnue devient la valeur conseillée. */
static int avancer(Fichier *f, const Reglage *r, int sens) {
    char v[80], neuf[40];
    const Choix *c;
    double x;
    int i, n, m;
    if(trouver(f, r->cle, v, sizeof(v)) < 0) snprintf(v, sizeof(v), "%s", r->genre == POURCENT && strcmp(r->cle, "gamma") == 0 && f->mineur < 19 ? "0.0" : r->defaut);
    if((n = choix(f, r, v, &c)) != 0) {
        for(i = 0; i < n && strcmp(c[i].v, v) != 0; i++);
        if(r->genre == GRAPHISMES) n = 2;       /* Fabuleux est trop lourd pour la console : montré, jamais proposé */
        if(r->genre == LUMIERE && c[n - 1].phrase == c[n - 2].phrase) { i = i > 0 && i < n; n = 2; }
        if(i >= n) snprintf(neuf, sizeof(neuf), "%s", c[0].v);
        else snprintf(neuf, sizeof(neuf), "%s", c[(i + sens + n) % n].v);
        if(poser(f, r->cle, neuf, 0) != 0) return -1;
        if(strcmp(r->cle, "graphicsPreset") == 0) {       /* le jeu ne les déduit pas du préréglage au démarrage */
            if(trouver(f, "cutoutLeaves", v, sizeof(v)) >= 0 && poser(f, "cutoutLeaves", strcmp(neuf, "fast") ? "true" : "false", 0) != 0) return -1;
            if(trouver(f, "improvedTransparency", v, sizeof(v)) >= 0 && poser(f, "improvedTransparency", "false", 0) != 0) return -1;
        }
        return 0;
    }
    if(!nombre(v, &x)) { if(!nombre(r->defaut, &x)) return -1; sens = 0; }
    x = echelle(r, x);
    x = x < r->mini - r->pas ? r->mini - r->pas : x > r->maxi + r->pas ? r->maxi + r->pas : x;
    /* au cran voisin, même en partant d'entre deux crans */
    m = arrondi(x) - r->mini;
    if(m < 0) m = 0;
    else m = sens > 0 ? m / r->pas + 1 : sens < 0 ? (m + r->pas - 1) / r->pas - 1 : (m + r->pas / 2) / r->pas;
    m = r->mini + m * r->pas;
    m = m < r->mini ? r->mini : m > r->maxi ? r->maxi : m;
    if(r->genre == VISION || r->genre == POURCENT) {
        char *p;
        snprintf(neuf, sizeof(neuf), "%.4f", r->genre == VISION ? (m - 70) / 40. : m / (r->maxi == 200 ? 200. : 100.));
        for(p = neuf + strlen(neuf) - 1; *p == '0' && p[-1] != '.'; p--) *p = 0;
    } else snprintf(neuf, sizeof(neuf), "%d", m);
    return poser(f, r->cle, neuf, 0);
}

/* Tant que la marque manque, le premier lancement posera les valeurs conseillées : on les montre et on part d'elles. */
static int ouvrir(const char *racine, const char *instance, const char *mc, Fichier *f) {
    if(charger(racine, instance, mc, f) != 0) return -1;
    if(!f->marque && conseiller(f, 1, 0) != 0) { free(f->t); return -1; }
    return 0;
}
int optionsJeuLire(const char *racine, const char *instance, const char *mc, OptionJeu *o, int max) {
    Fichier f;
    int i, n = 0;
    if(o == NULL || max <= 0 || ouvrir(racine, instance, mc, &f) != 0) return 0;
    for(i = 0; i < NREGLAGES && n < max; i++) if(existe(&f, &reglage[i])) montrer(&f, &reglage[i], &o[n++]);
    free(f.t);
    return n;
}
int optionsJeuChanger(const char *racine, const char *instance, const char *mc, const char *cle, int sens) {
    Fichier f;
    int i, rc = -1;
    if(cle == NULL || (sens != 1 && sens != -1) || ouvrir(racine, instance, mc, &f) != 0) return -1;
    for(i = 0; i < NREGLAGES; i++) if(strcmp(reglage[i].cle, cle) == 0 && existe(&f, &reglage[i])) {
        if(avancer(&f, &reglage[i], sens) == 0) rc = enregistrer(&f);
        break;
    }
    free(f.t);
    return rc;
}
int optionsJeuConseillees(const char *racine, const char *instance, const char *mc) {
    Fichier f;
    int rc = -1;
    if(charger(racine, instance, mc, &f) != 0) return -1;
    if(conseiller(&f, !f.marque || !f.joue, 1) == 0) rc = enregistrer(&f);
    free(f.t);
    return rc;
}
