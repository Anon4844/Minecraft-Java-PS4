/* Liaison GitHub, hors réseau : un faux GitHub répond aux demandes. */
#include <stdarg.h>
#include <stdio.h>
#define GITHUB_CLIENT "Iv1.essai"
#define GITHUB_ATTENDRE(s) (void)(s)
#include "../../ps4/lanceur/github.c"
struct Connexion { char entete[JETON + 40], hote[80]; int (*permis)(const char *); };
char https_erreur[320];
static int fautes, tours, mode, vieux, publies, rafraichis; static char recu[2000], brut[2000];
int httpsCode(Connexion *c) { (void)c; return 0; }
int httpsDemander(Connexion *c, const char *u, const char *t, const char *b, Recevoir f, void *q) { (void)c; (void)u; (void)t; (void)b; (void)f; (void)q; return -1; }
#define V(x) do { if(!(x)) { printf("FAUTE ligne %d : %s\n", __LINE__, #x); fautes++; } } while(0)
Connexion *httpsOuvrir(void) { return mode == 9 ? NULL : calloc(1, sizeof(Connexion)); }
void httpsFermer(Connexion *c) { free(c); }
void httpsFiltre(Connexion *c, int (*p)(const char *)) { c->permis = p; }
int httpsEntete(Connexion *c, const char *h, const char *l) { snprintf(c->hote, sizeof(c->hote), "%s", h); snprintf(c->entete, sizeof(c->entete), "%s", l ? l : ""); return 0; }
char *httpsTexte(Connexion *c, const char *u, int *code) { V(c->permis(u)); V(!strcmp(u, "https://api.github.com/user")); V(!strcmp(c->entete, "Authorization: Bearer ghu_un")); *code = 200; return strdup(mode == 6 ? "{\"login\":\"mau vais\\n\"}" : "{\"login\":\"Joueur-1\",\"id\":5}"); }
char *httpsPoster(Connexion *c, const char *u, const char *type, const char *corps, int *code) {
    V(c->permis(u)); *code = 200;
    if(strstr(u, "/device/code")) { V(!strcmp(corps, "client_id=Iv1.essai")); if(mode == 1) { *code = 404; return strdup("{\"error\":\"Not Found\"}"); }
        return strdup(mode == 2 ? "{\"device_code\":\"d1\",\"user_code\":\"AB-12\",\"verification_uri\":\"https://mechant.example/\",\"expires_in\":900,\"interval\":5}" : "{\"device_code\":\"d1\",\"user_code\":\"WDJB-MJHT\",\"verification_uri\":\"https://github.com/login/device\",\"expires_in\":900,\"interval\":5}"); }
    if(strstr(u, "access_token")) {
        V(!strcmp(type, FORMULAIRE)); V(!c->entete[0]);
        if(strstr(corps, "refresh_token")) { rafraichis++; V(strstr(corps, "ghr_un") != NULL); return strdup(mode == 5 ? "{\"error\":\"bad_refresh_token\"}" : "{\"access_token\":\"ghu_deux\",\"refresh_token\":\"ghr_deux\"}"); }
        V(strstr(corps, "device_code=d1&") != NULL);
        { Github g; githubLire(&g); V(g.etat == GITHUB_CODE && !strcmp(g.code, "WDJB-MJHT") && g.reste > 800); }
        if(mode == 3) return strdup("{\"error\":\"access_denied\"}");
        if(mode == 4) { githubAnnuler(); return strdup("{\"error\":\"authorization_pending\"}"); }
        if(++tours < 3) return strdup(tours == 1 ? "{\"error\":\"authorization_pending\"}" : "{\"error\":\"slow_down\",\"interval\":10}");
        return strdup("{\"access_token\":\"ghu_un\",\"refresh_token\":\"ghr_un\",\"expires_in\":28800}");
    }
    V(!strcmp(u, DEPOT)); V(!strcmp(c->hote, "api.github.com")); snprintf(recu, sizeof(recu), "%s", c->entete); snprintf(brut, sizeof(brut), "%s", corps);
    if(vieux && !strcmp(c->entete, "Authorization: Bearer ghu_un")) { *code = 401; return strdup("{\"message\":\"Bad credentials\"}"); }
    if(mode == 7) { *code = 403; return strdup("{}"); }
    if(mode == 8) { *code = 410; return strdup("{}"); }
    publies++; *code = 201; return strdup("{\"number\":12}");
}
#define LIGNE "v=2~l=01.03~mc=1.21.1~ch=fabric~c=ps4~ips=34~min=25~pl=0~av=0~reg=0~hors=0~modif=0~mot=1~plg=0~gs=0~pack=AAAAAAAA.BBBBBBBB"
int main(int n, char **a) {
    Github g; struct stat s; char f[400]; FILE *h; const char *w = a[1]; (void)n;
    githubInit(w); githubLire(&g); V(!g.relie && githubDisponible() && !githubActif()); V(githubEnvoyer(LIGNE) == -2 && publies == 0); V(githubRegler(1, 1) == -1);
    for(mode = 1; mode <= 4; mode++) { tours = 0; V(githubConnecter() == -1); githubLire(&g); V(!g.relie && g.etat == (mode == 4 ? GITHUB_AUCUN : GITHUB_ECHEC)); }
    mode = 6; tours = 0; V(githubConnecter() == -1);
    mode = 9; V(githubConnecter() == -1);
    mode = 0; tours = 0; V(githubConnecter() == 0); githubLire(&g); V(g.relie && g.automatique && !g.silencieux && !strcmp(g.nom, "Joueur-1") && !g.code[0]);
    snprintf(f, sizeof(f), "%s/github", w); V(stat(f, &s) == 0 && (s.st_mode & 0777) == 0600);
    V(githubEnvoyer(LIGNE) == 0 && publies == 1 && !strcmp(recu, "Authorization: Bearer ghu_un"));
    snprintf(f, sizeof(f), "%s/corps.json", w); if((h = fopen(f, "w"))) { fputs(brut, h); fclose(h); }
    V(githubEnvoyer("v=2~\"},{") == -2 && publies == 1);        /* rien de libre ne passe */
    V(githubRegler(1, 1) == 0); githubInit(w); githubLire(&g); V(g.relie && g.silencieux && g.automatique && g.envoyes == 1 && strlen(g.dernier) == 10);
    vieux = 1; mode = 5; V(githubEnvoyer(LIGNE) == -2); githubLire(&g); V(g.echec && rafraichis == 1);
    mode = 0; V(githubEnvoyer(LIGNE) == 0 && !strcmp(recu, "Authorization: Bearer ghu_deux")); githubInit(w); V(githubEnvoyer(LIGNE) == 0 && rafraichis == 2); githubLire(&g); V(!g.echec && g.envoyes == 3);
    mode = 7; V(githubEnvoyer(LIGNE) == -1); githubLire(&g); V(!g.echec); mode = 8; V(githubEnvoyer(LIGNE) == -2);
    mode = 0; V(githubRegler(0, 0) == 0 && !githubActif() && githubEnvoyer(LIGNE) == -2);
    githubOublier(); snprintf(f, sizeof(f), "%s/github", w); V(access(f, F_OK) != 0); githubInit(w); githubLire(&g); V(!g.relie);
    printf("github : %d faute(s)\n", fautes); return fautes != 0;
}
