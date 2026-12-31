#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "github.h"
#include "https.h"
#include "json.h"
#include "langues.h"
#include "partage.h"

#define DEPOT "https://api.github.com/repos/Anon4844/Minecraft-Java-PS4/issues"
#define ENTRER "https://github.com/login/"
#define FORMULAIRE "application/x-www-form-urlencoded"
#define JETON 1200
#ifndef GITHUB_ATTENDRE
#define GITHUB_ATTENDRE(s) sleep(s)
#endif
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER, un = PTHREAD_MUTEX_INITIALIZER;     /* l'état ; une demande à la fois */
static Github vue;
static char fichier[300], acces[JETON], renouveler[JETON];
static time_t code_fin;
static volatile int annule;
static const char pas_de_reseau[] = "Pas de réseau : vérifiez la connexion de la console.", refus[] = "GitHub refuse la demande de ce launcher.";

static int sur(const char *t, size_t max) {
    return *t && strlen(t) < max && strspn(t, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.") == strlen(t);
}
static int permis(const char *u) { return strncmp(u, ENTRER, sizeof(ENTRER) - 1) == 0 || strncmp(u, "https://api.github.com/", 23) == 0; }
static int echec(const char *t) {
    pthread_mutex_lock(&verrou); vue.etat = GITHUB_ECHEC; snprintf(vue.erreur, sizeof(vue.erreur), "%s", t); pthread_mutex_unlock(&verrou);
    return -1;
}
/* verrou pris */
static int garder(void) {
    char t[320];
    int fd, ok;
    FILE *f;
    if(!fichier[0]) return -1;
    snprintf(t, sizeof(t), "%s.tmp", fichier);
    unlink(t); fd = open(t, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if(fd < 0 || (f = fdopen(fd, "w")) == NULL) { if(fd >= 0) close(fd); return -1; }
    ok = fprintf(f, "%s\n%s\n%s\n%d %d %d %d\n%s\n", vue.nom, acces, *renouveler ? renouveler : "-", vue.automatique, vue.silencieux, vue.envoyes, vue.echec, *vue.dernier ? vue.dernier : "-") > 0;
    ok &= fclose(f) == 0;
    if(ok && chmod(t, 0600) == 0 && rename(t, fichier) == 0) return 0;
    unlink(t); return -1;
}
void githubInit(const char *racine) {
    char l[5][JETON + 2];
    FILE *f;
    int i, a = 0, s = 0, n = 0, e = 0;
    pthread_mutex_lock(&verrou);
    memset(&vue, 0, sizeof(vue)); acces[0] = renouveler[0] = 0;
    snprintf(fichier, sizeof(fichier), "%s/github", racine);
    if((f = fopen(fichier, "r")) != NULL) {
        for(i = 0; i < 5 && fgets(l[i], sizeof(l[i]), f); i++) l[i][strcspn(l[i], "\r\n")] = 0;
        fclose(f);
        if(i == 5 && sur(l[0], sizeof(vue.nom)) && sur(l[1], JETON) && sur(l[2], JETON) && sscanf(l[3], "%d %d %d %d", &a, &s, &n, &e) == 4) {
            snprintf(vue.nom, sizeof(vue.nom), "%.47s", l[0]); snprintf(acces, sizeof(acces), "%s", l[1]);
            if(strcmp(l[2], "-")) snprintf(renouveler, sizeof(renouveler), "%s", l[2]);
            if(strcmp(l[4], "-") && strspn(l[4], "0123456789-") == strlen(l[4])) snprintf(vue.dernier, sizeof(vue.dernier), "%.10s", l[4]);
            vue.relie = 1; vue.etat = GITHUB_RELIE; vue.automatique = a == 1; vue.silencieux = s == 1; vue.envoyes = n > 0 ? n : 0; vue.echec = e == 1;
        }
        memset(l, 0, sizeof(l));
    }
    pthread_mutex_unlock(&verrou);
}
int githubDisponible(void) { static const char c[] = GITHUB_CLIENT; return sur(c, 64); }
void githubLire(Github *g) {
    pthread_mutex_lock(&verrou);
    *g = vue; g->reste = vue.etat == GITHUB_CODE && code_fin > time(NULL) ? (int)(code_fin - time(NULL)) : 0;
    pthread_mutex_unlock(&verrou);
}
int githubActif(void) { int r; pthread_mutex_lock(&verrou); r = vue.relie && vue.automatique; pthread_mutex_unlock(&verrou); return r && githubDisponible(); }
void githubAnnuler(void) { annule = 1; }
void githubOublier(void) {
    pthread_mutex_lock(&verrou);
    memset(&vue, 0, sizeof(vue)); memset(acces, 0, sizeof(acces)); memset(renouveler, 0, sizeof(renouveler));
    unlink(fichier);
    pthread_mutex_unlock(&verrou);
}
int githubRegler(int automatique, int silencieux) {
    int r = -1, a, s;
    pthread_mutex_lock(&verrou);
    if(vue.relie) {
        a = vue.automatique; s = vue.silencieux; vue.automatique = automatique != 0; vue.silencieux = silencieux != 0;
        if((r = garder()) != 0) { vue.automatique = a; vue.silencieux = s; }
    }
    pthread_mutex_unlock(&verrou);
    return r;
}
static Json *poster(Connexion *c, const char *url, const char *type, const char *corps, int *code) {
    char *t = httpsPoster(c, url, type, corps, code);
    return t != NULL ? jsonLire(t) : NULL;          /* illisible : jsonLire libère le texte */
}
/* L'en-tête ne part que vers api.github.com. */
static int signer(Connexion *c, const char *jeton) {
    char t[JETON + 32];
    int r;
    snprintf(t, sizeof(t), "Authorization: Bearer %s", jeton);
    r = httpsEntete(c, "api.github.com", t);
    memset(t, 0, sizeof(t));
    return r;
}
int githubConnecter(void) {
    Connexion *c;
    Json *j = NULL;
    char corps[JETON], secret[200] = "", a[JETON] = "", r[JETON] = "", nom[48] = "", *t;
    int code, pause, perdus = 0, rc = -1;
    if(!githubDisponible()) return echec(_T(refus));
    if(pthread_mutex_trylock(&un) != 0) return -1;
    annule = 0;
    pthread_mutex_lock(&verrou); vue.etat = GITHUB_DEMANDE; vue.erreur[0] = 0; pthread_mutex_unlock(&verrou);
    if((c = httpsOuvrir()) == NULL) { pthread_mutex_unlock(&un); return echec(_T(pas_de_reseau)); }
    httpsFiltre(c, permis);
    j = poster(c, ENTRER "device/code", FORMULAIRE, "client_id=" GITHUB_CLIENT, &code);
    if(code != 200 || !sur(jsonTexte(j, "device_code"), sizeof(secret)) || !sur(jsonTexte(j, "user_code"), sizeof(vue.code)) || strncmp(jsonTexte(j, "verification_uri"), ENTRER, sizeof(ENTRER) - 1) != 0) {
        echec(_T(code > 0 ? refus : pas_de_reseau)); goto fin;
    }
    snprintf(secret, sizeof(secret), "%s", jsonTexte(j, "device_code"));
    pause = atoi(jsonTexte(j, "interval")); if(pause < 5) pause = 5;
    pthread_mutex_lock(&verrou);
    snprintf(vue.code, sizeof(vue.code), "%s", jsonTexte(j, "user_code")); snprintf(vue.adresse, sizeof(vue.adresse), "%s", jsonTexte(j, "verification_uri"));
    code_fin = time(NULL) + atoi(jsonTexte(j, "expires_in")); vue.etat = GITHUB_CODE;
    pthread_mutex_unlock(&verrou);
    while(!a[0]) {
        const char *e;
        int i;
        jsonLiberer(j); j = NULL;
        for(i = 0; i < pause && !annule; i++) GITHUB_ATTENDRE(1);
        if(annule) goto fin;
        if(time(NULL) > code_fin) { echec(_T("Le code a expiré. Demandez-en un nouveau.")); goto fin; }
        snprintf(corps, sizeof(corps), "client_id=" GITHUB_CLIENT "&device_code=%s&grant_type=urn%%3Aietf%%3Aparams%%3Aoauth%%3Agrant-type%%3Adevice_code", secret);
        j = poster(c, ENTRER "oauth/access_token", FORMULAIRE, corps, &code);
        if(code < 0) { if(++perdus > 5) { echec(_T(pas_de_reseau)); goto fin; } continue; }      /* coupure passagère : le code reste valable */
        perdus = 0; e = jsonTexte(j, "error");      /* GitHub répond 200 même pour « pas encore » */
        if(sur(jsonTexte(j, "access_token"), JETON)) {
            snprintf(a, sizeof(a), "%s", jsonTexte(j, "access_token"));
            if(sur(jsonTexte(j, "refresh_token"), JETON)) snprintf(r, sizeof(r), "%s", jsonTexte(j, "refresh_token"));
        } else if(!strcmp(e, "slow_down")) pause += 5;
        else if(strcmp(e, "authorization_pending")) {
            echec(!strcmp(e, "access_denied") ? _T("La connexion a été refusée sur l'autre appareil.") : !strcmp(e, "expired_token") ? _T("Le code a expiré. Demandez-en un nouveau.") : _T(refus));
            goto fin;
        }
    }
    jsonLiberer(j); j = NULL;
    if(signer(c, a) == 0 && (t = httpsTexte(c, "https://api.github.com/user", &code)) != NULL && (j = jsonLire(t)) != NULL && sur(jsonTexte(j, "login"), sizeof(nom))) snprintf(nom, sizeof(nom), "%s", jsonTexte(j, "login"));
    if(!nom[0]) { echec(_T(refus)); goto fin; }
    pthread_mutex_lock(&verrou);
    snprintf(vue.nom, sizeof(vue.nom), "%s", nom); snprintf(acces, sizeof(acces), "%s", a); snprintf(renouveler, sizeof(renouveler), "%s", r);
    vue.relie = vue.automatique = 1; vue.silencieux = vue.envoyes = vue.echec = 0; vue.dernier[0] = 0; vue.etat = GITHUB_RELIE;
    rc = garder();
    pthread_mutex_unlock(&verrou);
    if(rc != 0) { githubOublier(); echec(_T("Impossible d'écrire : vérifiez la place libre de la console.")); }
fin:
    pthread_mutex_lock(&verrou); vue.code[0] = 0; if(annule && rc != 0) vue.etat = vue.relie ? GITHUB_RELIE : GITHUB_AUCUN; pthread_mutex_unlock(&verrou);
    memset(corps, 0, sizeof(corps)); memset(secret, 0, sizeof(secret)); memset(a, 0, sizeof(a)); memset(r, 0, sizeof(r));
    jsonLiberer(j); httpsFermer(c); pthread_mutex_unlock(&un);
    return rc;
}
/* Le jeton dure quelques heures : redemandé sans rien demander au joueur. Celui de renouvellement ne sert qu'une fois : le nouveau est gardé aussitôt. */
static int rafraichir(Connexion *c) {
    char corps[JETON + 200], r[JETON];
    Json *j;
    int code, rc = -1;
    pthread_mutex_lock(&verrou); snprintf(r, sizeof(r), "%s", renouveler); pthread_mutex_unlock(&verrou);
    if(!r[0]) return -2;
    httpsEntete(c, "", NULL);
    snprintf(corps, sizeof(corps), "client_id=" GITHUB_CLIENT "&grant_type=refresh_token&refresh_token=%s", r);
    j = poster(c, ENTRER "oauth/access_token", FORMULAIRE, corps, &code);
    if(sur(jsonTexte(j, "access_token"), JETON)) {
        pthread_mutex_lock(&verrou);
        if(vue.relie && !strcmp(r, renouveler)) {
            snprintf(acces, sizeof(acces), "%s", jsonTexte(j, "access_token"));
            if(sur(jsonTexte(j, "refresh_token"), JETON)) snprintf(renouveler, sizeof(renouveler), "%s", jsonTexte(j, "refresh_token"));
            garder(); rc = 0;
        }
        pthread_mutex_unlock(&verrou);
    } else if(code == 200 && *jsonTexte(j, "error")) rc = -2;      /* liaison retirée depuis GitHub, ou trop ancienne */
    memset(corps, 0, sizeof(corps)); memset(r, 0, sizeof(r)); jsonLiberer(j);
    return rc;
}
int githubEnvoyer(const char *ligne) {
    char lien[PARTAGE_LIEN], corps[PARTAGE_LIEN + 300], a[JETON];
    Connexion *c;
    Json *j;
    int code = -1, rc = -1, essai;
    if(!githubActif() || partageLien(ligne, lien, sizeof(lien)) != 0) return -2;       /* partageLien : aucun caractère hors de la ligne connue */
    if(pthread_mutex_trylock(&un) != 0) return -1;
    if((c = httpsOuvrir()) == NULL) { pthread_mutex_unlock(&un); return -1; }
    httpsFiltre(c, permis);
    /* la même forme que le formulaire du dépôt : le même programme rassemble les deux */
    snprintf(corps, sizeof(corps), "{\"title\":\"[compat]\",\"body\":\"### Rapport\\n\\n%s\\n\\n### Envoi / Sent\\n\\nAutomatique, depuis la console / Automatic, from the console\",\"labels\":[\"compat\"]}", ligne);
    for(essai = 0; essai < 2; essai++) {
        pthread_mutex_lock(&verrou); snprintf(a, sizeof(a), "%s", acces); pthread_mutex_unlock(&verrou);
        if(!a[0] || signer(c, a) != 0) break;
        j = poster(c, DEPOT, "application/json", corps, &code); jsonLiberer(j);
        if(code != 401) break;
        if(essai == 1 || (rc = rafraichir(c)) != 0) { if(rc != -1 || essai == 1) rc = -2; break; }
        rc = -1;
    }
    memset(a, 0, sizeof(a)); httpsFermer(c);
    if(code == 201) rc = 0;
    else if(code == 404 || code == 410 || code == 422) rc = -2;      /* 403 et 429 : trop d'envois, plus tard ; 5xx et réseau aussi */
    pthread_mutex_lock(&verrou);
    if(rc == 0) {
        time_t t = time(NULL); struct tm m;
        vue.envoyes++; vue.echec = 0;
        if(gmtime_r(&t, &m) != NULL) strftime(vue.dernier, sizeof(vue.dernier), "%Y-%m-%d", &m);
    } else if(rc == -2) vue.echec = 1;
    if(vue.relie && rc != -1) garder();
    pthread_mutex_unlock(&verrou);
    printf("github: envoi %d, code %d\n", rc, code);
    pthread_mutex_unlock(&un);
    return rc;
}
