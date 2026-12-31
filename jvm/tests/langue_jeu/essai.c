/* La langue du launcher suit dans options.txt : essai de langueJeu (coeur.c) et du choix global de l'écran partagé. */
#include "../../ps4/lanceur/coeur.c"
int ps4Seed(unsigned char *o, unsigned n) { FILE *f = fopen("/dev/urandom", "rb"); int r = f && fread(o, 1, n, f) == n; if(f) fclose(f); return r ? 0 : -1; }
static int nfautes;
static void ok(int v, const char *q) { printf("%s %s\n", v ? "ok   " : "FAUTE", q); nfautes += !v; }
static int vaut(const char *f, const char *t) { char p[600]; char *c; int r; snprintf(p, sizeof(p), "%s/instances/A/%s", racine, f); c = lire(p); r = c && !strcmp(c, t); if(!r) printf("   lu « %s »\n", c ? c : "rien"); free(c); return r; }
static void pose(const char *f, const char *t) { char p[600]; snprintf(p, sizeof(p), "%s/instances/A/%s", racine, f); ecrireFichier(p, t); }
int main(int n, char **a) {
    (void)n; snprintf(racine, sizeof(racine), "%s", a[1]); langueInit(racine, 2);
    langueJeu("A", "1.8.9"); ok(vaut(".minecraft/options.txt", "lang:fr_FR\n"), "jamais lancée : fr_FR");
    pose(".minecraft/options.txt", "lang:de_DE\nfov:0.5\n"); langueJeu("A", "1.8.9"); ok(vaut(".minecraft/options.txt", "lang:de_DE\nfov:0.5\n"), "choix fait dans le jeu gardé");
    pose("langue_jeu", ""); pose(".minecraft/options.txt", "fov:0.5\nlang:en_us\nguiScale:2\n"); langueJeu("A", "1.20.1"); ok(vaut(".minecraft/options.txt", "fov:0.5\nlang:fr_fr\nguiScale:2\n"), "anglais du modpack ou d'avant remplacé, le reste intact");
    pose("langue_jeu", ""); pose(".minecraft/options.txt", "fov:0.5"); langueJeu("A", "1.20.1"); ok(vaut(".minecraft/options.txt", "fov:0.5\nlang:fr_fr\n"), "sans langue : ajoutée");
    langueChoisir(L_EN); langueJeu("A", "1.20.1"); ok(vaut(".minecraft/options.txt", "fov:0.5\nlang:en_us\n"), "langue du launcher changée : le jeu suit");
    ok(!duoActif("A", ""), "écran partagé : non d'origine"); duoDefautRegler(1); ok(duoActif("A", "") && duoActif("A", "Forge"), "oui pour toutes");
    duoRegler("A", 0); ok(!duoActif("A", ""), "l'instance garde son choix"); duoDefautRegler(0); duoRegler("A", 1); ok(duoActif("A", ""), "et dans l'autre sens");
    printf("%d faute(s)\n", nfautes); return nfautes != 0;
}
