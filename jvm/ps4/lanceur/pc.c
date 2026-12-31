/* Le coeur du launcher en ligne de commande, pour les essais sur PC. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include "coeur.h"
int ps4Seed(unsigned char *o, unsigned n) { FILE *f = fopen("/dev/urandom", "rb"); int ok = f && fread(o, 1, n, f) == n; if(f) fclose(f); return ok ? 0 : -1; }
static Ligne l[400];
static int montrer(int n) { int i; for(i = 0; i < n; i++) printf("%-24s %-28s %d %s\n", l[i].id, l[i].nom, l[i].extra, l[i].detail); return n < 0; }
/* COUPER=1 (essais) : annuler dès les premiers octets reçus, comme une coupure en route ; COUPER=ÉTAPE : en arrivant à cette étape. */
static void *couper(void *x) { const char *e = x; while(strcmp(e, "1") ? strcmp(avance.etape, e) : avance.octets == 0) usleep(100); avance.arret = 1; return NULL; }
int main(int c, char **a) {
    char b[600];
    int rc = 1;
    if(c < 3 || coeurInit(a[1]) != 0) return 2;
    if(getenv("PLACE")) placeEssai = atoll(getenv("PLACE"));      /* essais : disque presque plein */
    if(getenv("COUPURE")) coupureEssai = atoll(getenv("COUPURE"));      /* essais : réseau perdu en route */
    if(!strcmp(a[2], "versions")) rc = montrer(versionsMinecraft(l, 400));
    else if(!strcmp(a[2], "chargeurs")) rc = montrer(versionsChargeur(a[3], a[4], l, 400));
    else if(!strcmp(a[2], "instances")) rc = montrer(instances(l, 400));
    else if(!strcmp(a[2], "creer")) { rc = instanceCreer(a[3], a[4], c > 5 ? a[5] : NULL, c > 6 ? a[6] : NULL, b, sizeof(b)); printf("%s\n", b); }
    else if(!strcmp(a[2], "supprimer")) { rc = instanceSupprimer(a[3]); printf("rc %d %s\n", rc, avance.erreur); }
    else if(!strcmp(a[2], "preparer")) { time_t t = time(NULL); rc = instancePreparer(a[3], "Joueur", b, sizeof(b)); printf("rc %d, %ld s, %s %s\n", rc, (long)(time(NULL) - t), avance.etape, avance.erreur); if(rc == 0 && avance.premier) printf("premier lancement de Forge\n"); }
    else if(!strcmp(a[2], "chercher")) rc = montrer(modsChercher(a[3], a[4], *a[4] ? TRI_PERTINENCE : TRI_TELECHARGEMENTS, "", 0, l, 8));
    else if(!strcmp(a[2], "mod")) { rc = modInstaller(a[3], a[4]); printf("rc %d %s\n", rc, avance.erreur); }
    else if(!strcmp(a[2], "packs")) rc = montrer(packsChercher(a[3], *a[3] ? TRI_PERTINENCE : TRI_TELECHARGEMENTS, "", 0, l, 10));
    else if(!strcmp(a[2], "pack")) { pthread_t f; if(getenv("COUPER")) pthread_create(&f, NULL, couper, getenv("COUPER")); rc = packInstaller(a[3], a[4], b, sizeof(b)); printf("rc %d %s [%s]\n", rc, avance.erreur, rc ? "" : b); }
    else if(!strcmp(a[2], "basculer")) rc = modBasculer(a[3], a[4]);
    else if(!strcmp(a[2], "mods")) { modsIdentifier(a[3]); rc = montrer(modsPresents(a[3], l, 400)); }
    else if(!strcmp(a[2], "fiche")) {          /* fiche INSTANCE|- PROJET */
        static Fiche f; int i;
        if((rc = ficheChercher(strcmp(a[3], "-") ? a[3] : NULL, a[4], NULL, &f)) == 0) {
            printf("%s | %s | %ld tel. %ld abonnes | %s %s | %s | %s | %s | %s | %s\n", f.titre, f.auteur, f.telechargements, f.abonnes, f.creee, f.maj, f.categories, f.licence, f.cote, f.minecraft, f.chargeurs);
            printf("version %d %s %s %ld %s | installe %d %s | %d vues %s | %s\n", f.compatible, f.version, f.fichier, f.taille, f.date, f.installe, f.installeFichier, f.nvues, f.entete, f.alerte);
            for(i = 0; i < f.ndeps; i++) printf("dep %s %d\n", f.deps[i], f.depsInstalle[i]);
            puts(f.texte ? f.texte : "");
            ficheLiberer(&f);
        } else puts(avance.erreur);
    }
    else if(!strcmp(a[2], "contenu")) {        /* contenu INSTANCE SORTE chercher TEXTE | installer PROJET | liste | maj | toutmaj | maj1 F | basculer F | retirer F */
        int q = atoi(a[4]), n, i;
        if(!strcmp(a[5], "chercher")) rc = montrer(contenuChercher(a[3], q, a[6], *a[6] ? TRI_PERTINENCE : TRI_TELECHARGEMENTS, "", 0, l, 8));
        else if(!strcmp(a[5], "installer")) { rc = contenuInstaller(a[3], q, a[6]); printf("rc %d %s\n", rc, avance.erreur); }
        else if(!strcmp(a[5], "liste")) { contenuIdentifier(a[3], q); rc = montrer(contenuPresents(a[3], q, l, 400)); }
        else if(!strcmp(a[5], "maj")) {
            static MiseAJour m[100];
            n = contenuMisesAJour(a[3], q, m, 100); rc = n < 0;
            for(i = 0; i < n; i++) printf("maj %s | %s | %s -> %s | %ld\n", m[i].fichier, m[i].nom, m[i].ancienne, m[i].nouvelle, m[i].taille);
            printf("%d mise(s) a jour %s\n", n, avance.erreur);
        }
        else if(!strcmp(a[5], "toutmaj") || !strcmp(a[5], "maj1")) { pthread_t f; if(getenv("COUPER")) pthread_create(&f, NULL, couper, getenv("COUPER"));
            rc = contenuMettreAJour(a[3], q, c > 6 ? a[6] : NULL); printf("rc %d %s\n", rc, avance.erreur); rc = rc < 0; }
        else if(!strcmp(a[5], "basculer")) { rc = contenuBasculer(a[3], q, a[6]); printf("rc %d %s\n", rc, avance.erreur); }
        else if(!strcmp(a[5], "retirer")) { rc = contenuRetirer(a[3], q, a[6]); printf("rc %d %s\n", rc, avance.erreur); }
    }
    else if(!strcmp(a[2], "verifier")) {
        static Probleme p[200];
        int i, hors = 0, n = modsVerifier(a[3], p, 200, &hors);
        for(i = 0; i < n; i++) printf("%d %d %d %s | %s | %s | %s\n", p[i].gravite, p[i].sorte, p[i].reparable, p[i].fichier, p[i].cible, p[i].cibleFichier, p[i].texte);
        printf("%d probleme(s), hors ligne %d %s\n", n, hors, n < 0 ? avance.erreur : ""); rc = n < 0;
    }
    else if(!strcmp(a[2], "conseils")) { int i, n = modsConseilles(a[3], l, 8); for(i = 0; i < n; i++) printf("%s | %s\n", l[i].nom, l[i].detail); printf("%d conseil(s), vus %d\n", n, conseilsVus(a[3])); rc = n < 0; }
    else if(!strcmp(a[2], "reparer")) { rc = modsReparer(a[3]); printf("rc %d %s\n", rc, avance.erreur); rc = rc < 0; }
    else if(!strcmp(a[2], "shaders")) { int s = shadersChargeur(a[3]); printf("%d %d %s\n", contenuPermis(a[3], CONTENU_SHADERS), s, shadersAvis(s)); rc = 0; }
    return rc;
}
