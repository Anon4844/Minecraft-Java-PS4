/* La compatibilité à l'écran et son partage, inclus par ecran.c (partage.c fait le reste).
 * compat.json est lu puis reçu par un fil de fond, sans un mot s'il manque. Le résultat d'une partie n'est proposé que par
 * une fine banderole sur la page de l'instance : rien ne s'ouvre tout seul, rien ne part de la console. */

#include <unistd.h>
int sceKernelIsNeoMode(void) __attribute__((weak));       /* absente du paquet 01.00 : une mise à jour doit pouvoir démarrer sans */

/* ---- les niveaux ---- */
static PartageBase bases[2]; static volatile int baseLue = -1;       /* publiée par bascule : l'écran ne voit jamais une base à moitié */
#include <dirent.h>
#include "github.h"
static const PartageBase *base(void) { int i = baseLue; return i < 0 ? NULL : &bases[i]; }
typedef struct { int niveau, ips, emu, robot; } Niveau;
/* Une version qui ne peut pas démarrer (mcImpossible) le dit, mesure ou pas. */
static Niveau niveauDe(const char *mc, const char *ch) {
    PartageEntree o[COMPAT_SOURCES];
    int vu[COMPAT_SOURCES], s;
    Niveau n = { 0, 0, 0, 0 };
    if(mcImpossible(mc)) n.niveau = 1;
    else if((s = partageChercher(base(), SORTE_VERSION, "", "", mc, ch, o, vu)) >= 0) { n.niveau = o[s].niveau; n.ips = o[s].ips; n.emu = s == COMPAT_EMULATEUR; n.robot = s == COMPAT_CONSOLE && !o[s].joueur; }
    return n;
}
static const char *const nomsChargeurs[][2] = { { "", "Vanilla" }, { "forge", "Forge" }, { "neoforge", "NeoForge" }, { "fabric", "Fabric" }, { "quilt", "Quilt" } };
static Niveau niveauMeilleur(const char *mc) {      /* tous chargeurs confondus ; l'émulateur seulement faute de mieux */
    Niveau m = { 0, 0, 0, 0 };
    int i;
    for(i = 0; i < 5; i++) {
        Niveau n = niveauDe(mc, nomsChargeurs[i][0]);
        if(n.niveau && (!m.niveau || (m.emu && !n.emu) || (m.emu == n.emu && n.niveau > m.niveau))) m = n;
    }
    return m;
}

/* ---- le résultat de la dernière partie ---- */
static volatile int fondOccupe, preparee;
static char *lireFin(const char *f, long max) {
    FILE *d = fopen(f, "rb");
    char *t = NULL;
    long n;
    if(d == NULL) return NULL;
    fseek(d, 0, SEEK_END); n = ftell(d);
    if(n >= 0 && (t = malloc((n > max ? max : n) + 1)) != NULL) {
        fseek(d, n > max ? n - max : 0, SEEK_SET);
        n = fread(t, 1, n > max ? max : n, d);
        t[n] = 0;
        while(n-- > 0) if(!t[n]) t[n] = ' ';
    }
    fclose(d);
    return t;
}
/* Le shader n'est donné que si le jeu en a un d'activé et qu'un seul est posé : on ne sait pas lire lequel sinon. */
static int shaderActive(const char *id) {
    static const char *const reglages[] = { "config/iris.properties", "optionsshaders.txt" };
    char f[700], *t, *p;
    int i, oui = 0;
    for(i = 0; i < 2 && !oui; i++) {
        snprintf(f, sizeof(f), LANCEUR "/instances/%s/.minecraft/%s", id, reglages[i]);
        if((t = lireFin(f, 4096)) == NULL) continue;
        p = strstr(t, "shaderPack=");
        oui = p != NULL && p[11] && p[11] != '\n' && p[11] != '\r' && strncmp(p + 11, "OFF", 3) != 0 && strstr(t, "enableShaders=false") == NULL;
        free(t);
    }
    return oui;
}
static void preparerPartage(void) {
    static PartageRapport r;
    char *journal, *args, *jeu = NULL, *p, *q, id[128] = "", f[700], projet[PARTAGE_MODS][24], version[PARTAGE_MODS][24];
    Json *j, *c;
    int i, n, hors, modpack, modifie = 0;
    if((journal = lireFin(MAJ_RACINE "/journal.1.txt", 8L << 20)) == NULL) return;
    for(p = journal; (p = strstr(p, "atelier: java ")) != NULL; p++) jeu = p;        /* la partie ; avant, les images du launcher */
    if(jeu != NULL && (args = lireFin(LANCEUR "/lancement.args", 1 << 16)) != NULL) {
        if((p = strstr(args, "-Duser.dir=")) != NULL && (p = strstr(p, "/instances/")) != NULL && (q = strchr(p + 11, '/')) != NULL && q - p - 11 < (long)sizeof(id))
            snprintf(id, sizeof(id), "%.*s", (int)(q - p - 11), p + 11);
        free(args);
    }
    if(!id[0] || strstr(id, "..") || strpbrk(id, "\r\n")) goto fin;
    memset(&r, 0, sizeof(r));
    snprintf(f, sizeof(f), LANCEUR "/instances/%s/mmc-pack.json", id);
    if((p = lireFin(f, 1 << 16)) == NULL || (j = jsonLire(p)) == NULL) goto fin;
    for(c = jsonCle(j, "components"), c = c ? c->fils : NULL; c != NULL; c = c->suiv) {
        const char *u = jsonTexte(c, "uid");
        if(!strcmp(u, "net.minecraft")) snprintf(r.mc, sizeof(r.mc), "%.15s", jsonTexte(c, "version"));
        else if(!strcmp(u, "net.minecraftforge") || !strcmp(u, "net.neoforged") || !strcmp(u, "net.fabricmc.fabric-loader") || !strcmp(u, "org.quiltmc.quilt-loader")) snprintf(r.chargeur, sizeof(r.chargeur), "%s", u);
    }
    jsonLiberer(j);
    partageSeance(jeu, &r.ips, &r.minutes);
    if(accident()) {
        static Rapport cause_;
        memset(&cause_, 0, sizeof(cause_));
        free(rapportComposer(MAJ_RACINE, id, &cause_, NULL));
        r.plantage = 1 + cause_.cause;
    }
    r.pro = sceKernelIsNeoMode != NULL && sceKernelIsNeoMode() > 0;
    /* shadPS4 : la suspension par exception n'y marche pas (ps4/os_ps4.c) ; les autres moteurs ne le disent pas, et il n'a pas
     * de GoldHEN. Au moindre doute : émulateur, qui ne passe jamais devant une mesure de PS4. */
    snprintf(f, sizeof(f), "%s/data/GoldHEN", racineEssai());
    r.emulateur = strstr(journal, "jvm: suspension par signal") != NULL || (strstr(journal, "jvm: suspension par exception") == NULL && access(f, F_OK) != 0);
    /* le moteur qui a vraiment servi, pas celui qui est réglé : Mesa signe ses mesures */
    r.moteur = strstr(jeu, " ms, Mesa") != NULL ? 2 : strstr(jeu, "gfx: image ") != NULL ? 1 : 0;
    {
        static Plugin g[PLUGINS_MAX];
        n = reglagesPlugins(LANCEUR, racineEssai(), id, g, PLUGINS_MAX);
        r.plugins = n < 0 ? -1 : 0;
        for(i = 0; i < n; i++) if(g[i].actif || g[i].partout) { r.plugins++; if(strcasestr(g[i].fichier, "gnmscale") != NULL) r.gnmscale = 1; }
    }
    { char noms[200]; r.eteints = modsEteints(id, noms, sizeof(noms)); }
    modpack = partageLirePack(LANCEUR, id, &r.pack, &modifie) == 0;
    r.modifie = modpack && modifie;
    if(!modpack || modifie) {       /* un modpack intact se dit d'un mot */
        n = contenuReferences(id, CONTENU_MODS, projet, version, PARTAGE_MODS, &hors);
        r.hors = hors;
        for(i = 0; i < n; i++) { snprintf(r.mods[i].projet, sizeof(r.mods[i].projet), "%.15s", projet[i]); snprintf(r.mods[i].version, sizeof(r.mods[i].version), "%.15s", version[i]); }
        r.nmods = n > 0 ? n : 0;
    }
    if(shaderActive(id)) {
        n = contenuReferences(id, CONTENU_SHADERS, projet, version, 2, &hors);
        if(n == 1 && !hors) { snprintf(r.shader.projet, sizeof(r.shader.projet), "%.15s", projet[0]); snprintf(r.shader.version, sizeof(r.shader.version), "%.15s", version[0]); }
        else if(hors) r.hors = 1;
    }
    partagePreparer(LANCEUR, id, &r);
fin:
    free(journal);
}
/* Compte GitHub relié : tout ce qui attend part d'ici, sans rien demander. Ce qui n'est pas passé attend la prochaine fois. */
static volatile int githubPartis;       /* à annoncer par l'écran, sauf en mode silencieux */
static void envoyerPartages(void) {
    char ligne[PARTAGE_LIEN];
    struct dirent *e;
    DIR *d;
    Github g;
    int n = 0, r;
    if(!githubActif() || !partageActif(LANCEUR) || (d = opendir(LANCEUR "/instances")) == NULL) return;
    while(n < 10 && (e = readdir(d)) != NULL) {
        if(e->d_name[0] == '.' || !partagePret(LANCEUR, e->d_name, ligne, sizeof(ligne))) continue;
        if((r = githubEnvoyer(ligne)) != 0) break;
        partageClos(LANCEUR, e->d_name); n++;
    }
    closedir(d);
    githubLire(&g);
    if(n && !g.silencieux) githubPartis = n;
}
static void *partageFond(void *a) {
    Connexion *c;
    if(partageCharger(LANCEUR, &bases[0]) == 0) { __sync_synchronize(); baseLue = 0; }
    if(partageActif(LANCEUR)) { preparerPartage(); envoyerPartages(); }
    __sync_synchronize(); preparee = 1;
    if((c = httpsOuvrir()) != NULL) {       /* le dépôt peut manquer : silence */
        if(partageRecevoir(c, LANCEUR) == 0) {
            int i = baseLue == 1 ? 0 : 1;
            partageLiberer(&bases[i]);
            if(partageCharger(LANCEUR, &bases[i]) == 0) { __sync_synchronize(); baseLue = i; }
        }
        httpsFermer(c);
    }
    fondOccupe = 0;
    return NULL;
}
static void partageDemarrer(void) {
    pthread_t f;
    pthread_attr_t at;
    if(fondOccupe) return;
    fondOccupe = 1; preparee = 0;
    pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 20); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if(pthread_create(&f, &at, partageFond, NULL) != 0) fondOccupe = 0;
    pthread_attr_destroy(&at);
}

/* ---- le réglage ---- */
/* Les images par seconde ne sont notées que si ce fichier existe (ps4/gfx) : on le pose, et on ne retire que le nôtre. */
static void partageChoisir(int oui) {
    char *t;
    if(partageRegler(LANCEUR, oui) != 0) { snprintf(message, sizeof(message), "%s", _T("Impossible d'écrire : vérifiez la place libre de la console.")); messageRouge = 1; return; }
    partageAllume = oui;
    t = lireFin(MAJ_RACINE "/mesurer", 64);
    if(oui && t == NULL) { FILE *d = fopen(MAJ_RACINE "/mesurer", "wb"); if(d) { fputs("partage\n", d); fclose(d); } }
    else if(!oui && t != NULL && !strcmp(t, "partage\n")) unlink(MAJ_RACINE "/mesurer");
    free(t);
}
static void panneauPartage(float x, float w) {
    float y = 184 + 80;
    texte(x, 118, 40, CLAIR, w, _T("Partage de compatibilité"));
    rect(x, 184, 84, 40, partageAllume ? VERT : RELIEF); disque(partageAllume ? x + 64 : x + 20, 204, 16, CLAIR);
    texte(x + 100, 190, 28, CLAIR, w - 100, partageAllume ? _T("Activé") : _T("Coupé"));
    rect(x, 248, w, 2, RELIEF);
    y += paragraphe(x, y, 26, CLAIR, w, 3, _T("Après une partie, une ligne discrète sur la page de l'instance propose d'en partager les données techniques, pour alimenter les niveaux de compatibilité.")) + 14;
    y += paragraphe(x, y, 24, GRIS, w, 3, _T(partage_phrases[1])) + 14;
    paragraphe(x, y, 24, GRIS, w, 3, _T(partage_phrases[6]));
}

/* ---- la banderole et son détail ---- */
static int aPartager, partageOuvert, partageAvisChoisi, partageReglages, coteQr;
static char ligneAPartager[PARTAGE_LIEN];
static unsigned char qrPartage[PARTAGE_QR * PARTAGE_QR];
static void banderoleLire(void) {
    Github g;
    githubLire(&g);
    /* relié : la banderole ne sert plus, sauf si GitHub refuse ; jamais en mode silencieux */
    aPartager = page == OPTIONS && !(githubActif() && (g.silencieux || !g.echec)) && partagePret(LANCEUR, instance, ligneAPartager, sizeof(ligneAPartager));
}
static void banderole(void) {      /* sous la liste, jamais sélectionnée */
    const float x = 64, y = 594, w = 1152;
    float fin = x + w - 14, l = largeur(22, _T("Détail"));
    rect(x, y, w, 34, 0x70312B25u); rect(x, y, 4, 34, opacite(VERT, .7f));
    texte(fin - l, y + 5, 22, GRIS, 0, _T("Détail"));
    signeBouton(fin - l - 24, y + 17, TRIANGLE);
    texte(x + 18, y + 5, 22, GRIS, w - l - 84, _T(partage_banniere));
}
static void refaireQr(void) {
    char lien[PARTAGE_LIEN];
    partageAvis(ligneAPartager, partageAvisChoisi, partageReglages);
    coteQr = partageLien(ligneAPartager, lien, sizeof(lien)) == 0 ? partageQr(lien, qrPartage) : 0;
}
static void partageOuvrir(void) {
    partageOuvert = 1; partageAvisChoisi = partageReglages = 0; message[0] = 0;
    refaireQr();
}
static void agirPartage(int b) {
    if(b & ROND) partageOuvert = 0;
    else if(b & (GAUCHE | DROITE)) { partageAvisChoisi = (partageAvisChoisi + (b & DROITE ? 1 : 5)) % 6; refaireQr(); }
    else if(b & CARRE) { partageReglages = !partageReglages; refaireQr(); }
    else if(b & (TRIANGLE | CROIX)) {
        partageClos(LANCEUR, instance);
        snprintf(message, sizeof(message), "%s", b & CROIX ? _T("Merci pour les autres joueurs !") : _T("Ce résultat ne sera pas partagé.")); messageRouge = 0;
        partageOuvert = aPartager = 0;
    }
}
/* La ligne n'a pas d'espace : coupée entre deux caractères. */
static float ligneCoupee(float x, float y, float taille, float w, int lignes, const char *s) {
    char l[200];
    int n = 0, k;
    for(k = 0; *s && k < lignes; k++) {
        for(n = 1; s[n] && n < (int)sizeof(l) - 1; n++) { memcpy(l, s, n + 1); l[n + 1] = 0; if(largeur(taille, l) > w) break; }
        snprintf(l, sizeof(l), "%.*s", n, s);
        texte(x, y + k * taille * 1.15f, taille, GRIS, k == lignes - 1 ? w : 0, k == lignes - 1 ? s : l);
        s += n;
    }
    return k * taille * 1.15f;
}
static void dialoguePartage(void) {
    const float x = 56, w = 624;
    float y = 92;
    char s[200];
    int i, j;
    rect(0, 0, 1280, 652, 0xD0000000u);
    rect(32, 24, 1216, 616, RELIEF); rect(32, 24, 1216, 4, VERT);
    texte(x, 42, 32, CLAIR, 1168, _T(partage_phrases[0]));
    y += paragraphe(x, y, 24, CLAIR, w, 3, _T(partage_phrases[1])) + 8;
    for(i = 2; i < PARTAGE_PHRASES; i++) y += paragraphe(x, y, 21, GRIS, w, 3, _T(partage_phrases[i])) + 6;
    y += 4; rect(x, y, w, 2, PANNEAU); y += 8;
    ligneCoupee(x, y, 17, w, 6, ligneAPartager);
    snprintf(s, sizeof(s), "%s : %s", _T("Votre avis"), partageAvisChoisi ? _T(compatNom(partageAvisChoisi)) : _T("non donné"));
    rect(x, 548, w, 34, PANNEAU); flecheG(x + 10, 565, 7, CLAIR); flecheD(x + w - 10, 565, 7, CLAIR); centre(x + w / 2, 551, 24, CLAIR, w - 60, s);
    snprintf(s, sizeof(s), "%s : %s", _T("Réglages changés"), partageReglages ? _T("Oui") : _T("Non"));
    rect(x, 590, w, 34, PANNEAU); signeBouton(x + 20, 607, CARRE); centre(x + w / 2, 593, 24, CLAIR, w - 80, s);
    if(coteQr) {
        float p = floorf(560.f / (coteQr + 8)), c = p * (coteQr + 8), qx = 1232 - c - (544 - c) / 2, qy = 332 - c / 2 + 16;
        rect(qx, qy, c, c, 0xFFFFFFFFu);
        for(j = 0; j < coteQr; j++) for(i = 0; i < coteQr; i++) {
            int k = i;
            if(!qrPartage[j * coteQr + i]) continue;
            while(i + 1 < coteQr && qrPartage[j * coteQr + i + 1]) i++;
            rect(qx + (k + 4) * p, qy + (j + 4) * p, (i - k + 1) * p, p, 0xFF000000u);
        }
    }
}

/* ---- la fiche d'un modpack, d'un mod ou d'un shader ---- */
/* 1 : un niveau connu, écrit à partir de *y. */
static int compatFiche(float x, float *y, float w, const char *mc, const char *ch) {
    PartageEntree o[COMPAT_SOURCES];
    int vu[COMPAT_SOURCES], s, sorteFiche = mf.pack ? SORTE_MODPACK : mfSorte == CONTENU_MODS ? SORTE_MOD : mfSorte == CONTENU_SHADERS ? SORTE_SHADER : -1;
    char t[240];
    if(mfEtat != 1 || sorteFiche < 0 || !*mc) return 0;
    if((s = partageChercher(base(), sorteFiche, mf.projet, mf.vid, mc, ch, o, vu)) < 0) return 0;
    symbole(x, *y, o[s].niveau);
    snprintf(t, sizeof(t), "%s%s", _T(compatNom(o[s].niveau)), s == COMPAT_EMULATEUR ? "  ·  " COMPAT_SHADPS4 : "");
    texte(x + 40, *y, 26, CLAIR, w - 40, t); *y += 31;
    t[0] = 0;
    if(s == COMPAT_CONSOLE) snprintf(t, sizeof(t), "%s%s%s", _T(compatSourceNom(s)), o[s].joueur ? "" : "  ·  ", o[s].joueur ? "" : _T(COMPAT_AUTO));
    else if(s == COMPAT_COMMUNAUTE) snprintf(t, sizeof(t), "%s  ·  %s", _T(compatSourceNom(s)), _T(compatConfiance(o[s].rapports)));
    if(t[0]) *y += paragraphe(x, *y, 22, GRIS, w, 2, t);
    if(vu[s] == 2) *y += paragraphe(x, *y, 22, GRIS, w, 2, _T("Mesuré sur une autre version"));
    *y += 6;
    return 1;
}
