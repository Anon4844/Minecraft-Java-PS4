/* Trois pages des Paramètres, incluses par ecran.c : rapport de plantage, stockage, compte Microsoft. Les lenteurs (disque,
 * réseau) sont dans un fil ; l'écran ne lit que des états. Racine des données : MAJ_RACINE. */
#include "compte.h"
#include "github.h"
#include "qr.h"
#include "rapport.h"
#include "stockage.h"
static void partageChoisir(int oui);       /* ecran_partage.c */

enum { O_RIEN, O_COMPOSER, O_ENVOYER, O_USB, O_MESURER, O_VIDER, O_COMPTE, O_GITHUB };
static volatile int outil, outilFini, outilArret;       /* tâche en cours ; finie, à relever par l'écran */
static int outilBon;
static char *rapportTexte;                              /* prêt à partager ; NULL : pas encore préparé */
static Rapport rapport;
static StockageVue stockage;
static int stockageLu;
static long long menage;                                /* octets que le ménage rendrait */
static unsigned char qr[QR_MAX * QR_MAX]; static int qrCote;

static void prevoirMenage(void) {
    long long a = stockagePrevoir(MAJ_RACINE, MENAGE_JOURNAUX, NULL, &outilArret), b = stockagePrevoir(MAJ_RACINE, MENAGE_TEMPORAIRES, NULL, &outilArret);
    menage = (a > 0 ? a : 0) + (b > 0 ? b : 0);
}
static void *outilTravail(void *a) {
    int bon = 0;
    switch(outil) {
        case O_COMPOSER: {
            char *t;
            memset(&rapport, 0, sizeof(rapport));
            if((t = rapportComposer(MAJ_RACINE, NULL, &rapport, &outilArret)) != NULL) { bon = rapportEnregistrer(MAJ_RACINE, t, &rapport) == 0; free(rapportTexte); rapportTexte = t; }
            break; }
        case O_ENVOYER: bon = rapportEnvoyer(rapportTexte, &rapport, &outilArret) == 0; break;
        case O_USB: bon = rapportCopierUsb(rapportTexte, &rapport) == 0; break;
        case O_VIDER: stockageVider(MAJ_RACINE, MENAGE_JOURNAUX, NULL, &outilArret); stockageVider(MAJ_RACINE, MENAGE_TEMPORAIRES, NULL, &outilArret);      /* puis on remesure */
        /* fallthrough */
        case O_MESURER: bon = stockageMesurer(MAJ_RACINE, &stockage, &outilArret) == 0; prevoirMenage(); break;
        case O_COMPTE: bon = compteConnecter() == 0; break;
        case O_GITHUB: bon = githubConnecter() == 0; break;
    }
    outilBon = bon; __sync_synchronize(); outilFini = 1;
    return NULL;
}
static void outilLancer(int quoi) {
    pthread_t f;
    pthread_attr_t at;
    if(outil != O_RIEN) return;
    outilArret = outilFini = 0; outil = quoi; message[0] = 0;
    pthread_attr_init(&at); pthread_attr_setstacksize(&at, 1 << 20); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if(pthread_create(&f, &at, outilTravail, NULL) != 0) outil = O_RIEN;
    pthread_attr_destroy(&at);
}
static void outilArreter(void) { outilArret = 1; if(outil == O_COMPTE) compteAnnuler(); else if(outil == O_GITHUB) githubAnnuler(); }
/* À chaque image : relève la tâche finie. */
static void outilRelever(void) {
    int quoi = outil;
    if(quoi == O_RIEN || !outilFini) return;
    outil = O_RIEN;
    if(quoi == O_VIDER || quoi == O_MESURER) stockageLu = outilBon;
    if(outilArret) return;
    if(quoi == O_GITHUB) { if(outilBon) { if(!partageAllume) partageChoisir(1); snprintf(message, sizeof(message), "%s", _T("Compte GitHub relié. Vos résultats partiront tout seuls.")); messageRouge = 0; } return; }
    messageRouge = !outilBon;
    if(!outilBon && (quoi == O_VIDER || quoi == O_MESURER)) snprintf(message, sizeof(message), "%s", _T("Rien à afficher ici."));
    else if(!outilBon && (quoi == O_COMPOSER || quoi == O_ENVOYER || quoi == O_USB)) snprintf(message, sizeof(message), "%s", rapport.erreur[0] ? _T(rapport.erreur) : _T("Le rapport n'a pas pu être partagé."));
    else if(outilBon && quoi == O_USB) snprintf(message, sizeof(message), "%s", _T("Rapport copié sur la clé USB."));
    else if(outilBon && quoi == O_VIDER) snprintf(message, sizeof(message), "%s", _T("Ménage terminé."));
}

/* La dernière partie s'est-elle arrêtée d'elle-même ? Lu une fois, au démarrage, dans le journal d'avant. */
static int accident(void) {
    char t[24577], *p, *q;
    FILE *f = fopen(MAJ_RACINE "/journal.1.txt", "rb");
    long n;
    if(f == NULL) return 0;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, n > 24576 ? n - 24576 : 0, SEEK_SET);
    n = fread(t, 1, 24576, f); fclose(f);
    for(t[n] = 0, p = t; p < t + n; p++) if(!*p) *p = ' ';
    if(strstr(t, "\nPLANTAGE : signal") != NULL || strstr(t, "atelier: arret brutal") != NULL) return 1;
    for(p = NULL, q = t; (q = strstr(q, "atelier: exit(")) != NULL; q++) p = q;
    return p != NULL && atoi(p + 14) != 0;
}

static int accidentVu;             /* à proposer, une fois */

static int estOutil(const char *id) { return !strcmp(id, "rapport") || !strcmp(id, "stockage") || !strcmp(id, "compte") || !strcmp(id, "github"); }
static void entreesOutils(int p) {
    if(compteDisponible()) entree(p, "compte", _T("Compte Microsoft"), "");
    if(githubDisponible()) entree(p, "github", _T("Compte GitHub"), "");
    stockageLu = 0;
    entree(p, "rapport", _T("Rapport de plantage"), "");
    entree(p, "stockage", _T("Stockage"), "");
}
/* 1 : « Retour » a servi ici */
static int agirOutil(const char *id, int b) {
    if((b & ROND) && outil != O_RIEN && outil != O_MESURER) { if(outil != O_VIDER) outilArreter(); return 1; }
    if(b & ROND) { outilArreter(); return 0; }
    if(outil != O_RIEN) return 0;
    if(!strcmp(id, "rapport")) {
        if(rapportTexte == NULL || (b & TRIANGLE)) { if(b & (CROIX | TRIANGLE)) { rapport.lien[0] = 0; outilLancer(O_COMPOSER); } }
        else if((b & CROIX) && !rapport.lien[0]) { confirmer = 6; confChoix = 0; message[0] = 0; pageDepuis = maintenant; }
        else if(b & CARRE) outilLancer(O_USB);
    } else if(!strcmp(id, "stockage")) {
        if(b & TRIANGLE) outilLancer(O_MESURER);
        else if((b & CROIX) && stockageLu && menage > 0) outilLancer(O_VIDER);
    } else if(!strcmp(id, "github")) {
        Github g;
        githubLire(&g);
        if(!g.relie) { if(b & CROIX) outilLancer(O_GITHUB); }
        else if(b & (CROIX | CARRE)) {
            message[0] = 0;
            if(githubRegler(b & CROIX ? !g.automatique : g.automatique, b & CARRE ? !g.silencieux : g.silencieux) != 0) { snprintf(message, sizeof(message), "%s", _T("Impossible d'écrire : vérifiez la place libre de la console.")); messageRouge = 1; }
            else if((b & CROIX) && !g.automatique && !partageAllume) partageChoisir(1);
        } else if(b & TRIANGLE) { githubOublier(); snprintf(message, sizeof(message), "%s", _T("Compte GitHub retiré de la console.")); messageRouge = 0; }
    } else if(b & CROIX) {
        Compte c;
        compteLire(&c);
        if(!compteManque()) { message[0] = 0; choix[COMPTES] = 0; ouvrir(COMPTES); } else outilLancer(O_COMPTE);
    }
    return 0;
}
static float boutonsOutil(float x, const char *id) {
    const float y = 660;
    if(outil != O_RIEN) return bouton(x, y, ROND, outil == O_MESURER || outil == O_VIDER ? _T("Retour") : _T("Annuler"));
    if(!strcmp(id, "rapport")) {
        if(rapportTexte == NULL) x = bouton(x, y, CROIX, _T("Préparer"));
        else {
            if(!rapport.lien[0]) x = bouton(x, y, CROIX, _T("Obtenir un lien"));
            x = bouton(x, y, CARRE, _T("Clé USB"));
        }
    } else if(!strcmp(id, "stockage")) {
        if(stockageLu && menage > 0) x = bouton(x, y, CROIX, _T("Faire le ménage"));
        x = bouton(x, y, TRIANGLE, _T("Vérifier à nouveau"));
    } else if(!strcmp(id, "github")) {
        Github g;
        githubLire(&g);
        if(!g.relie) x = bouton(x, y, CROIX, _T("Relier"));
        else { x = bouton(x, y, CROIX, _T("Envoi automatique")); x = bouton(x, y, CARRE, _T("Mode silencieux")); x = bouton(x, y, TRIANGLE, _T("Retirer")); }
    } else {
        Compte c;
        compteLire(&c);
        x = bouton(x, y, CROIX, !compteManque() ? _T("Profils") : _T("Se connecter"));
    }
    return bouton(x, y, ROND, _T("Retour"));
}

/* ---- dessin ---- */
static void dessinerQr(float x, float y, float cote) {
    int m = qrCote + 8, i, j;
    float p = floorf(cote / m);
    if(!qrCote) return;
    rect(x, y, p * m, p * m, 0xFFFFFFFFu);
    for(j = 0; j < qrCote; j++) for(i = 0; i < qrCote; i++) {
        int k = i;
        if(!qr[j * qrCote + i]) continue;
        while(i + 1 < qrCote && qr[j * qrCote + i + 1]) i++;            /* une bande par suite de modules noirs */
        rect(x + (k + 4) * p, y + (j + 4) * p, (i - k + 1) * p, p, 0xFF000000u);
    }
}
static void enOctets(char *o, int max, long long n) {
    if(n < 0) n = 0;
    if(n >= 1000000000LL) snprintf(o, max, langue() == L_EN ? "%.1f GB" : "%.1f Go", n / 1e9);
    else snprintf(o, max, langue() == L_EN ? "%.0f MB" : "%.0f Mo", n / 1e6);
    if(langue() != L_EN && langue() != L_FR) { char *p = strrchr(o, ' '); if(p) { p[2] = 'B'; } }
}
static void panneauRapport(float x, float w) {
    float y = 118;
    texte(x, y, 40, CLAIR, w, _T("Rapport de plantage")); y = 184;
    if(outil == O_COMPOSER || outil == O_ENVOYER || outil == O_USB) { paragraphe(x, y, 28, CLAIR, w, 2, outil == O_COMPOSER ? _T("Lecture des journaux...") : outil == O_USB ? _T("Copie sur la clé USB...") : _T("Envoi du rapport...")); return; }
    if(rapportTexte == NULL) {
        y += paragraphe(x, y, 28, CLAIR, w, 3, _T("Rassemble ce qui explique le dernier arrêt du jeu, pour le montrer à quelqu'un qui peut aider.")) + 20;
        paragraphe(x, y, 24, GRIS, w, 3, _T("Rien n'est envoyé sans votre accord. Les noms de compte, adresses et mots de passe sont retirés."));
        return;
    }
    if(rapport.instance[0]) { texte(x, y, 28, GRIS, w, rapport.instance); y += 44; }
    y += paragraphe(x, y, 30, CLAIR, w, 2, _T(rapport_causes[rapport.cause])) + 14;
    rect(x, y, w, 2, RELIEF); y += 18;
    if(rapport.lien[0]) {
        qrCote = qrFaire(rapport.lien, qr);
        dessinerQr(x, y, 230);
        texte(x + 250, y + 10, 28, VERT, w - 250, rapport.lien);
        paragraphe(x + 250, y + 56, 24, GRIS, w - 250, 5, _T("Scannez ce code avec un téléphone, ou recopiez l'adresse, puis envoyez-la."));
        return;
    }
    y += paragraphe(x, y, 24, GRIS, w, 3, _T("Obtenez un lien à envoyer depuis un téléphone, ou copiez le rapport sur une clé USB.")) + 16;
    paragraphe(x, y, 22, GRIS, w, 2, rapport.fichier);
}
static void ligneStockage(float x, float *y, float w, const char *nom, long long n) {
    char t[32];
    enOctets(t, sizeof(t), n);
    texte(x, *y, 26, CLAIR, w - 130, nom); droite(x + w, *y, 26, GRIS, t); *y += 36;
}
static void panneauStockage(float x, float w) {
    char a[32], b[32], s[200];
    float y = 230;
    long long app = stockage.jeu + stockage.assets + stockage.instances + stockage.journaux + stockage.temporaires + stockage.autres;
    int i;
    texte(x, 118, 40, CLAIR, w, _T("Stockage"));
    if(!stockageLu) { paragraphe(x, 184, 28, GRIS, w, 2, _T("Mesure en cours...")); if(outil == O_RIEN && message[0] == 0) outilLancer(O_MESURER); return; }
    if(stockage.libre >= 0 && stockage.total > 0) {
        float u = w * (stockage.total - stockage.libre) / stockage.total, k = w * app / stockage.total;
        enOctets(a, sizeof(a), stockage.libre); enOctets(b, sizeof(b), stockage.total);
        snprintf(s, sizeof(s), _T("%s libres sur %s"), a, b);
        texte(x, 178, 26, CLAIR, w, s);
        rect(x, y - 14, w, 16, FOND); rect(x, y - 14, u, 16, GRIS); rect(x, y - 14, k < 4 ? 4 : k, 16, VERT);
        y += 16;
    }
    ligneStockage(x, &y, w, _T("Minecraft et ses bibliothèques"), stockage.jeu + stockage.autres);
    ligneStockage(x, &y, w, _T("Sons et textures"), stockage.assets);
    ligneStockage(x, &y, w, _T("Instances, mondes et mods"), stockage.instances);
    ligneStockage(x, &y, w, _T("Journaux et fichiers temporaires"), stockage.journaux + stockage.temporaires);
    rect(x, y + 2, w, 2, RELIEF); y += 14;
    for(i = 0; i < stockage.ninstances && i < 3; i++) { char t[32]; enOctets(t, sizeof(t), stockage.inst[i].total); texte(x, y, 22, GRIS, w - 130, stockage.inst[i].id); droite(x + w, y, 22, GRIS, t); y += 29; }
    paragraphe(x, 520, 22, GRIS, w, 2, _T("Tout est sur le disque de la console. Le ménage ne touche ni aux mondes, ni aux mods."));
}
static void interrupteur(float x, float y, float w, int oui, const char *t) {
    rect(x, y, 64, 32, oui ? VERT : RELIEF); disque(oui ? x + 48 : x + 16, y + 16, 12, CLAIR);
    texte(x + 80, y + 2, 26, CLAIR, w - 80, t);
}
static void panneauGithub(float x, float w) {
    Github g;
    char s[200];
    float y;
    githubLire(&g);
    texte(x, 118, 40, CLAIR, w, _T("Compte GitHub"));
    if(g.etat == GITHUB_CODE) {
        int cote = qrCote = qrFaire(g.adresse, qr);
        paragraphe(x, 184, 28, CLAIR, w, 2, _T("Sur un téléphone ou un ordinateur, ouvrez cette adresse et tapez le code :"));
        texte(x, 262, 28, VERT, w, g.adresse);
        rect(x, 312, 330, 84, FOND); centre(x + 165, 328, 52, CLAIR, 310, g.code);
        if(cote) dessinerQr(x + 360, 306, 200);
        snprintf(s, sizeof(s), _T("Encore %d min"), (g.reste + 59) / 60);
        texte(x, 414, 24, GRIS, 330, s);
        return;
    }
    if(g.etat == GITHUB_DEMANDE) { paragraphe(x, 184, 28, CLAIR, w, 2, _T("Connexion...")); return; }
    if(g.relie) {
        rect(x, 180, 8, 44, VERT); texte(x + 24, 184, 32, CLAIR, w - 24, g.nom);
        interrupteur(x, 244, w, g.automatique, _T("Envoi automatique"));
        interrupteur(x, 288, w, g.silencieux, _T("Mode silencieux"));
        rect(x, 338, w, 2, RELIEF); y = 352;
        y += paragraphe(x, y, 23, GRIS, w, 3, g.silencieux ? _T("Les résultats partent sans rien afficher. Leur nombre reste visible ici.") : _T("Un message vous prévient après chaque envoi.")) + 8;
        snprintf(s, sizeof(s), "%s : %d%s%s", _T("Résultats envoyés"), g.envoyes, *g.dernier ? "  ·  " : "", g.dernier);
        texte(x, y, 24, CLAIR, w, s); y += 38;
        if(g.echec) paragraphe(x, y, 23, ROUGE, w, 3, _T("GitHub a refusé le dernier envoi. Retirez le compte puis reliez-le de nouveau."));
        else paragraphe(x, y, 23, GRIS, w, 3, _T("Vos résultats sont publics, sous le nom de ce compte."));
        return;
    }
    y = 184; y += paragraphe(x, y, 26, CLAIR, w, 4, _T("Reliez votre compte GitHub pour que le résultat technique de chaque partie parte tout seul, sans code QR.")) + 12;
    y += paragraphe(x, y, 24, CLAIR, w, 3, _T("Vos résultats sont publics, sous le nom de ce compte.")) + 12;
    y += paragraphe(x, y, 22, GRIS, w, 5, _T(partage_phrases[4])) + 10;
    y += paragraphe(x, y, 22, GRIS, w, 2, _T("Votre mot de passe n'est jamais tapé sur la console.")) + 10;
    if(g.etat == GITHUB_ECHEC) paragraphe(x, y, 25, ROUGE, w, 3, g.erreur);
}
static void panneauCompte(float x, float w) {
    Compte c;
    char s[200];
    compteLire(&c);
    texte(x, 118, 40, CLAIR, w, _T("Compte Microsoft"));
    if(c.etat == COMPTE_CODE) {
        int cote = qrCote = qrFaire(c.adresse, qr);       
        paragraphe(x, 184, 28, CLAIR, w, 2, _T("Sur un téléphone ou un ordinateur, ouvrez cette adresse et tapez le code :"));
        texte(x, 262, 28, VERT, w, c.adresse);
        rect(x, 312, 330, 84, FOND); centre(x + 165, 328, 52, CLAIR, 310, c.code);
        if(cote) dessinerQr(x + 360, 306, 200);
        snprintf(s, sizeof(s), _T("Encore %d min"), (c.reste + 59) / 60);
        texte(x, 414, 24, GRIS, 330, s);
        return;
    }
    if(c.etat == COMPTE_PRET || (!compteManque() && c.etat == COMPTE_ECHEC)) {
        rect(x, 184, 8, 48, VERT); texte(x + 24, 190, 34, CLAIR, w - 24, c.nom);
        paragraphe(x, 260, 26, GRIS, w, 3, _T("Le joueur 1 peut rejoindre les serveurs en ligne sous ce nom."));
        return;
    }
    if(c.etat == COMPTE_DEMANDE || c.etat == COMPTE_VERIFIE) { paragraphe(x, 184, 28, CLAIR, w, 2, _T("Connexion...")); return; }
    paragraphe(x, 184, 28, CLAIR, w, 3, _T("Connectez une fois un compte Microsoft qui possède Minecraft Java pour jouer."));
    paragraphe(x, 310, 24, GRIS, w, 2, _T("Votre mot de passe n'est jamais tapé sur la console."));
    if(c.etat == COMPTE_ECHEC) paragraphe(x, 400, 26, ROUGE, w, 3, c.erreur);
}
