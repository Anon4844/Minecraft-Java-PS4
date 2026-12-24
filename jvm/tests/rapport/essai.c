/* Essais PC du rapport de plantage et du code QR, sans réseau : https est remplacé ici par un faux mclo.gs. */
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "https.h"
#include "qr.h"
#include "rapport.h"

/* ---- faux https ---- */
char https_erreur[320];
static char envoye[4 << 20];
static const char *reponse = "{\"success\":true,\"id\":\"AbC1234\",\"url\":\"https:\\/\\/mclo.gs\\/AbC1234\"}";
static int code_rendu = 200, appels;
int httpsInit(void) { return 0; }
Connexion *httpsOuvrir(void) { return malloc(1); }
void httpsFermer(Connexion *c) { free(c); }
void httpsFiltre(Connexion *c, int (*permis)(const char *url)) { (void)c; assert(permis == rapportPermis); }
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui) {
    (void)c; appels++;
    assert(rapportPermis(url) && !strcmp(type, "application/x-www-form-urlencoded") && !strncmp(corps, "content=", 8));
    snprintf(envoye, sizeof(envoye), "%s", corps);
    f(qui, reponse, strlen(reponse));
    return code_rendu;
}

static int fautes;
#define VERIFIE(c, ...) do { if(!(c)) { fautes++; printf("FAUTE ligne %d : ", __LINE__); printf(__VA_ARGS__); puts(""); } } while(0)

/* secret : ce qui ne doit plus y être ; garde : ce qui doit rester. */
static void essai(const char *texte, const char *secret, const char *garde) {
    static const char *const noms[] = { "Jean Test", "ab" };
    char *o = rapportNettoyer(texte, noms, 2);
    assert(o != NULL);
    if(secret) VERIFIE(!strstr(o, secret), "[%s] reste dans [%s]", secret, o);
    if(garde) VERIFIE(strstr(o, garde) != NULL, "[%s] perdu dans [%s]", garde, o);
    free(o);
}
static void nettoyage(void) {
    essai("connexion de 10.1.2.3:2222 ok", "10.1.2", ":2222 ok");
    essai("atelier: adresse 10.0.0.7\n", "10.0.0.7", "atelier: adresse <ip>");
    essai("ip=8.8.8.8.", "8.8.8.8", NULL);
    essai("local 127.0.0.1", NULL, "127.0.0.1");
    essai("v6 fe80::1c2b:3aff:fe4d:5e6f%eth0", "fe80", "%eth0");
    essai("v6 2001:0db8:85a3:0000:0000:8a2e:0370:7334 fin", "2001:0db8", " fin");
    essai("mac aa:bb:cc:dd:ee:ff", "aa:bb", NULL);
    essai("[10:32:20] [main/INFO]: Forge 14.23.5.2860", NULL, "[10:32:20] [main/INFO]: Forge 14.23.5.2860");
    essai("Java version: 17.0.21.1, jdk-17.0.21.1", NULL, "17.0.21.1, jdk-17.0.21.1");
    essai("jei_1.8.9-2.28.18.187.jar", NULL, "2.28.18.187.jar");
    essai("at java.util.Foo::add(Foo.java:12) Object@1b6d3586", NULL, "Foo::add(Foo.java:12) Object@1b6d3586");
    essai("écrire à jean.dupont+mc@exemple-mail.fr. Merci", "jean.dupont", ". Merci");
    essai("--accessToken SECRET123 --version 1.8.9", "SECRET123", "--version 1.8.9");
    essai("--accessToken\nSECRET123\n--version\n", "SECRET123", "--version");
    essai("--username\nMonPseudo\n--uuid\n0123456789abcdef0123456789abcdef\nMonPseudo tombe", "MonPseudo", "tombe");
    essai("--uuid=0123456789abcdef0123456789abcdef", "0123456789abcdef", NULL);
    essai("{\"accessToken\":\"abc.def-ghi\",\"x\":1}", "abc.def", "\"x\":1");
    essai("Authorization: Bearer zzTOKENzz\n", "zzTOKEN", NULL);
    essai("header Bearer zzTOKENzz", "zzTOKEN", "header Bearer");
    essai("jwt eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiIxIn0.sig_-x fin", "eyJ", " fin");
    essai("(Session ID is token:0:1234abcd)", "1234abcd", ")");
    essai("refresh_token=M.R3_BAY.abc!def&code=1", "M.R3_BAY", "&code=1");
    essai("Unexpected token at line 3", NULL, "Unexpected token at line 3");
    essai("UUID 069a79f4-44e9-4726-a5be-fca90e38aaf5.", "069a79f4", "UUID <uuid>.");
    essai("sha1 2aae6c35c94fcfb415dbe95f408b9ce91ee846ed", NULL, "2aae6c35c94fcfb415dbe95f408b9ce91ee846ed");
    essai("Setting user: Herobrine_42\nHerobrine_42 joined", "Herobrine", "joined");
    essai("Bob_le_bo[/127.0.0.1:0] logged in\nsauvegarde de Bob_le_bo", "Bob_le_bo", "logged in");
    essai("Autre_Joueur joined the game", "Autre_Joueur", "joined the game");
    essai("[Client thread/INFO]: [CHAT] mon numero est 0600", "0600", "[CHAT]");
    essai("[Server thread/INFO]: <Truc> salut secret", "salut", "[Server thread/INFO]: <");
    essai("Connecting to mc.maison-famille.org, 25565", "maison", "Connecting to");
    essai("manette de jean test : ok, ab. able cab", "jean test", "able cab");
    essai("manette de ab. fin", " ab.", "fin");
    essai("profil /user/home/1a2b3c4d/save", "1a2b3c4d", "/save");
    essai("GameProfile@7[id=069a79f444e94726a5befca90e38aaf5,name=Zed_Zed]\nZed_Zed", "Zed_Zed", NULL);
}

/* ---- composer, enregistrer, clé, envoyer ---- */
static void poser(const char *f, const char *t) {
    char d[600], *p;
    FILE *o;
    snprintf(d, sizeof(d), "%s", f);
    for(p = d + 1; (p = strchr(p, '/')) != NULL; p++) { *p = 0; mkdir(d, 0777); *p = '/'; }
    o = fopen(f, "wb"); assert(o); fputs(t, o); fclose(o);
}
static char *lire(const char *f) {
    static char t[2 << 20];
    FILE *o = fopen(f, "rb"); size_t n = o ? fread(t, 1, sizeof(t) - 1, o) : 0;
    if(o) fclose(o);
    t[n] = 0;
    return t;
}
static void complet(const char *d) {
    char f[600], racine[300], jeu[500], *t, *g;
    Rapport r = { 0 };
    volatile int arret = 1;
    size_t i, n;
    snprintf(racine, sizeof(racine), "%s/mcps4", d); snprintf(jeu, sizeof(jeu), "%s/launcher/instances/Ma Partie/.minecraft", racine);
#define P(nom, ...) (snprintf(f, sizeof(f), nom, __VA_ARGS__), f)
    poser(P("%s/launcher/lancement.args", racine), "");
    { static char a[900]; snprintf(a, sizeof(a), "-Dps4.java=8\n-Duser.dir=%s\nMain\n--username\nPetitNom\n--accessToken\n0\n", jeu); poser(f, a); }
    poser(P("%s/launcher/instances/Ma Partie/mmc-pack.json", racine), "{\"components\":[{\"uid\":\"net.minecraft\",\"version\":\"1.8.9\"},{\"uid\":\"net.minecraftforge\",\"version\":\"11.15.1.2318\"}]}");
    poser(P("%s/mods/b.jar", jeu), "x"); poser(P("%s/mods/A.jar.disabled", jeu), "x"); poser(P("%s/mods/notes.txt", jeu), "x");
    poser(P("%s/crash-reports/crash-1.txt", jeu), "---- Minecraft Crash Report ----\njava.lang.OutOfMemoryError: Java heap space\nPetitNom 192.168.0.9\n");
    /* un journal de 3 Mo : seule la fin doit rester ; le précédent est celui du launcher */
    { FILE *o = fopen(P("%s/journal.1.txt", racine), "wb"); assert(o); fputs("atelier: java x\nDEBUT_DU_JOURNAL\n", o);
      for(i = 0; i < 60000; i++) fprintf(o, "ligne %zu de remplissage pour PetitNom depuis 10.1.2.3\n", i);
      fputs("FIN_DU_JOURNAL\n", o); fclose(o); }
    poser(P("%s/journal.txt", racine), "atelier: demarrage\nRIEN_A_VOIR\n");
    poser(P("%s/logs/latest.log", jeu), "[10:00:00] [main/INFO]: Setting user: PetitNom\nLIGNE_DE_LOG\n");
    t = rapportComposer(racine, NULL, &r, NULL);
    assert(t);
    VERIFIE(r.cause == CAUSE_MEMOIRE && r.plantage && !strcmp(r.instance, "Ma Partie"), "cause %d plantage %d instance %s", r.cause, r.plantage, r.instance);
    VERIFIE(strlen(t) < RAPPORT_MAXI, "trop long %zu", strlen(t));
    for(n = 0, i = 0; t[i]; i++) n += t[i] == '\n';
    VERIFIE(n < 25000, "trop de lignes %zu", n);
    VERIFIE(!strstr(t, "PetitNom") && !strstr(t, "10.1.2") && !strstr(t, "10.1.2.3"), "nettoyage");
    VERIFIE(strstr(t, "Minecraft : 1.8.9") && strstr(t, "Forge : 11.15.1.2318") && strstr(t, "Java : 8") && strstr(t, "Mods (2)") && strstr(t, "A.jar.disabled"), "en-tête");
    VERIFIE(strstr(t, "Crash Report") && strstr(t, "FIN_DU_JOURNAL") && strstr(t, "LIGNE_DE_LOG") && !strstr(t, "DEBUT_DU_JOURNAL") && !strstr(t, "RIEN_A_VOIR"), "parties");
    VERIFIE(rapportEnregistrer(racine, t, &r) == 0 && !strcmp(lire(r.fichier), t), "enregistrer %s", r.erreur);
    for(i = 0; i < 14; i++) { poser(P("%s/rapports/rapport-2000010%02zu.txt", racine, i), "x"); }
    VERIFIE(rapportEnregistrer(racine, t, &r) == 0 && access(P("%s/rapports/rapport-200001000.txt", racine), 0) != 0 && access(r.fichier, 0) == 0, "élagage");

    VERIFIE(rapportUsbPresente() == -1 && rapportCopierUsb(t, &r) == -1 && *r.erreur, "clé absente");
    mkdir(P("%s/usb3", d), 0777);
    VERIFIE(rapportUsbPresente() == 3 && rapportCopierUsb(t, &r) == 0 && !strcmp(lire(r.usb), t), "clé %s", r.erreur);

    VERIFIE(rapportEnvoyer("essai a=b&c d\n10.1.2.3", &r, NULL) == 0 && !strcmp(r.lien, "https://mclo.gs/AbC1234"), "envoi %s", r.erreur);
    VERIFIE(!strcmp(envoye, "content=essai%20a%3Db%26c%20d%0A%3Cip%3E"), "corps %s", envoye);
    n = appels;
    VERIFIE(rapportEnvoyer("essai", &r, &arret) == -1 && appels == (int)n, "abandon avant envoi");
    reponse = "{\"success\":false,\"error\":\"non\"}"; code_rendu = 400;
    VERIFIE(rapportEnvoyer("essai", &r, NULL) == -1 && strstr(r.erreur, "non") && !*r.lien, "refus %s", r.erreur);
    reponse = "{\"url\":\"https://ailleurs.example/x\"}"; code_rendu = 200;
    VERIFIE(rapportEnvoyer("essai", &r, NULL) == -1, "lien étranger accepté");
    reponse = "<html>"; VERIFIE(rapportEnvoyer("essai", &r, NULL) == -1, "réponse illisible");
    VERIFIE(rapportPermis("https://api.mclo.gs/1/log") && !rapportPermis("https://api.mclo.gs.example/1") && !rapportPermis("http://api.mclo.gs/1"), "filtre");
    VERIFIE((g = rapportComposer(racine, NULL, &r, &arret)) == NULL, "abandon");
    free(t);
    /* rien du tout : un rapport quand même */
    t = rapportComposer(P("%s/vide", d), NULL, &r, NULL);
    VERIFIE(t && r.cause == CAUSE_INCONNUE && !r.plantage, "dossier vide");
    free(t);
    {   static const struct { const char *ligne; int cause; } c[] = {
            { "cpw.mods.fml.common.DuplicateModsFoundException", CAUSE_DOUBLON }, { "Mod 'A' requires any version of b, which is missing!", CAUSE_MANQUANT },
            { "net.minecraftforge.fml.common.MissingModsException: x", CAUSE_MANQUANT }, { "java.lang.UnsupportedClassVersionError: y", CAUSE_JAVA },
            { "java.io.IOException: Too many open files", CAUSE_FICHIERS }, { "atelier: shaders refuses, on repart avec Mesa", CAUSE_SHADER },
            { "PLANTAGE : signal 11", CAUSE_PROGRAMME }, { "tout va bien", CAUSE_INCONNUE } };
        for(i = 0; i < sizeof(c) / sizeof(*c); i++) {
            static char j[300];
            snprintf(j, sizeof(j), "atelier: java x\n%s\n", c[i].ligne); poser(P("%s/c/journal.txt", d), j);
            t = rapportComposer(P("%s/c", d), NULL, &r, NULL);
            VERIFIE(t && r.cause == c[i].cause, "cause de « %s » : %d", c[i].ligne, r.cause);
            free(t);
        }
    }
}

void __lsan_disable(void); void __lsan_enable(void);      /* ce que ZXing garde ne nous regarde pas */
/* ---- QR : relu par ZXing s'il est sur la machine ---- */
static void qr(const char *zxing) {
    static unsigned char m[QR_MAX * QR_MAX], image[400 * 400];
    char texte[80];
    void *z = zxing && *zxing ? dlopen(zxing, RTLD_NOW) : NULL;
    int n, c, x, y, lus = 0;
    void *(*vue)(const unsigned char *, int, int, int, int, int), *(*lire_)(void *, void *), *(*options)(void);
    int (*nombre)(void *);
    const void *(*un)(void *, int);
    char *(*texteDe)(const void *);
    VERIFIE(qrFaire("https://mclo.gs/AbC1234", m) == 25, "côté d'un lien");
    VERIFIE(qrFaire("123456789012345678901234567890123456789012345678901234567890123", m) == 0, "trop long");
    if(z == NULL) { puts("QR : ZXing absent, lecture non vérifiée"); return; }
    *(void **)&vue = dlsym(z, "ZXing_ImageView_new"); *(void **)&lire_ = dlsym(z, "ZXing_ReadBarcodes"); *(void **)&options = dlsym(z, "ZXing_ReaderOptions_new");
    *(void **)&nombre = dlsym(z, "ZXing_Barcodes_size"); *(void **)&un = dlsym(z, "ZXing_Barcodes_at"); *(void **)&texteDe = dlsym(z, "ZXing_Barcode_text");
    assert(vue && lire_ && options && nombre && un && texteDe);
    for(n = 1; n <= 62; n++) {                  /* toutes les longueurs, donc les quatre versions */
        void *r;
        for(x = 0; x < n; x++) texte[x] = "https://mclo.gs/aZ09-_?=&."[(x * 7 + n) % 26];
        texte[n] = 0;
        c = qrFaire(texte, m);
        assert(c);
        memset(image, 255, sizeof(image));
        for(y = 0; y < c * 8; y++) for(x = 0; x < c * 8; x++) if(m[(y / 8) * c + x / 8]) image[(y + 32) * 400 + x + 32] = 0;
        r = lire_(vue(image, 400, 400, 0x01000000, 400, 1), options());
        if(r && nombre(r) == 1 && !strcmp(texteDe(un(r, 0)), texte)) lus++;
        else VERIFIE(0, "QR illisible, %d octets", n);
    }
    printf("QR : %d/62 relus par ZXing\n", lus);
}
int main(int argc, char **argv) {
    assert(argc > 1);
    nettoyage();
    complet(argv[1]);
    __lsan_disable(); qr(argc > 2 ? argv[2] : NULL); __lsan_enable();
    printf("rapport : %d faute(s)\n", fautes);
    return fautes != 0;
}
