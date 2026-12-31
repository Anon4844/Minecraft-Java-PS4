#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "json.h"
#include "partage.h"
#include "version.h"

static const char *const sortes[SORTE_NB] = { "version", "modpack", "mod", "shader" };
static const char *const sources[COMPAT_SOURCES] = { "console", "communaute", "emulateur" };
static const char *const chargeurs[] = { "forge", "neoforge", "fabric", "quilt", "legacy-fabric" };

/* ---- contrôles : rien d'autre que ces formes n'entre ni ne sort ---- */
static const char alnum[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static int identifiant(const char *s) { return strlen(s) == 8 && strspn(s, alnum) == 8; }
static int refSure(const PartageRef *r) {
    return memchr(r->projet, 0, sizeof(r->projet)) && memchr(r->version, 0, sizeof(r->version)) && identifiant(r->projet) && identifiant(r->version);
}
/* « 1.20.1 », « 26.1 » : deux ou trois nombres d'un ou deux chiffres (une adresse réseau en a quatre). */
static int versionMc(const char *s) {
    int i, n;
    for(i = 0; i < 3; i++) {
        n = strspn(s, "0123456789");
        if(n < 1 || n > 2) return 0;
        s += n;
        if(!*s) return i > 0;
        if(*s++ != '.') return 0;
    }
    return 0;
}
/* Nom canonique, "" sans mods. Accepte « Forge 14.23 » et les uid de Prism. */
static const char *chargeurDe(const char *s) {
    static const char *const uid[] = { "net.minecraftforge", "net.neoforged", "net.fabricmc.fabric-loader", "org.quiltmc.quilt-loader", "net.fabricmc.intermediary-legacy" };
    size_t n = strcspn(s, " "), i, k;
    for(i = 0; i < 5; i++) {
        if(!strcmp(s, uid[i])) return chargeurs[i];
        for(k = 0; k < n && chargeurs[i][k] == tolower((unsigned char)s[k]); k++) ;
        if(k == n && !chargeurs[i][n]) return chargeurs[i];
    }
    return "";
}
static int borne(int v, int max) { return v < 0 ? 0 : v > max ? max : v; }

/* ---- fichiers ---- */
static char *lire(const char *f, long max) {
    struct stat s;
    FILE *d;
    char *t;
    if(stat(f, &s) != 0 || !S_ISREG(s.st_mode) || s.st_size > max || (d = fopen(f, "rb")) == NULL) return NULL;
    if((t = malloc(s.st_size + 1)) != NULL) t[fread(t, 1, s.st_size, d)] = 0;
    fclose(d);
    return t;
}
static int ecrire(const char *f, const char *t) {       /* tout ou rien */
    char n[700];
    FILE *d;
    int ok;
    snprintf(n, sizeof(n), "%s.neuf", f);
    if((d = fopen(n, "wb")) == NULL) return -1;
    ok = fputs(t, d) >= 0;
    ok &= fclose(d) == 0;
    if(!ok || rename(n, f) != 0) { unlink(n); return -1; }
    return 0;
}
static void chemin(const char *racine, const char *nom, char *o, size_t max) {
    snprintf(o, max, "%s/meta", racine); mkdir(o, 0777);
    snprintf(o, max, "%s/meta/%s", racine, nom);
}

/* ---- réglage ---- */
int partageActif(const char *racine) {
    char f[600], *t;
    int oui;
    chemin(racine, "partage.txt", f, sizeof(f));
    t = lire(f, 16);
    oui = t != NULL && !strcmp(t, "oui\n");
    free(t);
    return oui;
}
int partageRegler(const char *racine, int oui) {
    char f[600];
    chemin(racine, "partage.txt", f, sizeof(f));
    return ecrire(f, oui ? "oui\n" : "non\n");
}

/* ---- la ligne et le lien ---- */
/* v=2~l=01.00~mc=1.20.1~ch=fabric~c=ps4~ips=34~min=25~pl=0~av=4~reg=0~hors=0~modif=0~mot=1~plg=0~gs=0[~ete=N][~pack=P.V][~sh=P.V][~mods=P.V_P.V][~plus=N]
 * Aucune lettre à coder dans une adresse, aucun texte libre. */
#define PLACE_LIGNE (PARTAGE_LIEN - 1 - (int)sizeof(PARTAGE_FORMULAIRE) + 1)
int partageLigne(const PartageRapport *r, char *o, size_t max) {
    char t[PLACE_LIGNE + 64], mc[16], ch[32];
    int n, i, hors = !!r->hors, mis = 0, reste = 0;
    int moteur = r->moteur > 0 && r->moteur <= PARTAGE_MOTEUR_AUTRE ? r->moteur : PARTAGE_MOTEUR_INCONNU;
    int plugins = r->plugins < 0 ? -1 : borne(r->plugins, 99);
    if(r->gnmscale && plugins < 1) plugins = 1;
    snprintf(mc, sizeof(mc), "%.15s", r->mc); snprintf(ch, sizeof(ch), "%.31s", r->chargeur);
    if(!versionMc(mc)) return -1;
    if((r->pack.projet[0] && !refSure(&r->pack)) || (r->shader.projet[0] && !refSure(&r->shader))) hors = 1;
    for(i = 0; i < r->nmods && i < PARTAGE_MODS; i++) if(!refSure(&r->mods[i])) hors = 1;
    n = snprintf(t, sizeof(t), "v=2~l=%s~mc=%s~ch=%s~c=%s~ips=%d~min=%d~pl=%d~av=%d~reg=%d~hors=%d~modif=%d~mot=%d~plg=%d~gs=%d", VERSION_LANCEUR, mc, chargeurDe(ch),
                 r->emulateur ? "emu" : r->pro ? "pro" : "ps4", borne(r->ips, 240), borne(r->minutes, 999), borne(r->plantage, 8), borne(r->avis, 5), !!r->reglages, hors, !!r->modifie,
                 moteur, plugins, !!r->gnmscale);
    if(r->eteints > 0) n += snprintf(t + n, sizeof(t) - n, "~ete=%d", borne(r->eteints, 99));
    if(refSure(&r->pack)) n += snprintf(t + n, sizeof(t) - n, "~pack=%s.%s", r->pack.projet, r->pack.version);
    if(refSure(&r->shader)) n += snprintf(t + n, sizeof(t) - n, "~sh=%s.%s", r->shader.projet, r->shader.version);
    for(i = 0; i < r->nmods && i < PARTAGE_MODS; i++) {
        if(!refSure(&r->mods[i])) continue;
        if(!reste && n + (mis ? 18 : 23) + 9 <= PLACE_LIGNE) { n += snprintf(t + n, sizeof(t) - n, "%s%s.%s", mis ? "_" : "~mods=", r->mods[i].projet, r->mods[i].version); mis++; }
        else reste++;
    }
    if(r->nmods > PARTAGE_MODS) reste += r->nmods - PARTAGE_MODS;
    if(reste) n += snprintf(t + n, sizeof(t) - n, "~plus=%d", borne(reste, 999));
    if(n > PLACE_LIGNE || (size_t)n >= max) return -1;
    memcpy(o, t, n + 1);
    return 0;
}
int partageLien(const char *ligne, char *o, size_t max) {
    if(!*ligne || strspn(ligne, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789=~._-") != strlen(ligne)) return -1;
    return (size_t)snprintf(o, max, PARTAGE_FORMULAIRE "%s", ligne) < max && strlen(o) < PARTAGE_LIEN ? 0 : -1;
}
const char *const partage_phrases[PARTAGE_PHRASES] = {
    "Aider les autres joueurs ?",
    "Il faut un compte GitHub, et le nom de ce compte sera public à côté du résultat.",
    "Les données techniques de votre partie alimentent les niveaux de compatibilité que voient tous les joueurs.",
    "Le code QR ouvre sur votre téléphone un formulaire public avec la ligne ci-dessous, et rien d'autre.",
    "Pas de pseudo, de compte Minecraft, d'adresse, de nom de console ou de monde, ni de journal. Les mods ajoutés à la main ne sont pas nommés.",
    "Elle dit : version du launcher, de Minecraft et des mods connus, moteur graphique, nombre de plugins (et GnmScale), modèle de PS4, fluidité, durée, plantage et votre avis.",
    "Rien n'est envoyé tant que vous n'avez pas validé sur le téléphone.",
};
const char *const partage_banniere = "Pour aider : partagez les données techniques de votre partie, elles alimentent les compatibilités (compte GitHub)";
void partageTexte(const char *ligne, const char *(*traduire)(const char *), char *o, size_t max) {
    size_t n = 0;
    int i;
    for(i = 0; i < PARTAGE_PHRASES && n < max; i++) n += snprintf(o + n, max - n, "%s\n", traduire ? traduire(partage_phrases[i]) : partage_phrases[i]);
    if(n < max) snprintf(o + n, max - n, "\n%s\n", ligne);
}

/* ---- code QR, versions 1 à 15, correction L, mode octets (520 au plus) ---- */
typedef struct { int c; unsigned char *m, fixe[PARTAGE_QR * PARTAGE_QR]; } Qr;
static void poser(Qr *q, int x, int y, int noir) { q->m[y * q->c + x] = noir; q->fixe[y * q->c + x] = 1; }
static int fois(int a, int b) { int r = 0, i; for(i = 7; i >= 0; i--) { r = (r << 1) ^ ((r >> 7) * 0x11D); r ^= ((b >> i) & 1) * a; } return r; }
static void correction(const unsigned char *d, int nd, unsigned char *e, int ne) {
    unsigned char g[30] = { 0 };
    int i, j, racine = 1;
    g[ne - 1] = 1;
    for(i = 0; i < ne; i++) {
        for(j = 0; j < ne; j++) { g[j] = fois(g[j], racine); if(j + 1 < ne) g[j] ^= g[j + 1]; }
        racine = fois(racine, 2);
    }
    memset(e, 0, ne);
    for(i = 0; i < nd; i++) {
        int f = d[i] ^ e[0];
        memmove(e, e + 1, ne - 1); e[ne - 1] = 0;
        for(j = 0; j < ne; j++) e[j] ^= fois(g[j], f);
    }
}
static void viseur(Qr *q, int cx, int cy) {
    int x, y;
    for(y = -4; y <= 4; y++) for(x = -4; x <= 4; x++) {
        int d = abs(x) > abs(y) ? abs(x) : abs(y);
        if(cx + x >= 0 && cx + x < q->c && cy + y >= 0 && cy + y < q->c) poser(q, cx + x, cy + y, d != 2 && d != 4);
    }
}
static void format(Qr *q, int masque) {
    int r = 8 | masque, i, b, c = q->c;     /* niveau L : 01 */
    for(i = 0; i < 10; i++) r = (r << 1) ^ ((r >> 9) * 0x537);
    b = ((8 | masque) << 10 | r) ^ 0x5412;
#define BIT(n) ((b >> (n)) & 1)
    for(i = 0; i <= 5; i++) poser(q, 8, i, BIT(i));
    poser(q, 8, 7, BIT(6)); poser(q, 8, 8, BIT(7)); poser(q, 7, 8, BIT(8));
    for(i = 9; i < 15; i++) poser(q, 14 - i, 8, BIT(i));
    for(i = 0; i < 8; i++) poser(q, c - 1 - i, 8, BIT(i));
    for(i = 8; i < 15; i++) poser(q, 8, c - 15 + i, BIT(i));
    poser(q, 8, c - 8, 1);
#undef BIT
}
static void masquer(Qr *q, int k) {
    int x, y;
    for(y = 0; y < q->c; y++) for(x = 0; x < q->c; x++) {
        int v = k == 0 ? (x + y) % 2 : k == 1 ? y % 2 : k == 2 ? x % 3 : k == 3 ? (x + y) % 3 : k == 4 ? (x / 3 + y / 2) % 2
              : k == 5 ? x * y % 2 + x * y % 3 : k == 6 ? (x * y % 2 + x * y % 3) % 2 : ((x + y) % 2 + x * y % 3) % 2;
        if(v == 0 && !q->fixe[y * q->c + x]) q->m[y * q->c + x] ^= 1;
    }
}
static int penalite(const Qr *q) {
    int x, y, s, p = 0, noirs = 0, c = q->c;
    for(s = 0; s < 2; s++) for(y = 0; y < c; y++) {
        int suite = 0, avant = -1, fenetre = 0;
        for(x = 0; x < c; x++) {
            int v = q->m[s ? x * c + y : y * c + x];
            suite = v == avant ? suite + 1 : 1; avant = v;
            if(suite == 5) p += 3; else if(suite > 5) p++;
            fenetre = (fenetre << 1 | v) & 0x7FF;
            if(x >= 10 && (fenetre == 0x5D0 || fenetre == 0x05D)) p += 40;
        }
    }
    for(y = 0; y < c; y++) for(x = 0; x < c; x++) {
        const unsigned char *m = q->m + y * c + x;
        noirs += *m;
        if(x + 1 < c && y + 1 < c && m[0] == m[1] && m[0] == m[c] && m[0] == m[c + 1]) p += 3;
    }
    return p + abs(noirs * 20 - c * c * 10) / (c * c) * 10;
}
int partageQr(const char *texte, unsigned char m[PARTAGE_QR * PARTAGE_QR]) {
    static const int donnees[] = { 19, 34, 55, 80, 108, 136, 156, 194, 232, 274, 324, 370, 428, 461, 523 };
    static const int corr[] = { 7, 10, 15, 20, 26, 18, 20, 24, 30, 18, 20, 24, 26, 30, 22 };
    static const int blocs[] = { 1, 1, 1, 1, 1, 2, 2, 2, 2, 4, 4, 4, 4, 4, 6 };
    static const int repere[][3] = { { 0 }, { 18 }, { 22 }, { 26 }, { 30 }, { 34 }, { 22, 38 }, { 24, 42 }, { 26, 46 }, { 28, 50 },
                                     { 30, 54 }, { 32, 58 }, { 34, 62 }, { 26, 46, 66 }, { 26, 48, 70 } };
    unsigned char d[523] = { 0 }, e[6][30], tout[655];
    Qr q;
    int n = strlen(texte), v, i, j, k = 0, x, y, bit = 0, nd, nb, court, courts, tete, debut[6], nr, meilleur = 0, moins = 1 << 30;
    for(v = 0; v < 15 && n > donnees[v] - (v < 9 ? 2 : 3); v++) ;
    if(v == 15) return 0;
    nd = donnees[v]; nb = blocs[v]; court = nd / nb; courts = nb - nd % nb;
    tete = v < 9 ? 1 : 2;               /* octets de longueur, décalés d'un demi-octet */
    d[0] = 0x40 | (n >> (v < 9 ? 4 : 12));
    if(v < 9) d[1] = n << 4; else { d[1] = n >> 4; d[2] = n << 4; }
    for(i = 0; i < n; i++) { d[i + tete] |= (unsigned char)texte[i] >> 4; d[i + tete + 1] = (unsigned char)texte[i] << 4; }
    for(i = n + tete + 1; i < nd; i++) d[i] = (i - n - tete - 1) & 1 ? 0x11 : 0xEC;
    for(i = j = 0; j < nb; j++) { debut[j] = i; correction(d + i, court + (j >= courts), e[j], corr[v]); i += court + (j >= courts); }
    for(i = 0; i <= court; i++) for(j = 0; j < nb; j++) if(i < court || j >= courts) tout[k++] = d[debut[j] + i];
    for(i = 0; i < corr[v]; i++) for(j = 0; j < nb; j++) tout[k++] = e[j][i];

    memset(&q, 0, sizeof(q)); q.c = 21 + 4 * v; q.m = m;
    memset(m, 0, PARTAGE_QR * PARTAGE_QR);
    for(i = 0; i < q.c; i++) { poser(&q, 6, i, !(i & 1)); poser(&q, i, 6, !(i & 1)); }
    viseur(&q, 3, 3); viseur(&q, q.c - 4, 3); viseur(&q, 3, q.c - 4);
    for(nr = 0; nr < 3 && repere[v][nr]; nr++) ;       /* repères : toutes les paires, sauf sur les trois viseurs */
    for(i = -1; i < nr; i++) for(j = -1; j < nr; j++) {
        int cx = i < 0 ? 6 : repere[v][i], cy = j < 0 ? 6 : repere[v][j];
        if((i < 0 && (j < 0 || j == nr - 1)) || (j < 0 && i == nr - 1)) continue;
        for(y = -2; y <= 2; y++) for(x = -2; x <= 2; x++) poser(&q, cx + x, cy + y, abs(x) == 2 || abs(y) == 2 || (!x && !y));
    }
    format(&q, 0);
    if(v >= 6) {                        /* le numéro de version, à partir de la 7 */
        int r = v + 1;
        for(i = 0; i < 12; i++) r = (r << 1) ^ ((r >> 11) * 0x1F25);
        r |= (v + 1) << 12;
        for(i = 0; i < 18; i++) { poser(&q, q.c - 11 + i % 3, i / 3, (r >> i) & 1); poser(&q, i / 3, q.c - 11 + i % 3, (r >> i) & 1); }
    }
    for(x = q.c - 1; x > 0; x -= 2) {
        if(x == 6) x = 5;
        for(i = 0; i < q.c; i++) for(j = 0; j < 2; j++) {
            y = (x + 1) & 2 ? i : q.c - 1 - i;
            if(!q.fixe[y * q.c + x - j] && bit < k * 8) { m[y * q.c + x - j] = (tout[bit / 8] >> (7 - bit % 8)) & 1; bit++; }
        }
    }
    for(i = 0; i < 8; i++) {
        masquer(&q, i); format(&q, i);
        if((j = penalite(&q)) < moins) { moins = j; meilleur = i; }
        masquer(&q, i);
    }
    masquer(&q, meilleur); format(&q, meilleur);
    return q.c;
}

/* ---- la dernière partie ---- */
static int triMs(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x > y ? 1 : x < y ? -1 : 0; }
void partageSeance(const char *journal, int *ips, int *minutes) {
    enum { MAXI = 8192 };
    float *ms = malloc(MAXI * sizeof(*ms)), v;
    double duree = 0;
    const char *p = journal;
    int n = 0;
    *ips = *minutes = 0;
    if(ms == NULL) return;
    while((p = strstr(p, "gfx: image ")) != NULL) {
        p += 11;
        v = strtof(p, NULL);
        if(!(v > 0 && v < 10000)) continue;
        duree += v * 60;                /* une ligne toutes les 60 images */
        if(n < MAXI) ms[n++] = v;
    }
    if(n) { qsort(ms, n, sizeof(*ms), triMs); *ips = borne((int)(1000 / ms[n / 2] + .5f), 240); }
    *minutes = borne((int)(duree / 60000), 999);
    free(ms);
}

/* ---- la banderole ---- */
static int nomInstance(const char *s) { return *s && *s != '.' && !strpbrk(s, "/\\") && strlen(s) < 200; }
static void dansInstance(const char *racine, const char *instance, const char *nom, char *o, size_t max) {
    snprintf(o, max, "%s/instances/%s/%s", racine, instance, nom);
}
/* La ligne sans ce qui varie d'une partie à l'autre (images/s, durée, avis) : le même résultat ne se repropose pas. */
static void sujet(const char *ligne, char *o, size_t max) {
    static const char *const varie[] = { "~ips=", "~min=", "~av=", "~reg=" };
    size_t n = 0, i;
    while(*ligne && n + 1 < max) {
        for(i = 0; i < 4 && strncmp(ligne, varie[i], strlen(varie[i])); i++) ;
        if(i < 4) { ligne += strlen(varie[i]); ligne += strspn(ligne, "0123456789"); }
        else o[n++] = *ligne++;
    }
    o[n] = 0;
}
int partagePreparer(const char *racine, const char *instance, const PartageRapport *r) {
    char f[700], c[700], l[PARTAGE_LIEN], s[PARTAGE_LIEN], *clos;
    int meme;
    if(!partageActif(racine) || !nomInstance(instance)) return -1;
    if((r->minutes < 2 && !r->plantage) || partageLigne(r, l, sizeof(l)) != 0) return -1;     /* un ancien résultat attend encore : il reste */
    dansInstance(racine, instance, "partage-pret.txt", f, sizeof(f));
    dansInstance(racine, instance, "partage-clos.txt", c, sizeof(c));
    sujet(l, s, sizeof(s));
    clos = lire(c, PARTAGE_LIEN);
    meme = clos != NULL && !strcmp(clos, s);
    free(clos);
    if(meme) { unlink(f); return -1; }
    return ecrire(f, l);
}
int partagePret(const char *racine, const char *instance, char *ligne, size_t max) {
    char f[700], lien[PARTAGE_LIEN], *t;
    int ok;
    if(!partageActif(racine) || !nomInstance(instance)) return 0;
    dansInstance(racine, instance, "partage-pret.txt", f, sizeof(f));
    if((t = lire(f, PARTAGE_LIEN)) == NULL) return 0;
    ok = strlen(t) < max && partageLien(t, lien, sizeof(lien)) == 0;
    if(ok) strcpy(ligne, t);
    free(t);
    return ok;
}
int partageAvis(char *ligne, int avis, int reglages) {
    char *a = strstr(ligne, "~av="), *g = strstr(ligne, "~reg=");
    if(a == NULL || g == NULL || a[4] < '0' || a[4] > '5' || (g[5] != '0' && g[5] != '1')) return -1;
    a[4] = '0' + borne(avis, 5); g[5] = reglages ? '1' : '0';
    return 0;
}
void partageClos(const char *racine, const char *instance) {
    char f[700], c[700], s[PARTAGE_LIEN], *t;
    if(!nomInstance(instance)) return;
    dansInstance(racine, instance, "partage-pret.txt", f, sizeof(f));
    if((t = lire(f, PARTAGE_LIEN)) == NULL) return;
    sujet(t, s, sizeof(s));
    free(t);
    dansInstance(racine, instance, "partage-clos.txt", c, sizeof(c));
    ecrire(c, s);
    unlink(f);
}

/* ---- le modpack d'une instance ---- */
/* Somme des noms des mods présents : indépendante de l'ordre, change dès qu'un mod est ajouté, retiré ou éteint. */
static unsigned long signatureMods(const char *racine, const char *instance) {
    char d[700];
    unsigned long s = 0;
    struct dirent *e;
    DIR *o;
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/mods", racine, instance);
    if((o = opendir(d)) == NULL) return 0;
    while((e = readdir(o)) != NULL) {
        const char *p = e->d_name;
        unsigned h = 2166136261u;
        if(strstr(p, ".jar") == NULL || !strncmp(p, "ps4-", 4)) continue;
        for(; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
        s += h;
    }
    closedir(o);
    return s & 0xFFFFFFFFul;
}
int partageNoterPack(const char *racine, const char *instance, const char *projet, const char *version) {
    char f[700], t[64];
    if(!nomInstance(instance) || !identifiant(projet) || !identifiant(version)) return -1;
    snprintf(f, sizeof(f), "%s/instances/%s/partage-pack.txt", racine, instance);
    snprintf(t, sizeof(t), "%s %s %lu\n", projet, version, signatureMods(racine, instance));
    return ecrire(f, t);
}
int partageLirePack(const char *racine, const char *instance, PartageRef *pack, int *modifie) {
    char f[700], p[16], v[16], *t;
    unsigned long s;
    int ok;
    memset(pack, 0, sizeof(*pack)); *modifie = 0;
    if(!nomInstance(instance)) return -1;
    snprintf(f, sizeof(f), "%s/instances/%s/partage-pack.txt", racine, instance);
    if((t = lire(f, 128)) == NULL) return -1;
    ok = sscanf(t, "%15s %15s %lu", p, v, &s) == 3 && identifiant(p) && identifiant(v);
    free(t);
    if(!ok) return -1;
    strcpy(pack->projet, p); strcpy(pack->version, v);
    *modifie = s != signatureMods(racine, instance);
    return 0;
}

/* ---- compat.json ---- */
static int rang(const char *s, const char *const *l, int n) { int i; for(i = 0; i < n; i++) if(!strcmp(s, l[i])) return i; return -1; }
static int nombre(const Json *j, const char *cle, int max) {      /* absent ou hors bornes : -1 */
    Json *f = jsonCle(j, cle);
    char *fin;
    long v;
    if(f == NULL || f->type != 'n') return -1;
    v = strtol(f->txt, &fin, 10);
    return *fin || v < 0 || v > max ? -1 : (int)v;
}
static int entree(const Json *j, PartageEntree *e) {
    const char *id = jsonTexte(j, "id"), *v = jsonTexte(j, "v"), *mc = jsonTexte(j, "mc"), *ch = jsonTexte(j, "ch"), *l = jsonTexte(j, "l"), *d = jsonTexte(j, "d");
    memset(e, 0, sizeof(*e));
    e->sorte = rang(jsonTexte(j, "t"), sortes, SORTE_NB); e->source = rang(jsonTexte(j, "src"), sources, COMPAT_SOURCES);
    e->niveau = nombre(j, "niv", 5);
    if(e->sorte < 0 || e->source < 0 || e->niveau < 1 || !versionMc(mc) || (*ch && strcmp(chargeurDe(ch), ch))) return 0;
    if(e->sorte == SORTE_VERSION ? *id || *v : !identifiant(id) || (*v && !identifiant(v))) return 0;
    snprintf(e->projet, sizeof(e->projet), "%s", id); snprintf(e->version, sizeof(e->version), "%s", v);
    snprintf(e->mc, sizeof(e->mc), "%s", mc); snprintf(e->chargeur, sizeof(e->chargeur), "%s", ch);
    if(strlen(l) < sizeof(e->lanceur) && strspn(l, "0123456789.") == strlen(l)) strcpy(e->lanceur, l);
    if(strlen(d) == 10 && strspn(d, "0123456789-") == 10) strcpy(e->date, d);
    e->rapports = borne(nombre(j, "n", 1000000), 1000000); e->ips = borne(nombre(j, "ips", 240), 240);
    e->ancien = nombre(j, "old", 1) == 1;
    e->moteur = !strcmp(jsonTexte(j, "mot"), "atelier") ? PARTAGE_MOTEUR_ATELIER : !strcmp(jsonTexte(j, "mot"), "mesa") ? PARTAGE_MOTEUR_MESA : PARTAGE_MOTEUR_INCONNU;
    return 1;
}
void partageLiberer(PartageBase *b) { free(b->e); memset(b, 0, sizeof(*b)); }
int partageLire(char *texte, PartageBase *b) {
    Json *j, *l, *x;
    int n = 0;
    memset(b, 0, sizeof(*b));
    if(texte == NULL || strlen(texte) > PARTAGE_MAXI) { free(texte); return -1; }
    if((j = jsonLire(texte)) == NULL) return -1;
    l = jsonCle(j, "e");
    if(nombre(j, "format", 1) != 1 || l == NULL || l->type != '[') { jsonLiberer(j); return -1; }
    for(x = l->fils; x != NULL; x = x->suiv) n++;
    if((b->e = malloc((n ? n : 1) * sizeof(*b->e))) == NULL) { jsonLiberer(j); return -1; }
    for(x = l->fils; x != NULL; x = x->suiv) if(entree(x, &b->e[b->n])) b->n++;
    if(strlen(jsonTexte(j, "maj")) == 10) strcpy(b->maj, jsonTexte(j, "maj"));
    jsonLiberer(j);
    return 0;
}
int partageCharger(const char *racine, PartageBase *b) {
    char f[600];
    chemin(racine, "compat.json", f, sizeof(f));
    return partageLire(lire(f, PARTAGE_MAXI), b);
}
int partageGarder(const char *racine, const char *texte) {
    char f[600];
    PartageBase b;
    char *c = strdup(texte);
    if(partageLire(c, &b) != 0) return -1;
    partageLiberer(&b);
    chemin(racine, "compat.json", f, sizeof(f));
    return ecrire(f, texte);
}
typedef struct { Connexion *c; char *t; size_t n; } Recu;
static int recevoir(void *qui, const void *data, int n) {
    Recu *r = qui;
    if(httpsCode(r->c) != 200 || n < 0 || r->n + n > PARTAGE_MAXI) return 1;
    memcpy(r->t + r->n, data, n); r->n += n;
    return 0;
}
int partageRecevoir(Connexion *c, const char *racine) {
    Recu r = { c, malloc(PARTAGE_MAXI + 1), 0 };
    int rc = -1;
    if(r.t == NULL) return -1;
    if(httpsDemander(c, PARTAGE_URL, NULL, NULL, recevoir, &r) == 200) { r.t[r.n] = 0; rc = partageGarder(racine, r.t); }
    free(r.t);
    return rc;
}
static int meilleure(const PartageEntree *a, const PartageEntree *b) {      /* a vaut mieux que b comme approximation */
    return a->rapports != b->rapports ? a->rapports > b->rapports : strcmp(a->date, b->date) > 0;
}
int partageChercher(const PartageBase *b, int sorte, const char *projet, const char *version, const char *mc, const char *chargeur,
                    PartageEntree o[COMPAT_SOURCES], int vu[COMPAT_SOURCES]) {
    const char *ch = chargeurDe(chargeur);
    int i, s;
    memset(o, 0, COMPAT_SOURCES * sizeof(*o)); memset(vu, 0, COMPAT_SOURCES * sizeof(*vu));
    if(sorte == SORTE_VERSION) projet = version = "";
    for(i = 0; b != NULL && i < b->n; i++) {
        const PartageEntree *e = &b->e[i];
        int exacte;
        if(e->sorte != sorte || strcmp(e->projet, projet) || strcmp(e->mc, mc) || strcmp(e->chargeur, ch)) continue;
        s = e->source;
        exacte = !strcmp(e->version, version) ? 1 : 2;
        if(!vu[s] || exacte < vu[s] || (exacte == vu[s] && meilleure(e, &o[s]))) { o[s] = *e; vu[s] = exacte; }
    }
    if(sorte == SORTE_VERSION) {
        const Compat *c = compatDe(mc, ch);
        if(c != NULL && !vu[s = c->emulateur ? COMPAT_EMULATEUR : COMPAT_CONSOLE]) {
            PartageEntree *e = &o[s];
            e->source = s; e->niveau = c->niveau; e->ips = c->ips; e->rapports = c->joues; e->joueur = c->joueur; vu[s] = 1;
            snprintf(e->mc, sizeof(e->mc), "%s", mc); snprintf(e->chargeur, sizeof(e->chargeur), "%s", ch);
        }
    }
    for(s = 0; s < COMPAT_SOURCES; s++) if(vu[s] == 1) return s;      /* l'exacte d'abord, puis la mieux placée */
    for(s = 0; s < COMPAT_SOURCES; s++) if(vu[s]) return s;
    return -1;
}
