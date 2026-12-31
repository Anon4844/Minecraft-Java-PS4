/* Clavier de la PS4 : libSceImeDialog, chargée au premier emploi pour ne rien coûter à qui n'écrit pas.
 * Les fonctions sont cherchées par leur nom : un système ou un émulateur qui ne les a pas ne gêne pas le démarrage. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "jni.h"
#include "ime.h"

int sceKernelLoadStartModule(const char *nom, size_t n, const void *a, unsigned drapeaux, void *o, int *r);
int sceKernelDlsym(int module, const char *nom, void **adresse);
const char *sceKernelGetFsSandboxRandomWord(void);
uint64_t sceKernelGetProcessTime(void);
int padUtilisateur(int joueur);

typedef struct {
    int user, type; uint64_t langues; int entree, methode; void *filtre; unsigned option, max; uint16_t *texte;
    float x, y; int alignX, alignY; const uint16_t *exemple, *titre; char reserve[16];
} Demande;
typedef struct { int fin; char reserve[12]; } Reponse;
static int (*commun)(void), (*initier)(const Demande *, void *), (*etat)(void), (*resultat)(Reponse *), (*finir)(void);
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static uint16_t saisi[IME_MAX + 1];
static int a_qui = -1, vide, essai = -1;
static uint64_t depuis;
static char *simulation;                    /* -Dps4.clavier.essai=TEXTE : le système répond ce texte (essais) */

static int charger(const char *nom) {
    char f[128];
    int h, r = 0;
    snprintf(f, sizeof(f), "/%s/common/lib/%s", sceKernelGetFsSandboxRandomWord(), nom);
    if((h = sceKernelLoadStartModule(f, 0, NULL, 0, NULL, &r)) < 0) {
        snprintf(f, sizeof(f), "/system/common/lib/%s", nom);
        h = sceKernelLoadStartModule(f, 0, NULL, 0, NULL, &r);
    }
    if(h < 0) printf("clavier: %s refusee 0x%x\n", nom, h);
    return h;
}
static void *fonction(int module, const char *nom) {
    void *f = NULL;
    if(module < 0 || sceKernelDlsym(module, nom, &f) != 0) return NULL;
    return f;
}
static int preparer(void) {
    int d, c, r;
    if(essai >= 0) return essai;
    essai = 0;
    c = charger("libSceCommonDialog.sprx"); charger("libSceIme.sprx"); d = charger("libSceImeDialog.sprx");
    commun = fonction(c, "sceCommonDialogInitialize");
    initier = fonction(d, "sceImeDialogInit"); etat = fonction(d, "sceImeDialogGetStatus"); resultat = fonction(d, "sceImeDialogGetResult"); finir = fonction(d, "sceImeDialogTerm");
    if(!initier || !etat || !resultat || !finir) { printf("clavier: celui du systeme est absent, le notre le remplace\n"); return 0; }
    r = commun ? commun() : -1;             /* une erreur « déjà fait » est sans suite */
    printf("clavier: systeme pret, dialogues 0x%x\n", r);
    return essai = 1;
}
static void clore(void) { if(simulation == NULL) finir(); a_qui = -1; }

int imeOuvrir(int joueur, const uint16_t *texte, int max, int options) {
    static const uint16_t rien[1] = { 0 };
    Demande p;
    int i, r = -1;
    pthread_mutex_lock(&verrou);
    if(a_qui < 0 && (simulation != NULL || preparer())) {
        if(max <= 0 || max > IME_MAX) max = IME_MAX;
        for(i = 0; i < max && texte != NULL && texte[i]; i++) saisi[i] = texte[i];
        saisi[i] = 0;
        memset(&p, 0, sizeof(p));
        p.user = padUtilisateur(joueur); p.entree = options & IME_ENVOYER ? 1 : 0; p.option = options & IME_LIGNES ? 1 : 0;
        p.max = max; p.texte = saisi; p.exemple = rien; p.titre = rien;
        p.x = 960; p.y = 540; p.alignX = 1; p.alignY = 1;
        r = simulation != NULL ? 0 : initier(&p, NULL);
        if(r != 0) { finir(); r = initier(&p, NULL); }      /* un reste de la fois d'avant */
        if(r == 0) { a_qui = joueur; vide = 0; depuis = sceKernelGetProcessTime(); }
        printf("clavier: ouverture 0x%x, joueur %d\n", r, joueur + 1);
    }
    pthread_mutex_unlock(&verrou);
    return r;
}
int imeEtat(int joueur, const uint16_t **texte) {
    int s, q = IME_RIEN;
    Reponse o;
    pthread_mutex_lock(&verrou);
    if(a_qui == joueur) {
        q = IME_OUVERT;
        if(simulation != NULL) {
            if(sceKernelGetProcessTime() - depuis > 1500000) {
                int i = 0;
                for(const char *t = simulation; *t && i < IME_MAX; t++) saisi[i++] = (unsigned char)*t;
                saisi[i] = 0; q = IME_VALIDE; clore();
            }
        } else if((s = etat()) == 2) {
            memset(&o, 0, sizeof(o));
            s = resultat(&o); q = s == 0 && o.fin == 0 ? IME_VALIDE : IME_ANNULE;
            clore();
        } else if(s == 1) vide = 0;
        else if(++vide > 300) { q = IME_ANNULE; clore(); }      /* le système a lâché sans répondre */
        if(q == IME_VALIDE) saisi[IME_MAX] = 0;
    }
    pthread_mutex_unlock(&verrou);
    if(texte != NULL) *texte = saisi;
    return q;
}
void imeSimuler(const char *texte) { if(simulation == NULL && texte[0]) simulation = strdup(texte); }

/* Pour LWJGL 2 : ouvre (0 : fait), et lit : null s'il est ouvert ou fermé, « + » et le texte s'il est validé, « - » s'il est annulé. */
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_Manette_nIme(JNIEnv *e, jclass c, jint joueur, jstring texte, jint max, jint options, jstring simule) {
    uint16_t t[IME_MAX + 1];
    int n = (*e)->GetStringLength(e, texte);
    if(simule != NULL) { const char *s = (*e)->GetStringUTFChars(e, simule, NULL); if(s) { imeSimuler(s); (*e)->ReleaseStringUTFChars(e, simule, s); } }
    if(n > IME_MAX) n = IME_MAX;
    (*e)->GetStringRegion(e, texte, 0, n, t); t[n] = 0;
    return imeOuvrir(joueur, t, max, options);
}
JNIEXPORT jstring JNICALL Java_org_lwjgl_opengl_Manette_nImeLire(JNIEnv *e, jclass c, jint joueur) {
    const uint16_t *t;
    uint16_t o[IME_MAX + 2];
    int n = 0, q = imeEtat(joueur, &t);
    if(q != IME_VALIDE && q != IME_ANNULE) return NULL;
    o[n++] = q == IME_VALIDE ? '+' : '-';
    if(q == IME_VALIDE) while(n <= IME_MAX && t[n - 1]) { o[n] = t[n - 1]; n++; }
    return (*e)->NewString(e, o, n);
}

/* ---- choix du compte du joueur 2 : la fenêtre du système « qui utilise cette manette ? » ----
 * Demande de 64 octets sans en-tête commun ; format lu dans la bibliothèque et vérifié sur console (14.00). */
typedef struct { int taille, mode, users[4], autres[4], pour, reserve[5]; } Compte;
static int (*c_ouvrir)(const Compte *), (*c_etat)(void), (*c_resultat)(int *), (*c_finir)(void), (*c_fermer)(void);
static int compte_essai = -1, compte_ouvert;
static int compteOuvrir(void) {
    static int (*debut)(void);
    int r = -1;
    Compte p = { sizeof(p), 0, { -1, -1, -1, -1 }, { -1, -1, -1, -1 }, -1, { 0 } };
    pthread_mutex_lock(&verrou);
    if(a_qui < 0 && !compte_ouvert && simulation == NULL && preparer()) {
        if(compte_essai < 0) {
            int m = charger("libSceLoginDialog.sprx");
            debut = fonction(m, "sceLoginDialogInitialize"); c_ouvrir = fonction(m, "sceLoginDialogOpen"); c_etat = fonction(m, "sceLoginDialogUpdateStatus");
            c_resultat = fonction(m, "sceLoginDialogGetResult"); c_finir = fonction(m, "sceLoginDialogTerminate");
            c_fermer = fonction(m, "sceLoginDialogClose");
            compte_essai = debut && c_ouvrir && c_etat && c_resultat && c_finir;
        }
        if(compte_essai == 1) {
            debut();                /* refermée après chaque emploi : la fois suivante repart de zéro */
            if((r = c_ouvrir(&p)) != 0) c_finir(); else compte_ouvert = 1;
        }
        printf("compte: ouverture 0x%x\n", r);
    }
    pthread_mutex_unlock(&verrou);
    return r;
}
/* 0 : encore ouvert ; 1 : fini, quel que soit le choix (padRelire retrouvera la manette et son utilisateur) */
static int compteFini(void) {
    int r[8] = { 1, -1 }, s, fini = 1;
    pthread_mutex_lock(&verrou);
    if(compte_ouvert) {
        s = c_etat(); fini = s != 2;
        if(fini) { c_resultat(r); printf("compte: etat %d, reponse %d, utilisateur %s\n", s, r[0], r[1] == -1 ? "inchange" : "choisi"); c_finir(); compte_ouvert = 0; }
    }
    pthread_mutex_unlock(&verrou);
    return fini;
}
void padRelire(int joueur);
/* op 1 : ouvre (0 : fait) ; 2 : fini ? ; 3 : referme (essais) */
int compteChoisir(int op) {
    int r;
    if(op == 3) return c_fermer ? c_fermer() : -1;
    r = op == 1 ? compteOuvrir() : compteFini();
    if(op == 2 && r) padRelire(1);
    return r;
}
JNIEXPORT jint JNICALL Java_org_lwjgl_opengl_Partage_nCompte(JNIEnv *e, jclass c, jint op) { return compteChoisir(op); }
