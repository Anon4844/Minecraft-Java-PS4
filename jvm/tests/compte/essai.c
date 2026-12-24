/* Connexion Microsoft face à de faux serveurs : le bon parcours, chaque refus, et ce qui part sur le réseau. */
#define COMPTE_CLIENT "00000000-1111-2222-3333-444444444444"
#define COMPTE_ATTENDRE(s) (void)0
#include "../../ps4/lanceur/compte.c"
struct Connexion { int (*p)(const char *); char entete[JETON + 60], hote[80]; };
char https_erreur[320]; static int scene, tours, renouvele, profils; static char vu[60000];
Connexion *httpsOuvrir(void) { return calloc(1, sizeof(Connexion)); } void httpsFermer(Connexion *c) { free(c); } int httpsInit(void) { return 0; }
void httpsFiltre(Connexion *c, int (*p)(const char *)) { c->p = p; }
int httpsEntete(Connexion *c, const char *h, const char *l) { snprintf(c->entete, sizeof(c->entete), "%s", l ? l : ""); snprintf(c->hote, 80, "%s", h ? h : ""); return 0; }
static char *rep(int *code, int n, const char *t) { *code = n; return t ? strdup(t) : NULL; }
char *httpsPoster(Connexion *c, const char *u, const char *type, const char *corps, int *code) {
    if(!c->p(u)) { printf("FAUTE adresse %s\n", u); return rep(code, -1, NULL); }
    snprintf(vu + strlen(vu), sizeof(vu) - strlen(vu), "%s|%s\n", u, corps);
    if(strstr(u, "devicecode")) return scene == 1 ? rep(code, -1, NULL) : scene == 2 ? rep(code, 400, "{\"error\":\"unauthorized_client\"}") : rep(code, 200, "{\"user_code\":\"ABCD1234\",\"device_code\":\"D-x*!1/2\",\"verification_uri\":\"https://www.microsoft.com/link\",\"expires_in\":900,\"interval\":5}");
    if(strstr(u, "/token")) {
        if(strstr(corps, "grant_type=refresh_token")) { renouvele++; return scene == 9 ? rep(code, 400, "{\"error\":\"invalid_grant\"}") : rep(code, 200, "{\"access_token\":\"MS2\",\"refresh_token\":\"R-2\"}"); }
        tours++;
        if(tours == 1) return rep(code, 400, "{\"error\":\"authorization_pending\"}");
        if(tours == 2) return rep(code, -1, NULL);
        if(tours == 3) return rep(code, 400, "{\"error\":\"slow_down\"}");
        return scene == 3 ? rep(code, 400, "{\"error\":\"authorization_declined\"}") : scene == 4 ? rep(code, 400, "{\"error\":\"expired_token\"}") : rep(code, 200, "{\"access_token\":\"MS.1\",\"refresh_token\":\"M.C5_R-1*!$\"}");
    }
    if(strstr(u, "user.auth")) return rep(code, 200, "{\"Token\":\"XBL\",\"DisplayClaims\":{\"xui\":[{\"uhs\":\"42\"}]}}");
    if(strstr(u, "xsts")) return scene == 5 ? rep(code, 401, "{\"XErr\":2148916233}") : scene == 6 ? rep(code, 401, "{\"XErr\":2148916238}") : rep(code, 200, "{\"Token\":\"XSTS\",\"DisplayClaims\":{\"xui\":[{\"uhs\":\"42\"}]}}");
    if(strstr(u, "login_with_xbox")) return scene == 7 ? rep(code, 403, "{\"error\":\"FORBIDDEN\"}") : scene == 10 ? rep(code, 200, "{\"access_token\":\"mc\\\"\\n--jvm\",\"expires_in\":86400}") : rep(code, 200, "{\"access_token\":\"eyMC\",\"expires_in\":86400}");
    return rep(code, 500, "");
}
char *httpsTexte(Connexion *c, const char *u, int *code) {
    profils++; if(strcmp(c->entete, "Authorization: Bearer eyMC") || strcmp(c->hote, "api.minecraftservices.com")) return rep(code, 401, NULL);
    return scene == 8 ? rep(code, 404, NULL) : scene == 11 ? rep(code, 200, "{\"id\":\"../../x\",\"name\":\"a b\"}") : rep(code, 200, "{\"id\":\"0123456789abcdef0123456789abcdef\",\"name\":\"Famille_1\"}");
}
static int fautes; static void voir(const char *n, int bon) { Compte c; compteLire(&c); printf("%s %s : etat %d « %s » %s\n", bon ? "ok   " : "FAUTE", n, c.etat, c.nom, c.erreur); fautes += !bon; }
int main(int c, char **a) {
    char nom[32], id[33], j[JETON]; Compte v; struct stat s; int i, rc;
    static const char *const noms[] = { "", "réseau coupé", "launcher refusé", "refus sur le téléphone", "code expiré", "pas de profil Xbox", "compte d'enfant", "Mojang n'a pas autorisé", "pas de Minecraft" };
    compteInit(a[1]); voir("aucun compte", comptePourJeu(nom, id, j, sizeof(j)) == -1);
    for(i = 1; i <= 8; i++) { scene = i; tours = 0; rc = compteConnecter(); compteLire(&v); voir(noms[i], rc != 0 && v.etat == COMPTE_ECHEC && v.erreur[0] && access(fichier, F_OK) != 0); }
    scene = 10; tours = 0; voir("jeton piégé refusé", compteConnecter() != 0);
    scene = 11; tours = 0; voir("nom et identifiant piégés refusés", compteConnecter() != 0);
    scene = 0; tours = 0; vu[0] = 0; rc = compteConnecter(); compteLire(&v); voir("connexion", rc == 0 && v.etat == COMPTE_PRET && !strcmp(v.nom, "Famille_1") && !v.code[0]);
    voir("code du téléphone encodé", strstr(vu, "device_code=D-x%2A%211%2F2") != NULL); voir("chaîne Xbox", strstr(vu, "\"RpsTicket\":\"d=MS.1\"") && strstr(vu, "XBL3.0 x=42;XSTS"));
    stat(fichier, &s); voir("fichier privé", (s.st_mode & 0777) == 0600);
    voir("jeu en ligne", comptePourJeu(nom, id, j, sizeof(j)) == 1 && !strcmp(j, "eyMC") && !strcmp(nom, "Famille_1") && renouvele == 0);
    compteInit(a[1]); vu[0] = 0; voir("après redémarrage : jeton renouvelé seul", comptePourJeu(nom, id, j, sizeof(j)) == 1 && renouvele == 1 && strstr(vu, "refresh_token=M.C5_R-1%2A%21%24"));
    compteInit(a[1]); scene = 9; voir("jeton révoqué : solo sous son nom", comptePourJeu(nom, id, j, sizeof(j)) == 0 && !strcmp(j, "0") && !strcmp(nom, "Famille_1"));
    compteOublier(); voir("oublié", comptePourJeu(nom, id, j, sizeof(j)) == -1 && access(fichier, F_OK) != 0);
    printf("%d faute(s)\n", fautes); return fautes != 0;
}
