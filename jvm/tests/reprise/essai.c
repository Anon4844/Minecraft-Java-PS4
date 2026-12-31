/* Reprise des téléchargements : coeur.c face à un faux serveur qui coupe, ignore la demande de suite, ou ment. */
#include "../../ps4/lanceur/coeur.c"
struct Connexion { long depuis; int code; };
char https_erreur[320]; static Connexion la; static char donnees[400000]; static int mode, demandes; static long envoyes;
Connexion *httpsOuvrir(void) { return &la; } void httpsFermer(Connexion *c) { } int httpsInit(void) { return 0; } void httpsFiltre(Connexion *c, int (*p)(const char *)) { }
void httpsDepuis(Connexion *c, long o) { c->depuis = o; } int httpsCode(Connexion *c) { return c->code; }
int httpsEntete(Connexion *c, const char *h, const char *l) { return 0; } char *httpsPoster(Connexion *c, const char *u, const char *t, const char *b, int *code) { *code = -1; return NULL; }
char *httpsTexte(Connexion *c, const char *u, int *code) { return NULL; }
int httpsDemander(Connexion *c, const char *url, const char *type, const char *corps, Recevoir f, void *qui) {
    long i = c->depuis, fin = sizeof(donnees), n, donnes = 0; c->depuis = 0; demandes++;
    c->code = i > 0 ? 206 : 200;
    if(mode == 2 && i > 0) { c->code = 200; i = 0; }                /* ne connaît pas la reprise */
    if(mode == 3) { c->code = 503; f(qui, "panne", 5); return 503; }
    if(mode == 4 && i > 0) { c->code = 416; return 416; }
    for(; i < fin; i += n) {
        n = fin - i < 7000 ? fin - i : 7000;
        if((mode == 1 && donnes >= 100000) || (mode == 5 && donnes >= 100000) || (mode == 2 && demandes == 1 && donnes >= 100000) || (mode == 4 && demandes == 1 && donnes >= 100000)) return -1;
        if(mode == 6 && donnes >= 100000) { avance.arret = 1; }
        if(f(qui, donnees + i, n) != 0) return -2;
        donnes += n; envoyes += n;
    }
    return c->code;
}
static int nfautes; static void voir(const char *nom, int bon) { printf("%s %s (%d demandes, %ld octets)\n", bon ? "ok   " : "FAUTE", nom, demandes, envoyes); nfautes += !bon; }
static int pareil(const char *f) { char *t = lire(f); int r = t && tailleDe(f) == sizeof(donnees) && !memcmp(t, donnees, sizeof(donnees)); free(t); return r; }
int main(int c, char **a) {
    char f[300], p[320], sha[41]; unsigned char h[20]; Sha1 s; size_t i; Tache t; int rc;
    for(i = 0; i < sizeof(donnees); i++) donnees[i] = rand();
    sha1Debut(&s); sha1Ajouter(&s, donnees, sizeof(donnees)); sha1Fin(&s, h); enHexa(h, sha);
    snprintf(f, sizeof(f), "%s/x/fichier", a[1]); snprintf(p, sizeof(p), "%s.tmp", f);
    t.url = "https://a/b"; t.vers = f; t.taille = sizeof(donnees); strcpy(t.sha1, sha);
#define NEUF(m) mode = m, demandes = 0, envoyes = 0, memset(&avance, 0, sizeof(avance)), unlink(f), unlink(p)
    NEUF(0); rc = telecharger(&la, &t); voir("simple", rc == 0 && pareil(f) && avance.octets == sizeof(donnees));
    NEUF(1); rc = telecharger(&la, &t); voir("coupé tous les 100 Ko : repris sans rien redemander", rc == 0 && pareil(f) && demandes == 4 && envoyes == sizeof(donnees) && avance.octets == sizeof(donnees));
    NEUF(2); rc = telecharger(&la, &t); voir("serveur sans reprise : tout, une fois", rc == 0 && pareil(f) && demandes == 2 && avance.octets == sizeof(donnees));
    NEUF(4); rc = telecharger(&la, &t); voir("suite refusée (416) : repart de zéro", rc == 0 && pareil(f) && demandes == 3);
    NEUF(6); rc = telecharger(&la, &t); voir("annulé : le morceau reste", rc != 0 && tailleDe(p) > 90000 && tailleDe(f) < 0);
    mode = 0; envoyes = 0; memset(&avance, 0, sizeof(avance)); rc = telecharger(&la, &t); voir("relancé plus tard : la fin seulement", rc == 0 && pareil(f) && envoyes < 310000);
    NEUF(0); { FILE *o = fopen(p, "wb"); fwrite(donnees + 1, 1, 50000, o); fclose(o); } rc = telecharger(&la, &t); voir("morceau abîmé : refait en entier", rc == 0 && pareil(f) && demandes == 2);
    NEUF(3); { FILE *o = fopen(p, "wb"); fwrite(donnees, 1, 50000, o); fclose(o); } rc = telecharger(&la, &t); voir("panne du serveur : morceau intact", rc != 0 && tailleDe(p) == 50000 && avance.octets == 0);
    NEUF(0); { FILE *o = fopen(p, "wb"); fwrite(donnees, 1, sizeof(donnees), o); fclose(o); } rc = telecharger(&la, &t); voir("coupé au tout dernier moment", rc == 0 && pareil(f) && demandes == 0);
    t.sha1[0] = 0; NEUF(5); rc = telecharger(&la, &t); voir("sans somme de contrôle : jamais de collage", rc != 0 && tailleDe(p) < 0);
    printf("%d faute(s)\n", nfautes); return nfautes != 0;
}
