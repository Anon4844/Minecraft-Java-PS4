/* Essais PC du partage de compatibilité, sans réseau : essai DOSSIER [libZXing.so] [compat.json de rassembler.pl] */
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "partage.h"

/* le réseau, remplacé */
static const char *reponse; static int code_reponse;
int httpsCode(Connexion *c) { (void)c; return code_reponse; }
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui) {
    (void)c; (void)type;
    assert(!strcmp(url, PARTAGE_URL) && corps == NULL);
    if(reponse == NULL) return -1;
    return f(qui, reponse, strlen(reponse)) ? -1 : code_reponse;
}
static int essais;
#define OK(x) do { essais++; if(!(x)) { printf("ECHEC ligne %d : %s\n", __LINE__, #x); exit(1); } } while(0)

static void fichier(const char *f, const char *t) { FILE *d = fopen(f, "wb"); assert(d); fputs(t, d); fclose(d); }

typedef struct { const void *data; int format, w, h; } Vue;     /* pour voir le QR relu */
static void relire(const char *lib, const char *attendu) {
    unsigned char m[PARTAGE_QR * PARTAGE_QR];
    static unsigned char img[(PARTAGE_QR + 8) * 6 * (PARTAGE_QR + 8) * 6];
    int c = partageQr(attendu, m), x, y, cote;
    void *z, *(*iv)(const unsigned char *, int, int, int, int, int), *(*lire)(const void *, const void *);
    void *(*premier)(void *, int); char *(*texte)(const void *);
    OK(c > 0);
    if(!*lib) return;
    OK((z = dlopen(lib, RTLD_NOW)) != NULL);
    cote = (c + 8) * 6;
    memset(img, 255, sizeof(img));
    for(y = 0; y < c; y++) for(x = 0; x < c; x++) if(m[y * c + x]) { int i; for(i = 0; i < 6; i++) memset(img + ((y + 4) * 6 + i) * cote + (x + 4) * 6, 0, 6); }
    *(void **)&iv = dlsym(z, "ZXing_ImageView_new"); *(void **)&lire = dlsym(z, "ZXing_ReadBarcodes");
    *(void **)&premier = dlsym(z, "ZXing_Barcodes_at"); *(void **)&texte = dlsym(z, "ZXing_Barcode_text");
    OK(iv && lire && premier && texte);
    { void *v = iv(img, cote, cote, 0x01000000 /* Lum */, 0, 0), *r, *b; int (*taille)(const void *);
      *(void **)&taille = dlsym(z, "ZXing_Barcodes_size");
      OK(v && (r = lire(v, NULL)) != NULL && taille(r) == 1 && (b = premier(r, 0)) != NULL);
      OK(!strcmp(texte(b), attendu)); }
}

static PartageRapport exemple(void) {
    PartageRapport r;
    int i;
    memset(&r, 0, sizeof(r));
    strcpy(r.mc, "1.20.1"); strcpy(r.chargeur, "net.fabricmc.fabric-loader"); r.ips = 34; r.minutes = 25; r.avis = 4;
    for(i = 0; i < 30; i++) { snprintf(r.mods[i].projet, 16, "PROJ%04d", i); snprintf(r.mods[i].version, 16, "VERS%04d", i); }
    r.nmods = 30;
    return r;
}

int main(int argc, char **argv) {
    const char *racine = argv[1], *zx = argc > 2 ? argv[2] : "", *agrege = argc > 3 ? argv[3] : NULL;
    char l[600], lien[PARTAGE_LIEN], t[2000], f[900];
    PartageRapport r = exemple();
    PartageBase b;
    PartageEntree o[COMPAT_SOURCES];
    int vu[COMPAT_SOURCES], i;
    (void)argc;

    /* réglage : éteint tant qu'on n'a rien dit */
    OK(!partageActif(racine));
    OK(partageRegler(racine, 1) == 0 && partageActif(racine));
    OK(partageRegler(racine, 0) == 0 && !partageActif(racine));
    snprintf(f, sizeof(f), "%s/meta/partage.txt", racine); fichier(f, "n'importe quoi"); OK(!partageActif(racine));

    /* rapport : forme, longueur, mods en trop comptés */
    OK(partageLigne(&r, l, sizeof(l)) == 0);
    printf("ligne (%zu) : %s\n", strlen(l), l);
    OK(strstr(l, "~mc=1.20.1~ch=fabric~") && strstr(l, "~mods=PROJ0000.VERS0000_") && strstr(l, "~plus="));
    OK(partageLien(l, lien, sizeof(lien)) == 0);
    printf("lien : %zu octets\n", strlen(lien));

    /* moteur et greffons : juste après modif, bornés, et la place reste tenue au plus long */
    OK(!strncmp(l, "v=2~", 4) && strstr(l, "~modif=0~mot=0~plg=0~gs=0~mods="));
    r.moteur = PARTAGE_MOTEUR_MESA; r.plugins = 3; r.gnmscale = 1;
    OK(partageLigne(&r, l, sizeof(l)) == 0 && strstr(l, "~mot=2~plg=3~gs=1~"));
    r.eteints = 2; OK(partageLigne(&r, l, sizeof(l)) == 0 && strstr(l, "~gs=1~ete=2~")); r.eteints = 0;
    r.moteur = 77; r.plugins = -50; r.gnmscale = 0; OK(partageLigne(&r, l, sizeof(l)) == 0 && strstr(l, "~mot=0~plg=-1~gs=0~"));
    r.moteur = -1; r.plugins = 100000; OK(partageLigne(&r, l, sizeof(l)) == 0 && strstr(l, "~mot=0~plg=99~gs=0~"));
    r.plugins = 0; r.gnmscale = 7; OK(partageLigne(&r, l, sizeof(l)) == 0 && strstr(l, "~plg=1~gs=1~"));
    strcpy(r.mc, "10.20.30"); strcpy(r.chargeur, "legacy-fabric"); r.moteur = 3; r.plugins = 99; r.ips = 240; r.minutes = 999; r.plantage = 8; r.avis = 5;
    strcpy(r.pack.projet, "PACK0000"); strcpy(r.pack.version, "PACK0001"); r.shader = r.pack; r.nmods = 100000;
    OK(partageLigne(&r, l, sizeof(l)) == 0 && strstr(l, "~plus=999") && partageLien(l, lien, sizeof(lien)) == 0 && strlen(lien) < PARTAGE_LIEN);
    relire(zx, lien);

    /* rien de personnel ne passe, quoi qu'on mette dans les champs */
    r = exemple(); r.nmods = 4;
    strcpy(r.mods[0].projet, "Steve_99"); strcpy(r.mods[1].projet, "a@b.fr"); strcpy(r.mods[1].version, "/user/home/1"); strcpy(r.mods[2].projet, "198.51.100.5");
    strcpy(r.pack.projet, "MonMonde!"); strcpy(r.pack.version, "x"); memset(r.shader.projet, 'A', 16);
    snprintf(r.chargeur, sizeof(r.chargeur), "Pseudo 1.2.3.4");
    r.ips = 100000; r.minutes = -5; r.plantage = 99; r.avis = -1;
    OK(partageLigne(&r, l, sizeof(l)) == 0);
    OK(!strstr(l, "Steve") && !strstr(l, "@") && !strstr(l, "home") && !strstr(l, "192") && !strstr(l, "Monde") && !strstr(l, "Pseudo") && !strstr(l, "AAAA"));
    OK(strstr(l, "~ch=~") && strstr(l, "~hors=1~") && strstr(l, "~ips=240~min=0~pl=8~av=0~") && strstr(l, "~mods=PROJ0003.VERS0003"));
    strcpy(r.mc, "198.51.100.5"); OK(partageLigne(&r, l, sizeof(l)) != 0);
    strcpy(r.mc, "monde"); OK(partageLigne(&r, l, sizeof(l)) != 0);
    OK(partageLien("a b", lien, sizeof(lien)) != 0 && partageLien("a&body=x", lien, sizeof(lien)) != 0);

    r = exemple(); r.nmods = 2; OK(partageLigne(&r, l, sizeof(l)) == 0 && partageLien(l, lien, sizeof(lien)) == 0);
    partageTexte(l, NULL, t, sizeof(t)); OK(strstr(t, l) && strstr(t, "compte GitHub") && strstr(t, "public"));
    snprintf(f, sizeof(f), "%s/lignes.txt", racine); { FILE *d = fopen(f, "w"); fprintf(d, "%s\n", l); r = exemple(); partageLigne(&r, l, sizeof(l)); fprintf(d, "%s\n", l); fclose(d); }

    /* QR : chaque longueur se fabrique, et se relit si ZXing est là */
    { static char s[600]; unsigned char m[PARTAGE_QR * PARTAGE_QR];
      for(i = 1; i <= 520; i++) { s[i - 1] = 'a' + i % 26; s[i] = 0; OK(partageQr(s, m) >= 21); if(i % 13 == 0 || i == 1 || i == 520 || i == 230 || i == 231) relire(zx, s); }
      s[520] = 'x'; OK(partageQr(s, m) == 0);
      memset(s, 0, sizeof(s)); r = exemple(); partageLigne(&r, l, sizeof(l)); partageLien(l, lien, sizeof(lien)); relire(zx, lien); }

    /* banderole : seulement avec le réglage, un résultat jugeable, et pas deux fois le même */
    { char lu[PARTAGE_LIEN];
      snprintf(f, sizeof(f), "%s/instances", racine); mkdir(f, 0777); snprintf(f, sizeof(f), "%s/instances/B", racine); mkdir(f, 0777);
      r = exemple(); r.nmods = 1; r.avis = 0;
      OK(partagePreparer(racine, "B", &r) != 0 && !partagePret(racine, "B", lu, sizeof(lu)));
      OK(partageRegler(racine, 1) == 0 && !partagePret(racine, "B", lu, sizeof(lu)));
      r.minutes = 1; OK(partagePreparer(racine, "B", &r) != 0);
      r.minutes = 25; OK(partagePreparer(racine, "B", &r) == 0 && partagePret(racine, "B", lu, sizeof(lu)) == 1);
      OK(partageAvis(lu, 5, 1) == 0 && strstr(lu, "~av=5~reg=1~") && partageLien(lu, lien, sizeof(lien)) == 0 && partageAvis(f, 1, 1) != 0);
      partageClos(racine, "B"); OK(!partagePret(racine, "B", lu, sizeof(lu)));
      r.ips = 12; r.minutes = 80; OK(partagePreparer(racine, "B", &r) != 0 && !partagePret(racine, "B", lu, sizeof(lu)));
      r.plantage = 8; OK(partagePreparer(racine, "B", &r) == 0 && partagePret(racine, "B", lu, sizeof(lu)));
      r.emulateur = 1; OK(partageLigne(&r, l, sizeof(l)) == 0 && strstr(l, "~c=emu~"));
      OK(partagePreparer(racine, "../B", &r) != 0 && strchr(partage_banniere, '\n') == NULL);
      partageRegler(racine, 0); OK(!partagePret(racine, "B", lu, sizeof(lu))); }

    /* séance */
    { int ips, min;
      static char j[40000]; size_t n = 0;
      for(i = 0; i < 600; i++) n += sprintf(j + n, "gfx: image %s ms, x\n", i < 20 ? "470.8" : "25.0");
      partageSeance(j, &ips, &min); OK(ips == 40 && min == 23);
      partageSeance("rien", &ips, &min); OK(ips == 0 && min == 0); }

    /* modpack d'une instance */
    { PartageRef p; int modif;
      snprintf(f, sizeof(f), "%s/instances", racine); mkdir(f, 0777); snprintf(f, sizeof(f), "%s/instances/P", racine); mkdir(f, 0777);
      snprintf(f, sizeof(f), "%s/instances/P/.minecraft", racine); mkdir(f, 0777); snprintf(f, sizeof(f), "%s/instances/P/.minecraft/mods", racine); mkdir(f, 0777);
      snprintf(f, sizeof(f), "%s/instances/P/.minecraft/mods/a.jar", racine); fichier(f, "a");
      OK(partageLirePack(racine, "P", &p, &modif) != 0);
      OK(partageNoterPack(racine, "P", "1KVo5zza", "abcdEFGH") == 0 && partageLirePack(racine, "P", &p, &modif) == 0 && !modif && !strcmp(p.version, "abcdEFGH"));
      snprintf(f, sizeof(f), "%s/instances/P/.minecraft/mods/Perso de Steve.jar", racine); fichier(f, "b");
      OK(partageLirePack(racine, "P", &p, &modif) == 0 && modif);
      OK(partageNoterPack(racine, "../x", "1KVo5zza", "abcdEFGH") != 0 && partageNoterPack(racine, "P", "court", "abcdEFGH") != 0); }

    /* compat.json : abîmé, champs inconnus, entrées fausses */
    { static const char bon[] = "{\"format\":1,\"neuf\":{\"a\":[1]},\"maj\":\"2026-12-24\",\"e\":["
          "{\"t\":\"modpack\",\"id\":\"1KVo5zza\",\"v\":\"abcdEFGH\",\"mc\":\"1.21.1\",\"ch\":\"fabric\",\"src\":\"communaute\",\"niv\":3,\"n\":4,\"zz\":true,\"mot\":\"mesa\"},"
          "{\"t\":\"version\",\"mot\":\"autre\",\"id\":\"\",\"v\":\"\",\"mc\":\"1.20.1\",\"ch\":\"\",\"src\":\"emulateur\",\"niv\":2},"
          "{\"t\":\"mod\",\"id\":\"../../etc\",\"v\":\"\",\"mc\":\"1.21.1\",\"ch\":\"fabric\",\"src\":\"communaute\",\"niv\":3},"
          "{\"t\":\"mod\",\"id\":\"AAAAAAAA\",\"v\":\"\",\"mc\":\"1.21.1\",\"ch\":\"fabric\",\"src\":\"communaute\",\"niv\":9},"
          "{\"t\":\"mod\",\"id\":\"BBBBBBBB\",\"v\":\"\",\"mc\":\"1.21.1\",\"ch\":\"fabric\",\"src\":\"communaute\",\"niv\":0},"
          "{\"t\":\"mod\",\"id\":{},\"mc\":null}, 5, \"x\", [], {}]}";
      static const char *const mauvais[] = { "", "{", "[1,2]", "<html>404</html>", "{\"format\":2,\"e\":[]}", "{\"format\":1}", "{\"format\":1,\"e\":{}}", "{\"format\":1,\"e\":[{\"t\":" };
      char *grand;
      OK(partageCharger(racine, &b) != 0 && b.n == 0);
      OK(partageGarder(racine, bon) == 0 && partageCharger(racine, &b) == 0 && b.n == 2 && !strcmp(b.maj, "2026-12-24"));
      OK(b.e[0].moteur == PARTAGE_MOTEUR_MESA && b.e[1].moteur == PARTAGE_MOTEUR_INCONNU);
      { PartageBase x; OK(partageLire(strdup("{\"format\":1,\"e\":[{\"t\":\"version\",\"id\":\"\",\"v\":\"\",\"mc\":\"1.8.9\",\"ch\":\"\",\"src\":\"console\",\"niv\":4,\"mot\":\"atelier\"},"
            "{\"t\":\"version\",\"id\":\"\",\"v\":\"\",\"mc\":\"1.8.9\",\"ch\":\"\",\"src\":\"console\",\"niv\":4,\"mot\":[1]}]}"), &x) == 0 && x.n == 2 && x.e[0].moteur == PARTAGE_MOTEUR_ATELIER && !x.e[1].moteur); partageLiberer(&x); }
      for(i = 0; i < (int)(sizeof(mauvais) / sizeof(*mauvais)); i++) OK(partageGarder(racine, mauvais[i]) != 0);
      OK((grand = calloc(1, 4 << 20)) != NULL); memset(grand, '[', (4 << 20) - 1); OK(partageGarder(racine, grand) != 0); grand[100000] = 0; OK(partageGarder(racine, grand) != 0); free(grand);
      for(i = strlen(bon) - 1; i > 0; i--) { char *c = strndup(bon, i); PartageBase x; OK(partageLire(c, &x) != 0); }
      partageLiberer(&b); OK(partageCharger(racine, &b) == 0 && b.n == 2);      /* le bon est resté */

      OK(partageChercher(&b, SORTE_MODPACK, "1KVo5zza", "abcdEFGH", "1.21.1", "Fabric 0.16", o, vu) == COMPAT_COMMUNAUTE && vu[COMPAT_COMMUNAUTE] == 1 && o[COMPAT_COMMUNAUTE].niveau == 3);
      OK(partageChercher(&b, SORTE_MODPACK, "1KVo5zza", "ZZZZZZZZ", "1.21.1", "fabric", o, vu) == COMPAT_COMMUNAUTE && vu[COMPAT_COMMUNAUTE] == 2);
      OK(partageChercher(&b, SORTE_MODPACK, "1KVo5zza", "abcdEFGH", "1.20.1", "fabric", o, vu) == -1);
      OK(partageChercher(&b, SORTE_VERSION, "", "", "1.20.1", "", o, vu) == COMPAT_CONSOLE && vu[COMPAT_CONSOLE] && vu[COMPAT_EMULATEUR] && o[COMPAT_CONSOLE].niveau == 4 && !o[COMPAT_CONSOLE].joueur && !strcmp(compatNom(5), "Platine") && !strcmp(compatSourceNom(COMPAT_EMULATEUR), "on shadPS4"));
      OK(partageChercher(NULL, SORTE_VERSION, "", "", "1.8.9", "Forge 11.15", o, vu) == COMPAT_CONSOLE);
      partageLiberer(&b);

      reponse = NULL; OK(partageRecevoir(NULL, racine) != 0);
      reponse = "{\"format\":1,\"e\":[]}"; code_reponse = 404; OK(partageRecevoir(NULL, racine) != 0);
      code_reponse = 200; reponse = "abime"; OK(partageRecevoir(NULL, racine) != 0);
      OK(partageCharger(racine, &b) == 0 && b.n == 2); partageLiberer(&b);
      reponse = "{\"format\":1,\"e\":[]}"; OK(partageRecevoir(NULL, racine) == 0 && partageCharger(racine, &b) == 0 && b.n == 0); partageLiberer(&b); }

    /* ce que rassembler.pl produit se lit */
    if(agrege != NULL) {
        FILE *d = fopen(agrege, "rb"); char *c = calloc(1, PARTAGE_MAXI + 1); OK(d && c); i = fread(c, 1, PARTAGE_MAXI, d); fclose(d);
        OK(partageLire(c, &b) == 0 && b.n > 0);
        printf("compat.json agrégé : %d entrées lues\n", b.n);
        partageLiberer(&b);
    }
    printf("OK : %d vérifications%s\n", essais, *zx ? ", QR relus par ZXing" : " (ZXing absent : QR non relus)");
    return 0;
}
