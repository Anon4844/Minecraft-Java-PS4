/* Essais PC de la mesure du disque et du ménage, dans un faux /data/mcps4. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "stockage.h"

static int fautes;
static char base[400];
#define VERIFIE(c, ...) do { if(!(c)) { fautes++; printf("FAUTE ligne %d : ", __LINE__); printf(__VA_ARGS__); puts(""); } } while(0)
static const char *ici(const char *f) { static char p[4][700]; static int i; i = (i + 1) & 3; snprintf(p[i], sizeof(p[i]), "%s/%s", base, f); return p[i]; }
static void dossiers(const char *f) {
    char d[700], *p;
    snprintf(d, sizeof(d), "%s", f);
    for(p = d + 1; (p = strchr(p, '/')) != NULL; p++) { *p = 0; mkdir(d, 0777); *p = '/'; }
}
static void poser(const char *nom, int taille) {
    const char *f = ici(nom);
    FILE *o;
    dossiers(f); o = fopen(f, "wb"); assert(o);
    while(taille-- > 0) fputc('x', o);
    fclose(o);
}
static int la(const char *f) { struct stat s; return lstat(ici(f), &s) == 0; }

int main(int argc, char **argv) {
    static StockageVue v;
    char r[500], lien[700];
    volatile int arret = 1;
    int n, i;
    assert(argc == 2);
    snprintf(base, sizeof(base), "%s", argv[1]);
    snprintf(r, sizeof(r), "%s/mcps4", base);
    poser("dehors/precieux.tmp", 5000); poser("dehors/precieux.txt", 7000);
    poser("mcps4/journal.txt", 10); poser("mcps4/journal.1.txt", 20); poser("mcps4/journal.2.txt", 30); poser("mcps4/shaders_refuses.txt", 40);
    poser("mcps4/rapports/rapport-1.txt", 100); poser("mcps4/java17.elf", 1000); poser("mcps4/nouveau.elf.part", 3);
    poser("mcps4/launcher/libraries/a/b/c.jar", 2000); poser("mcps4/launcher/libraries/a/d.jar.tmp", 5);
    poser("mcps4/launcher/assets/objects/ab/abc", 3000);
    poser("mcps4/launcher/meta/index.json", 50); poser("mcps4/launcher/meta/modpack.mrpack", 60); poser("mcps4/launcher/meta/images/i1", 70); poser("mcps4/launcher/meta/x.json.tmp", 7);
    poser("mcps4/launcher/instances/Un/mmc-pack.json", 1); poser("mcps4/launcher/instances/Un/.minecraft/saves/Monde/level.dat", 400);
    poser("mcps4/launcher/instances/Un/.minecraft/saves/Monde/region/r.tmp", 9); poser("mcps4/launcher/instances/Un/.minecraft/mods/m.jar", 200);
    poser("mcps4/launcher/instances/Un/.minecraft/shaderpacks/s.zip", 300); poser("mcps4/launcher/instances/Un/.minecraft/resourcepacks/p.zip", 500);
    poser("mcps4/launcher/instances/Un/.minecraft/logs/latest.log", 600);
    poser("mcps4/launcher/instances/Deux/mmc-pack.json", 5000);
    /* des liens vers l'extérieur, partout où le ménage passe : jamais suivis */
    { static const char *const l[] = { "mcps4/rapports/dehors", "mcps4/dehors", "mcps4/launcher/meta/images/dehors", "mcps4/launcher/libraries/dehors", "mcps4/launcher/instances/lien", "mcps4/launcher/instances/Un/.minecraft/saves/dehors" };
      for(i = 0; i < 6; i++) { snprintf(lien, sizeof(lien), "%s/dehors", base); assert(symlink(lien, ici(l[i])) == 0); } }

    VERIFIE(stockageMesurer(r, &v, NULL) == 0, "mesure");
    VERIFIE(v.libre > 0 && v.total >= v.libre, "disque %lld %lld", v.libre, v.total);
    VERIFIE(v.jeu == 2005, "jeu %lld", v.jeu);
    VERIFIE(v.assets == 3000, "assets %lld", v.assets);
    VERIFIE(v.ninstances == 2 && !strcmp(v.inst[0].id, "Deux") && !strcmp(v.inst[1].id, "Un"), "instances %d", v.ninstances);
    VERIFIE(v.inst[1].total == 2010 && v.inst[1].mondes == 409 && v.inst[1].mods == 200 && v.inst[1].shaders == 300 && v.inst[1].packs == 500, "Un %lld %lld", v.inst[1].total, v.inst[1].mondes);
    VERIFIE(v.instances == 7010, "instances %lld", v.instances);
    VERIFIE(v.journaux == 200, "journaux %lld", v.journaux);
    VERIFIE(v.temporaires == 3 + 5 + 60 + 70 + 7, "temporaires %lld", v.temporaires);

    VERIFIE(stockagePrevoir(r, MENAGE_JEU, &n, NULL) == -1, "jeu proposé avec des instances");
    VERIFIE(stockageVider(r, MENAGE_JEU, &n, NULL) == -1 && la("mcps4/launcher/libraries/a/b/c.jar"), "jeu effacé");
    VERIFIE(stockagePrevoir(r, MENAGE_JOURNAUX, &n, NULL) == 190 && n == 4 && la("mcps4/journal.1.txt"), "prévu journaux %d", n);
    VERIFIE(stockageVider(r, MENAGE_JOURNAUX, &n, &arret) == 0 && la("mcps4/journal.1.txt"), "abandon");
    VERIFIE(stockageVider(r, MENAGE_JOURNAUX, &n, NULL) == 190 && n == 4 && !la("mcps4/journal.1.txt") && !la("mcps4/rapports/rapport-1.txt") && la("mcps4/journal.txt"), "journaux");
    VERIFIE(stockagePrevoir(r, MENAGE_TEMPORAIRES, &n, NULL) == 145 && n == 5, "prévu temporaires %d", n);
    VERIFIE(stockageVider(r, MENAGE_TEMPORAIRES, &n, NULL) == 145 && !la("mcps4/nouveau.elf.part") && !la("mcps4/launcher/meta/images/i1") && la("mcps4/launcher/meta/index.json"), "temporaires");
    VERIFIE(la("mcps4/launcher/instances/Un/.minecraft/saves/Monde/region/r.tmp") && la("mcps4/launcher/instances/Un/.minecraft/logs/latest.log"), "instance touchée");
    VERIFIE(la("dehors/precieux.tmp") && la("dehors/precieux.txt"), "lien suivi");

    /* plus aucune instance : les bibliothèques peuvent partir */
    snprintf(lien, sizeof(lien), "rm -rf '%s/launcher/instances'", r); assert(system(lien) == 0);
    VERIFIE(stockagePrevoir(r, MENAGE_JEU, &n, NULL) == 5000 && n == 2, "prévu jeu %d", n);
    VERIFIE(stockageVider(r, MENAGE_JEU, &n, NULL) == 5000 && !la("mcps4/launcher/assets/objects/ab/abc") && la("dehors/precieux.txt"), "jeu");
    /* un dossier remplacé par un lien : rien */
    snprintf(lien, sizeof(lien), "rm -rf '%s/rapports' && ln -s '%s/dehors' '%s/rapports'", r, base, r); assert(system(lien) == 0);
    VERIFIE(stockageVider(r, MENAGE_JOURNAUX, &n, NULL) == 0 && la("dehors/precieux.txt"), "lien à la place des rapports");
    VERIFIE(stockagePrevoir("relatif", MENAGE_JOURNAUX, &n, NULL) == -1 && stockageMesurer("", &v, NULL) == -1, "racine refusée");
    printf("stockage : %d faute(s)\n", fautes);
    return fautes != 0;
}
