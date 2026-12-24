/* Le coeur du launcher en ligne de commande, pour les essais sur PC. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "coeur.h"
int ps4Seed(unsigned char *o, unsigned n) { FILE *f = fopen("/dev/urandom", "rb"); int ok = f && fread(o, 1, n, f) == n; if(f) fclose(f); return ok ? 0 : -1; }
static Ligne l[400];
static int montrer(int n) { int i; for(i = 0; i < n; i++) printf("%-24s %-28s %d %s\n", l[i].id, l[i].nom, l[i].extra, l[i].detail); return n < 0; }
int main(int c, char **a) {
    char b[600];
    int rc = 1;
    if(c < 3 || coeurInit(a[1]) != 0) return 2;
    if(!strcmp(a[2], "versions")) rc = montrer(versionsMinecraft(l, 400));
    else if(!strcmp(a[2], "chargeurs")) rc = montrer(versionsChargeur(a[3], a[4], l, 400));
    else if(!strcmp(a[2], "instances")) rc = montrer(instances(l, 400));
    else if(!strcmp(a[2], "creer")) { rc = instanceCreer(a[3], a[4], c > 5 ? a[5] : NULL, c > 6 ? a[6] : NULL, b, sizeof(b)); printf("%s\n", b); }
    else if(!strcmp(a[2], "supprimer")) { rc = instanceSupprimer(a[3]); printf("rc %d %s\n", rc, avance.erreur); }
    else if(!strcmp(a[2], "preparer")) { time_t t = time(NULL); rc = instancePreparer(a[3], "Joueur", b, sizeof(b)); printf("rc %d, %ld s, %s %s\n", rc, (long)(time(NULL) - t), avance.etape, avance.erreur); }
    else if(!strcmp(a[2], "chercher")) rc = montrer(modsChercher(a[3], a[4], *a[4] ? TRI_PERTINENCE : TRI_TELECHARGEMENTS, "", 0, l, 8));
    else if(!strcmp(a[2], "mod")) { rc = modInstaller(a[3], a[4]); printf("rc %d %s\n", rc, avance.erreur); }
    else if(!strcmp(a[2], "packs")) rc = montrer(packsChercher(a[3], *a[3] ? TRI_PERTINENCE : TRI_TELECHARGEMENTS, "", 0, l, 10));
    else if(!strcmp(a[2], "pack")) { rc = packInstaller(a[3], a[4], b, sizeof(b)); printf("rc %d %s [%s]\n", rc, avance.erreur, rc ? "" : b); }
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
    return rc;
}
