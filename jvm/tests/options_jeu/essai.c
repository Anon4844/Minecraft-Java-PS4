/* Essai de options_jeu sur des copies. essai <racine> <instance> <version>... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "options_jeu.h"

static int fautes;
#define VERIFIE(c, ...) do { if(!(c)) { fautes++; printf("FAUTE ligne %d : ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while(0)
static char *lire(const char *f, size_t *n) {
    FILE *s = fopen(f, "rb");
    char *t = calloc(1, 3 << 20);
    *n = s ? fread(t, 1, (3 << 20) - 1, s) : 0;
    if(s) fclose(s);
    return t;
}
static void mettre(const char *f, const void *t, size_t n) { FILE *s = fopen(f, "wb"); fwrite(t, 1, n, s); fclose(s); }
static const char *const liees[] = { "cutoutLeaves", "improvedTransparency" };
static const char *const conseillees[] = { "maxFps", "enableVsync", "renderDistance", "fancyGraphics", "ao", "particles", "renderClouds", "entityShadows",
    "snooperEnabled", "pauseOnLostFocus", "graphicsMode", "graphicsPreset", "cutoutLeaves", "improvedTransparency", "clouds", "simulationDistance" };
/* Le fichier sans les lignes des clés données : le reste doit être identique à l'octet près. */
static char *sans(const char *t, const char *const *cles, int nc) {
    char *o = calloc(1, strlen(t) + 1), *w = o;
    while(*t) {
        const char *e = strchr(t, '\n');
        size_t l = e ? (size_t)(e - t + 1) : strlen(t);
        int i, saute = 0;
        for(i = 0; i < nc; i++) if(cles[i] && strncmp(t, cles[i], strlen(cles[i])) == 0 && t[strlen(cles[i])] == ':') saute = 1;
        if(!saute) { memcpy(w, t, l); w += l; }
        t += l;
    }
    return o;
}
static const OptionJeu *cherche(const OptionJeu *o, int n, const char *cle) {
    int i;
    for(i = 0; i < n; i++) if(strcmp(o[i].cle, cle) == 0) return &o[i];
    return NULL;
}
static void instance(const char *racine, const char *id, const char *mc) {
    OptionJeu o[OPTIONS_JEU_MAX], p[OPTIONS_JEU_MAX];
    char f[800], m[800], *avant, *apres, *a, *b;
    size_t n0, n1;
    int i, n, np, sens;
    snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/options.txt", racine, id);
    snprintf(m, sizeof(m), "%s/instances/%s/.minecraft/.reglages_ps4", racine, id);
    avant = lire(f, &n0);
    n = optionsJeuLire(racine, id, mc, o, OPTIONS_JEU_MAX);
    apres = lire(f, &n1);
    VERIFIE(n0 == n1 && memcmp(avant, apres, n0) == 0 && access(m, F_OK) != 0, "%s : lire a écrit", id);
    printf("== %s (%s) : %d réglages\n  ", id, mc, n);
    for(i = 0; i < n; i++) printf("%s=%s%s", o[i].cle, o[i].valeur, i + 1 < n ? ", " : "\n");
    VERIFIE(n > 10, "%s : trop peu", id);
    VERIFIE(!(cherche(o, n, "clouds") && cherche(o, n, "renderClouds")), "%s : nuages en double", id);
    free(avant); free(apres);
    /* un premier changement pose la marque et les valeurs conseillées ; ensuite seule la ligne visée bouge */
    VERIFIE(optionsJeuConseillees(racine, id, mc) == 0 && access(m, F_OK) == 0, "%s : conseillées", id);
    n = optionsJeuLire(racine, id, mc, o, OPTIONS_JEU_MAX);
    for(i = 0; i < n; i++) for(sens = 1; sens >= -1; sens -= 2) {
        const char *cles[3] = { o[i].cle, NULL, NULL };
        const OptionJeu *x;
        if(!(o[i].permis & (sens > 0 ? 2 : 1))) continue;
        if(strcmp(o[i].cle, "graphicsPreset") == 0) { cles[1] = liees[0]; cles[2] = liees[1]; }
        avant = lire(f, &n0);
        VERIFIE(optionsJeuChanger(racine, id, mc, o[i].cle, sens) == 0, "%s %s", id, o[i].cle);
        np = optionsJeuLire(racine, id, mc, p, OPTIONS_JEU_MAX);
        x = cherche(p, np, o[i].cle);
        VERIFIE(np == n && x && strcmp(x->valeur, o[i].valeur), "%s %s %+d n'a pas changé (%s)", id, o[i].cle, sens, o[i].valeur);
        VERIFIE(optionsJeuChanger(racine, id, mc, o[i].cle, -sens) == 0, "%s %s retour", id, o[i].cle);
        np = optionsJeuLire(racine, id, mc, p, OPTIONS_JEU_MAX);
        x = cherche(p, np, o[i].cle);
        /* entre deux crans (« 26 % » par pas de 10), le retour rejoint le cran : pas de comparaison */
        VERIFIE(x && (strcmp(x->valeur, o[i].valeur) == 0 || (strchr(o[i].valeur, '%') && atoi(o[i].valeur) % 10)), "%s %s : %s puis %s", id, o[i].cle, o[i].valeur, x ? x->valeur : "?");
        apres = lire(f, &n1);
        a = sans(avant, cles, 3); b = sans(apres, cles, 3);
        /* une clé ajoutée peut terminer la dernière ligne */
        VERIFIE(strncmp(a, b, strlen(a)) == 0 && strspn(b + strlen(a), "\r\n") == strlen(b + strlen(a)), "%s %s : autres lignes changées", id, o[i].cle);
        free(avant); free(apres); free(a); free(b);
    }
    /* conseillées : rien d'autre ne bouge, et deux fois de suite ne change plus rien */
    for(i = 0; i < n; i++) optionsJeuChanger(racine, id, mc, o[i].cle, 1);
    avant = lire(f, &n0);
    VERIFIE(optionsJeuConseillees(racine, id, mc) == 0, "%s : conseillées", id);
    apres = lire(f, &n1);
    a = sans(avant, conseillees, 16); b = sans(apres, conseillees, 16);
    VERIFIE(strcmp(a, b) == 0, "%s : conseillées touche d'autres lignes", id);
    VERIFIE(optionsJeuConseillees(racine, id, mc) == 0, "%s", id);
    free(avant); avant = lire(f, &n0);
    VERIFIE(n0 == n1 && memcmp(avant, apres, n0) == 0, "%s : conseillées instable", id);
    free(avant); free(apres); free(a); free(b);
}
static void limites(const char *racine) {
    OptionJeu o[OPTIONS_JEU_MAX];
    const OptionJeu *x;
    char f[900], d[800], *t, *gros = malloc(2 << 20);
    size_t n;
    int i, k;
    snprintf(d, sizeof(d), "%s/instances/bord", racine); mkdir(d, 0777);
    snprintf(d, sizeof(d), "%s/instances/bord/.minecraft", racine);
    snprintf(f, sizeof(f), "%s/options.txt", d);
    VERIFIE(optionsJeuLire(racine, "..", "1.8.9", o, 40) == 0 && optionsJeuLire(racine, "a/b", "1.8.9", o, 40) == 0, "nom");
    VERIFIE(optionsJeuLire(racine, "absente", "1.8.9", o, 40) == 0 && optionsJeuChanger(racine, "absente", "1.8.9", "fov", 1) == -1, "absente");
    VERIFIE(optionsJeuLire(racine, "bord", "1.8.9", o, 40) > 10 && optionsJeuLire(racine, "bord", "1.8.9", o, 3) == 3, "sans fichier");
    VERIFIE(optionsJeuChanger(racine, "bord", "1.8.9", "renderDistance", 1) == 0, "créer");
    t = lire(f, &n); VERIFIE(strstr(t, "renderDistance:9\n") && strstr(t, "maxFps:60\n") && strstr(t, "particles:1\n"), "contenu : %s", t); free(t);
    VERIFIE(optionsJeuChanger(racine, "bord", "1.8.9", "simulationDistance", 1) == -1, "clé hors version");
    VERIFIE(optionsJeuChanger(racine, "bord", "1.8.9", "fov", 2) == -1 && optionsJeuChanger(racine, "bord", "1.8.9", "inconnue", 1) == -1, "arguments");
    mettre(f, "", 0); VERIFIE(optionsJeuLire(racine, "bord", "1.21.11", o, 40) > 10, "vide");
    mettre(f, "a\0b\n", 4); VERIFIE(optionsJeuLire(racine, "bord", "1.8.9", o, 40) == 0 && optionsJeuConseillees(racine, "bord", "1.8.9") == -1, "binaire");
    memset(gros, 'a', 2 << 20); mettre(f, gros, 2 << 20);
    VERIFIE(optionsJeuLire(racine, "bord", "1.8.9", o, 40) == 0 && optionsJeuChanger(racine, "bord", "1.8.9", "fov", 1) == -1, "énorme");
    free(t = lire(f, &n)); VERIFIE(n == 2 << 20, "énorme touché");
    /* valeurs inattendues, fin de ligne Windows, pas de fin à la dernière ligne, clé en double */
    strcpy(gros, "renderDistance:999999999999\r\nfov:abc\r\nmaxFps:260\r\nao:éééééééééééééééééééééééééééééé\r\ngamma:15.0\r\nrenderClouds:\"fast\"\r\n"
                 "guiScale:\r\nkey_key.jump:57\r\nparticles:0\r\nparticles:2");
    mettre(f, gros, strlen(gros));
    k = optionsJeuLire(racine, "bord", "1.8.9", o, 40);
    for(i = 0; i < k; i++) printf("  %s=[%s]%d", o[i].cle, o[i].valeur, o[i].permis);
    printf("\n");
    x = cherche(o, k, "maxFps"); VERIFIE(x && strcmp(x->valeur, "Sans limite") == 0, "260");
    x = cherche(o, k, "particles"); VERIFIE(x && strcmp(x->valeur, "Minimales") == 0, "double");
    VERIFIE(cherche(o, k, "bobView") == NULL, "clé absente montrée");
    { static const char *const c[] = { "renderDistance", "fov", "maxFps", "ao", "gamma", "renderClouds", "guiScale", "particles" };
      for(i = 0; i < 8; i++) VERIFIE(optionsJeuChanger(racine, "bord", "1.8.9", c[i], 1) == 0, "%s", c[i]); }
    t = lire(f, &n);
    VERIFIE(strcmp(t, "renderDistance:8\r\nfov:0.0\r\nmaxFps:60\r\nao:0\r\ngamma:1.0\r\nrenderClouds:\"true\"\r\nguiScale:0\r\nkey_key.jump:57\r\nparticles:0\r\nparticles:0") == 0,
            "bords :\n%s", t);
    free(t); free(gros);
    /* distance de simulation : 6 à partir de 1.18, jamais avant, et un choix déjà là reste */
    snprintf(f, sizeof(f), "%s/.reglages_ps4", d); unlink(f); snprintf(f, sizeof(f), "%s/options.txt", d); unlink(f);
    VERIFIE(optionsJeuChanger(racine, "bord", "1.17.1", "renderDistance", 1) == 0, "1.17.1");
    t = lire(f, &n); VERIFIE(!strstr(t, "simulationDistance"), "avant 1.18 : %s", t); free(t);
    snprintf(f, sizeof(f), "%s/.reglages_ps4", d); unlink(f); snprintf(f, sizeof(f), "%s/options.txt", d); unlink(f);
    VERIFIE(optionsJeuChanger(racine, "bord", "1.18", "renderDistance", 1) == 0, "1.18");
    t = lire(f, &n); VERIFIE(strstr(t, "simulationDistance:6\n") != NULL, "1.18 : %s", t); free(t);
    snprintf(f, sizeof(f), "%s/.reglages_ps4", d); unlink(f); snprintf(f, sizeof(f), "%s/options.txt", d);
    mettre(f, "simulationDistance:10\n", 22); VERIFIE(optionsJeuChanger(racine, "bord", "26.1.2", "renderDistance", 1) == 0, "26.1.2");
    t = lire(f, &n); VERIFIE(strstr(t, "simulationDistance:10\n") != NULL, "choix du joueur : %s", t); free(t);
    VERIFIE(optionsJeuConseillees(racine, "bord", "26.1.2") == 0, "conseillées");
    t = lire(f, &n); VERIFIE(strstr(t, "simulationDistance:6\n") != NULL, "conseillées demandées : %s", t); free(t);
    snprintf(f, sizeof(f), "%s/options.txt.tmp", d); VERIFIE(access(f, F_OK) != 0, "temporaire resté");
}
int main(int c, char **v) {
    int i;
    if(c < 2) return 2;
    for(i = 2; i + 1 < c; i += 2) instance(v[1], v[i], v[i + 1]);
    limites(v[1]);
    printf(fautes ? "%d faute(s)\n" : "tout passe\n", fautes);
    return fautes != 0;
}
