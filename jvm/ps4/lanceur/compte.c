#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "compte.h"
#include "https.h"
#include "json.h"
#include "langues.h"

#define MS "https://login.microsoftonline.com/consumers/oauth2/v2.0/"
#define FORMULAIRE "application/x-www-form-urlencoded"
#define JETON 6000
#ifndef COMPTE_ATTENDRE
#define COMPTE_ATTENDRE(s) sleep(s)
#endif
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER, un = PTHREAD_MUTEX_INITIALIZER;     /* l'état ; une connexion à la fois */
static Compte vue;
static char fichier[300], fprofils[300], client[80], uuid[33], renouveler[JETON], acces[JETON];
static time_t acces_fin, code_fin;
static volatile int annule;
static char prof[PROFILS_MAX][17], actif[17];        /* profils hors ligne ; actif vide : le compte */
static int nprof;

static int echec(const char *t) {
    pthread_mutex_lock(&verrou); vue.etat = COMPTE_ECHEC; snprintf(vue.erreur, sizeof(vue.erreur), "%s", t); pthread_mutex_unlock(&verrou);
    printf("compte: %s\n", t);
    return -1;
}
static void etat(int e) { pthread_mutex_lock(&verrou); vue.etat = e; pthread_mutex_unlock(&verrou); }
/* Un jeton ne contient que ces signes : rien qui sorte d'un formulaire, d'un JSON ou d'un en-tête. */
static int jetonSur(const char *t) {
    static const char bons[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.~+/=!*$:";
    return *t && strlen(t) < JETON && strspn(t, bons) == strlen(t);
}
static void enFormulaire(char *o, const char *t) {
    for(; *t; t++) if(strchr("-_.~", *t) || (*t >= '0' && *t <= '9') || (*t >= 'A' && *t <= 'Z') || (*t >= 'a' && *t <= 'z')) *o++ = *t; else o += sprintf(o, "%%%02X", (unsigned char)*t);
    *o = 0;
}
static int permis(const char *u) {
    static const char *const h[] = { "https://login.microsoftonline.com/", "https://user.auth.xboxlive.com/", "https://xsts.auth.xboxlive.com/", "https://api.minecraftservices.com/" };
    for(int i = 0; i < 4; i++) if(strncmp(u, h[i], strlen(h[i])) == 0) return 1;
    return 0;
}

/* ---- sur le disque : nom, uuid et jeton de renouvellement ; le jeton de jeu, valable un jour, reste en mémoire ---- */
static void garder(void) {
    char t[320];
    FILE *f;
    int ok, fd;
    snprintf(t, sizeof(t), "%s.tmp", fichier);
    unlink(t); fd = open(t, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if(fd < 0 || (f = fdopen(fd, "w")) == NULL) { if(fd >= 0) close(fd); printf("compte: pas enregistre\n"); return; }
    ok = fprintf(f, "%s\n%s\n%s\n", vue.nom, uuid, renouveler) > 0; ok &= fclose(f) == 0;
    if(!ok || chmod(t, 0600) != 0 || rename(t, fichier) != 0) { unlink(t); printf("compte: pas enregistre\n"); }
}
static int ligneDe(FILE *f, char *o, int max) { if(fgets(o, max, f) == NULL) return -1; o[strcspn(o, "\r\n")] = 0; return 0; }
static int nomSur(const char *n) { return *n && strlen(n) <= 16 && strspn(n, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_") == strlen(n); }
static int uuidSur(const char *n) { return strlen(n) == 32 && strspn(n, "0123456789abcdef") == 32; }
/* Profils : le choisi (ligne vide : le compte), puis un nom par ligne. Sous verrou. */
static int rang(const char *n) { for(int i = 0; i < nprof; i++) if(strcasecmp(prof[i], n) == 0) return i; return -1; }
static void lireProfils(void) {
    char l[64];
    FILE *d = fopen(fprofils, "r");
    nprof = 0; actif[0] = 0;
    if(d == NULL) return;
    if(ligneDe(d, l, sizeof(l)) == 0 && nomSur(l)) snprintf(actif, sizeof(actif), "%.16s", l);
    while(nprof < PROFILS_MAX && ligneDe(d, l, sizeof(l)) == 0) if(nomSur(l) && rang(l) < 0) snprintf(prof[nprof++], sizeof(prof[0]), "%.16s", l);
    fclose(d);
    if(actif[0] && rang(actif) < 0) actif[0] = 0;
}
static int garderProfils(void) {
    char t[320];
    FILE *f;
    int ok;
    snprintf(t, sizeof(t), "%s.tmp", fprofils);
    if((f = fopen(t, "w")) == NULL) return -1;
    ok = fprintf(f, "%s\n", actif) > 0;
    for(int i = 0; i < nprof; i++) ok &= fprintf(f, "%s\n", prof[i]) > 0;
    ok &= fclose(f) == 0;
    if(ok && rename(t, fprofils) == 0) return 0;
    unlink(t); return -1;
}
static int verifie(void) { return vue.nom[0] && uuid[0] && renouveler[0]; }       /* un compte qui possède le jeu a été connecté ici */
void compteInit(const char *racine) {
    char f[300];
    FILE *d;
    pthread_mutex_lock(&verrou);
    memset(&vue, 0, sizeof(vue)); uuid[0] = renouveler[0] = acces[0] = 0; acces_fin = 0;
    snprintf(fichier, sizeof(fichier), "%s/compte.txt", racine); snprintf(client, sizeof(client), "%s", COMPTE_CLIENT);
    snprintf(f, sizeof(f), "%s/client_microsoft.txt", racine);          /* pour essayer un identifiant sans reconstruire */
    if((d = fopen(f, "r")) != NULL) { ligneDe(d, client, sizeof(client)); fclose(d); }
    if(strspn(client, "0123456789abcdefABCDEF-") != strlen(client)) client[0] = 0;
    if((d = fopen(fichier, "r")) != NULL) {
        if(ligneDe(d, vue.nom, sizeof(vue.nom)) == 0 && ligneDe(d, uuid, sizeof(uuid)) == 0) { ligneDe(d, f, 2); if(ligneDe(d, renouveler, sizeof(renouveler)) != 0) renouveler[0] = 0; }
        fclose(d);
        if(nomSur(vue.nom) && uuidSur(uuid) && jetonSur(renouveler)) vue.etat = COMPTE_PRET; else vue.nom[0] = uuid[0] = renouveler[0] = 0;
    }
    snprintf(fprofils, sizeof(fprofils), "%s/profils.txt", racine); lireProfils();
    pthread_mutex_unlock(&verrou);
}
int compteDisponible(void) { return client[0] != 0; }
int compteManque(void) { int r; pthread_mutex_lock(&verrou); r = client[0] && !verifie(); pthread_mutex_unlock(&verrou); return r; }
int profils(char noms[][17], int max) {
    int i, n;
    pthread_mutex_lock(&verrou);
    n = client[0] && verifie() ? nprof : 0;
    for(i = 0; i < n && i < max; i++) memcpy(noms[i], prof[i], 17);
    pthread_mutex_unlock(&verrou);
    return i;
}
int profilActif(char nom[17]) {
    int r;
    pthread_mutex_lock(&verrou); r = client[0] && verifie() && actif[0]; if(r) memcpy(nom, actif, 17); pthread_mutex_unlock(&verrou);
    return r;
}
/* Un changement qui ne s'écrit pas est défait : l'écran montre toujours ce qui est gardé. */
static int changer(const char *nom, int quoi) {       /* 0 ajouter, 1 retirer, 2 choisir */
    char avant[PROFILS_MAX][17], a[17];
    int n, r, rc = 0;
    pthread_mutex_lock(&verrou);
    memcpy(avant, prof, sizeof(prof)); memcpy(a, actif, 17); n = nprof;
    if(!client[0] || !verifie()) rc = -4;
    else if(nom != NULL && !nomSur(nom)) rc = -1;
    else if(nom == NULL) { if(quoi != 2) rc = -1; else actif[0] = 0; }
    else if((r = rang(nom)), quoi == 0) {
        if(r >= 0 || strcasecmp(nom, vue.nom) == 0) rc = -2;
        else if(nprof >= PROFILS_MAX) rc = -3;
        else { strcpy(prof[nprof++], nom); strcpy(actif, nom); }
    } else if(r < 0) rc = -1;
    else if(quoi == 1) { if(strcmp(actif, prof[r]) == 0) actif[0] = 0; memmove(prof + r, prof + r + 1, (--nprof - r) * sizeof(prof[0])); }
    else strcpy(actif, prof[r]);
    if(rc == 0 && garderProfils() != 0) { memcpy(prof, avant, sizeof(prof)); memcpy(actif, a, 17); nprof = n; rc = -5; }
    pthread_mutex_unlock(&verrou);
    return rc;
}
int profilAjouter(const char *nom) { return nom == NULL ? -1 : changer(nom, 0); }
int profilRetirer(const char *nom) { return nom == NULL ? -1 : changer(nom, 1); }
int profilChoisir(const char *nom) { return changer(nom, 2); }
void compteLire(Compte *c) {
    pthread_mutex_lock(&verrou);
    *c = vue; c->reste = vue.etat == COMPTE_CODE && code_fin > time(NULL) ? code_fin - time(NULL) : 0;
    pthread_mutex_unlock(&verrou);
}
void compteAnnuler(void) { annule = 1; }
void compteOublier(void) {
    pthread_mutex_lock(&un); pthread_mutex_lock(&verrou);
    memset(&vue, 0, sizeof(vue)); memset(uuid, 0, sizeof(uuid)); memset(renouveler, 0, sizeof(renouveler)); memset(acces, 0, sizeof(acces)); acces_fin = 0;
    nprof = 0; actif[0] = 0;
    unlink(fichier); unlink(fprofils);
    pthread_mutex_unlock(&verrou); pthread_mutex_unlock(&un);
}

/* ---- échanges ---- */
static Json *poster(Connexion *c, const char *url, const char *type, const char *corps, int *code) {
    char *t = httpsPoster(c, url, type, corps, code);
    Json *j = t != NULL ? jsonLire(t) : NULL;       /* garde le texte ; s'il est illisible, il le libère */
    return j;
}
static const char *const pas_de_reseau = "La connexion a échoué. Vérifiez le réseau, puis recommencez.";
static const char *const trop = "Trop de tentatives. Attendez quelques minutes, puis recommencez.";
/* du jeton Microsoft au nom du joueur ; q : NULL, ou la raison du refus */
static int versMinecraft(Connexion *c, const char *ms, const char **q) {
    char *corps = malloc(4 * JETON), *xbl = malloc(JETON), *ligne = malloc(JETON + 40), hs[64] = "", neuf[JETON], nom[32], id[33];
    Json *j = NULL;
    int code = 0, rc = -1;
    long duree;
    *q = _T(pas_de_reseau);
    if(!corps || !xbl || !ligne || !jetonSur(ms)) goto fin;
    snprintf(corps, 4 * JETON, "{\"Properties\":{\"AuthMethod\":\"RPS\",\"SiteName\":\"user.auth.xboxlive.com\",\"RpsTicket\":\"d=%s\"},\"RelyingParty\":\"http://auth.xboxlive.com\",\"TokenType\":\"JWT\"}", ms);
    j = poster(c, "https://user.auth.xboxlive.com/user/authenticate", "application/json", corps, &code);
    if(code != 200 || !jetonSur(jsonTexte(j, "Token"))) goto fin;
    snprintf(xbl, JETON, "%s", jsonTexte(j, "Token")); jsonLiberer(j);
    snprintf(corps, 4 * JETON, "{\"Properties\":{\"SandboxId\":\"RETAIL\",\"UserTokens\":[\"%s\"]},\"RelyingParty\":\"rp://api.minecraftservices.com/\",\"TokenType\":\"JWT\"}", xbl);
    j = poster(c, "https://xsts.auth.xboxlive.com/xsts/authorize", "application/json", corps, &code);
    if(code == 401) {
        long long x = atoll(jsonTexte(j, "XErr"));
        *q = x == 2148916233LL ? _T("Ce compte n'a pas encore de profil Xbox. Créez-le sur xbox.com, puis recommencez.")
           : x == 2148916227LL ? _T("Ce compte est banni de Xbox.")
           : x == 2148916235LL ? _T("Xbox n'est pas disponible dans le pays de ce compte.")
           : x == 2148916238LL ? _T("Compte d'enfant : un adulte doit l'ajouter à sa famille Microsoft.")
           : _T("Xbox demande une vérification de ce compte. Faites-la sur xbox.com, puis recommencez.");
        goto fin;
    }
    if(code != 200 || !jetonSur(jsonTexte(j, "Token"))) goto fin;
    { Json *x = jsonCle(jsonCle(j, "DisplayClaims"), "xui"); if(x != NULL && x->fils != NULL) snprintf(hs, sizeof(hs), "%s", jsonTexte(x->fils, "uhs")); }
    if(!jetonSur(hs)) goto fin;
    snprintf(xbl, JETON, "%s", jsonTexte(j, "Token")); jsonLiberer(j);
    snprintf(corps, 4 * JETON, "{\"identityToken\":\"XBL3.0 x=%s;%s\"}", hs, xbl);
    j = poster(c, "https://api.minecraftservices.com/authentication/login_with_xbox", "application/json", corps, &code);
    /* 403 « Invalid app registration » : identifiant pas encore validé par Mojang (formulaire, voir COMPTE.md). */
    if(code == 403) { printf("compte: Minecraft 403, %.80s\n", jsonTexte(j, "errorMessage")); *q = _T("Mojang n'a pas encore autorisé ce launcher à connecter des comptes."); goto fin; }
    if(code == 429) { *q = _T(trop); goto fin; }
    if(code != 200 || !jetonSur(jsonTexte(j, "access_token"))) goto fin;
    snprintf(neuf, sizeof(neuf), "%s", jsonTexte(j, "access_token")); duree = atol(jsonTexte(j, "expires_in")); jsonLiberer(j); j = NULL;
    snprintf(ligne, JETON + 40, "Authorization: Bearer %s", neuf);
    if(httpsEntete(c, "api.minecraftservices.com", ligne) != 0) goto fin;
    { char *t = httpsTexte(c, "https://api.minecraftservices.com/minecraft/profile", &code); j = t != NULL ? jsonLire(t) : NULL; }
    httpsEntete(c, NULL, NULL);
    if(code == 404) { *q = _T("Ce compte n'a pas de profil Minecraft Java."); goto fin; }
    snprintf(nom, sizeof(nom), "%s", jsonTexte(j, "name")); snprintf(id, sizeof(id), "%s", jsonTexte(j, "id"));
    if(code != 200 || !nomSur(nom) || !uuidSur(id)) goto fin;
    pthread_mutex_lock(&verrou);
    snprintf(vue.nom, sizeof(vue.nom), "%s", nom); snprintf(uuid, sizeof(uuid), "%s", id); snprintf(acces, sizeof(acces), "%s", neuf);
    acces_fin = time(NULL) + (duree > 600 ? duree - 300 : 0);
    pthread_mutex_unlock(&verrou);
    *q = NULL; rc = 0;
fin:
    if(corps) memset(corps, 0, 4 * JETON);
    if(xbl) memset(xbl, 0, JETON);
    if(ligne) memset(ligne, 0, JETON + 40);
    free(corps); free(xbl); free(ligne); jsonLiberer(j);
    return rc;
}
static void nouveauRenouveler(const char *t) { if(jetonSur(t)) { pthread_mutex_lock(&verrou); snprintf(renouveler, sizeof(renouveler), "%s", t); pthread_mutex_unlock(&verrou); } }

int compteConnecter(void) {
    Connexion *c;
    char corps[JETON], secret[2000], ms[JETON] = "", avant[JETON];
    const char *q = NULL;
    Json *j = NULL;
    int code, pause, rc = -1, suite = 0, perdus = 0;
    if(!compteDisponible()) return echec(_T("La connexion à un compte n'est pas encore disponible."));
    if(pthread_mutex_trylock(&un) != 0) return -1;
    annule = 0; pthread_mutex_lock(&verrou); snprintf(avant, sizeof(avant), "%s", renouveler); vue.etat = COMPTE_DEMANDE; vue.erreur[0] = 0; pthread_mutex_unlock(&verrou);
    if((c = httpsOuvrir()) == NULL) { pthread_mutex_unlock(&un); return echec(_T(pas_de_reseau)); }
    httpsFiltre(c, permis);
    snprintf(corps, sizeof(corps), "client_id=%s&scope=XboxLive.signin%%20offline_access", client);
    j = poster(c, MS "devicecode", FORMULAIRE, corps, &code);
    if(code != 200 || !jetonSur(jsonTexte(j, "device_code")) || strlen(jsonTexte(j, "device_code")) >= sizeof(secret) / 3) {
        if(code > 0) printf("compte: demande refusee %d, %.60s\n", code, jsonTexte(j, "error"));
        echec(_T(code > 0 ? "Microsoft refuse la demande de ce launcher." : pas_de_reseau)); goto fin;
    }
    enFormulaire(secret, jsonTexte(j, "device_code"));
    pause = atoi(jsonTexte(j, "interval")); if(pause < 5) pause = 5;
    pthread_mutex_lock(&verrou);
    snprintf(vue.code, sizeof(vue.code), "%s", jsonTexte(j, "user_code")); snprintf(vue.adresse, sizeof(vue.adresse), "%s", jsonTexte(j, "verification_uri"));
    code_fin = time(NULL) + atoi(jsonTexte(j, "expires_in")); vue.etat = COMPTE_CODE;
    pthread_mutex_unlock(&verrou);
    jsonLiberer(j); j = NULL;
    while(!suite) {
        for(int i = 0; i < pause && !annule; i++) COMPTE_ATTENDRE(1);
        if(annule) break;
        if(time(NULL) > code_fin) { echec(_T("Le code a expiré. Demandez-en un nouveau.")); goto fin; }
        snprintf(corps, sizeof(corps), "grant_type=urn%%3Aietf%%3Aparams%%3Aoauth%%3Agrant-type%%3Adevice_code&client_id=%s&device_code=%s", client, secret);
        j = poster(c, MS "token", FORMULAIRE, corps, &code);
        if(code == 200 && jetonSur(jsonTexte(j, "access_token"))) { snprintf(ms, sizeof(ms), "%s", jsonTexte(j, "access_token")); nouveauRenouveler(jsonTexte(j, "refresh_token")); suite = 1; }
        else if(code < 0) { if(++perdus > 5) { echec(_T(pas_de_reseau)); goto fin; } }      /* coupure passagère : le code reste valable */
        else {
            const char *e = jsonTexte(j, "error");
            perdus = 0;
            if(strcmp(e, "slow_down") == 0) pause += 5;
            else if(strcmp(e, "authorization_pending") != 0) {
                printf("compte: code refuse %d, %.60s\n", code, e);
                echec(strcmp(e, "authorization_declined") == 0 ? _T("La connexion a été refusée sur l'autre appareil.") : strcmp(e, "expired_token") == 0 ? _T("Le code a expiré. Demandez-en un nouveau.") : _T("Microsoft refuse la demande de ce launcher."));
                goto fin;
            }
        }
        jsonLiberer(j); j = NULL;
    }
    if(annule) { etat(uuid[0] ? COMPTE_PRET : COMPTE_AUCUN); goto fin; }
    etat(COMPTE_VERIFIE);
    if(versMinecraft(c, ms, &q) != 0) { echec(q); goto fin; }
    garder(); etat(COMPTE_PRET); rc = 0; printf("compte: connecte\n");
fin:
    pthread_mutex_lock(&verrou); vue.code[0] = 0; if(rc != 0) snprintf(renouveler, sizeof(renouveler), "%s", avant);     /* le jeton d'un compte refusé ne remplace pas celui du compte en place */ pthread_mutex_unlock(&verrou);
    memset(avant, 0, sizeof(avant)); memset(ms, 0, sizeof(ms)); memset(corps, 0, sizeof(corps)); memset(secret, 0, sizeof(secret));
    jsonLiberer(j); httpsFermer(c); pthread_mutex_unlock(&un);
    return rc;
}
/* Le jeton de jeu dure un jour : redemandé sans rien demander à la personne. */
static int rafraichir(void) {
    Connexion *c = httpsOuvrir();
    char *corps = malloc(4 * JETON), *r = malloc(3 * JETON);
    const char *q = NULL;
    Json *j = NULL;
    int code, rc = -1;
    if(c != NULL && corps != NULL && r != NULL) {
        httpsFiltre(c, permis); enFormulaire(r, renouveler);
        snprintf(corps, 4 * JETON, "client_id=%s&grant_type=refresh_token&scope=XboxLive.signin%%20offline_access&refresh_token=%s", client, r);
        j = poster(c, MS "token", FORMULAIRE, corps, &code);
        if(code == 200) { nouveauRenouveler(jsonTexte(j, "refresh_token")); rc = versMinecraft(c, jsonTexte(j, "access_token"), &q); garder(); }
        if(rc != 0) printf("compte: pas de jeton (%d), jeu en solo%s%s\n", code, q ? " : " : "", q ? q : "");
        memset(corps, 0, 4 * JETON); memset(r, 0, 3 * JETON);
    }
    jsonLiberer(j); free(corps); free(r); if(c != NULL) httpsFermer(c);
    return rc;
}
int comptePourJeu(char nom[32], char id[33], char *jeton, int max) {
    int rc = -1;
    pthread_mutex_lock(&un);
    if(uuid[0] && vue.nom[0]) {
        rc = acces[0] && time(NULL) < acces_fin ? 0 : compteDisponible() ? rafraichir() : -1;
        pthread_mutex_lock(&verrou);
        snprintf(nom, 32, "%s", vue.nom); snprintf(id, 33, "%s", uuid);
        rc = rc == 0 && (int)strlen(acces) < max; snprintf(jeton, max, "%s", rc ? acces : "0");
        pthread_mutex_unlock(&verrou);
    }
    pthread_mutex_unlock(&un);
    return rc;
}
