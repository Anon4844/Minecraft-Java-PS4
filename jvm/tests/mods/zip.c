/* Essais sur les .mrpack (coeur.c) : zip ARCHIVE DOSSIER. Cherche la liste, puis écrit chaque entrée sous DOSSIER. */
#include "coeur.c"
int ps4Seed(unsigned char *o, unsigned n) { FILE *f = fopen("/dev/urandom", "rb"); int r = f != NULL && fread(o, 1, n, f) == n ? 0 : -1; if(f != NULL) fclose(f); return r; }
/* zip taille URL SHA1 TAILLE_ANNONCEE FICHIER : un fichier de modpack, comme packInstaller le demande. */
/* zip sommes RACINE INSTALLATEUR : le contrôle de slim et extra avant ForgeWrapper. */
static int annonce(char **a) {
    tache(a[0], a[3], a[1], atol(a[2]));
    taches[ntaches - 1].borne = 1;
    printf("rc %d\n", lancerTaches("Mods du modpack"));
    return 0;
}
int main(int c, char **a) {
    char nom[400], f[900], *x = NULL;
    long n;
    int r;
    Zip z;
    if(c == 4 && strcmp(a[1], "sommes") == 0) { snprintf(racine, sizeof(racine), "%s", a[2]); forgeSommes(a[3]); return 0; }
    if(c == 6 && strcmp(a[1], "taille") == 0) return annonce(a + 2);
    if(c < 3 || zipOuvrir(&z, a[1]) != 0) return 2;
    while((r = zipSuivante(&z, nom, sizeof(nom), &x, &n, "modrinth.index.json")) > 0 && x == NULL) ;
    printf("liste %d %s\n", r, x ? x : "absente");
    free(x); zipFermer(&z); zipOuvrir(&z, a[1]);
    for(;;) {
        Zip ici = z;
        if((r = zipSuivante(&z, nom, sizeof(nom), &x, &n, "")) <= 0) break;
        snprintf(f, sizeof(f), "%s/%s", a[2], nom);
        if((r = zipExtraire(&ici, f)) != 0) break;
        printf("%s %ld\n", nom, tailleDe(f));
    }
    printf("fin %d\n", r);
    return 0;
}
