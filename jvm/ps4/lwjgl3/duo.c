/* Écran partagé des versions 1.13 et plus : deux jeux dans la même machine Java, chacun avec ses classes (ps4.Duo3) et son fil.
 * Un seul dessine à la fois et passe la main à la fin de son image. Le second jeu ne se charge que si quelqu'un le demande. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lwjgl3.h"
#include "duo.h"
#include "../gfx/gfx.h"
#define PLEIN 1280
#define HAUT_ 720
extern char __start_duo_vide[] __attribute__((visibility("hidden"))), __stop_duo_vide[] __attribute__((visibility("hidden")));
extern char __start_duo_plein[] __attribute__((visibility("hidden"))), __stop_duo_plein[] __attribute__((visibility("hidden")));
int padLireJoueur(int joueur, int v[5]); void padDrawPointer(int joueur, int x, int w, int h); void padMessage(const char *t); int compteChoisir(int op);
uint64_t sceKernelGetProcessTime(void);

__thread int l3_moi __attribute__((tls_model("local-exec")));
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t passe = PTHREAD_COND_INITIALIZER;
static int tour, veut, partage, vivant, revenir;
static struct { char *vide, *plein; int muet, tex; } garde[2];
static enum { RIEN, CHARGE, DEUX, DORT, PARTI } etat;

void duoPret(void) {
    size_t a = __stop_duo_vide - __start_duo_vide, b = __stop_duo_plein - __start_duo_plein; int j;
    if(garde[0].vide) return;
    for(j = 0; j < 2; j++) { garde[j].vide = calloc(1, a + 1); garde[j].plein = malloc(b + 1); }
    memcpy(garde[1].vide, __start_duo_vide, a); memcpy(garde[1].plein, __start_duo_plein, b);       /* le second part de l'état neuf */
}
static void placer(void) {
#ifndef PS4_MESA
    if(partage) glZone(tour * PLEIN / 2, 0, PLEIN / 2, HAUT_); else glZone(0, 0, 0, 0);
    glCacher(tour == 1 && !partage);
#endif
}
static void donner(int a) {
    size_t v = __stop_duo_vide - __start_duo_vide, p = __stop_duo_plein - __start_duo_plein;
    memcpy(garde[tour].vide, __start_duo_vide, v); memcpy(garde[tour].plein, __start_duo_plein, p);
    memcpy(__start_duo_vide, garde[a].vide, v); memcpy(__start_duo_plein, garde[a].plein, p);
    garde[tour].muet = gl_muet; garde[tour].tex = gl_tex_ecran; gl_muet = garde[a].muet; gl_tex_ecran = garde[a].tex;
#ifndef PS4_MESA
    glJoueur(tour, a);
#endif
    tour = a; placer(); pthread_cond_broadcast(&passe);
}
static void attendre(int j) { while(tour != j) pthread_cond_wait(&passe, &verrou); }

/* ps4.Duo3, dans les classes de ce joueur : 0 absente ou en échec */
static int java(const char *nom) {
    JNIEnv *e = NULL; jclass c; jmethodID m; int r = 0;
    if(!l3_jvm || (*l3_jvm)->GetEnv(l3_jvm, (void **)&e, 0x00010006) != 0) return 0;
    if((c = (*e)->FindClass(e, "ps4/Duo3")) != NULL) { if((m = (*e)->GetStaticMethodID(e, c, nom, "()I")) != NULL) r = (*e)->CallStaticIntMethod(e, c, m); }
    if((*e)->ExceptionCheck(e)) { (*e)->ExceptionClear(e); r = 0; }
    if(c) (*e)->DeleteLocalRef(e, c);
    return r;
}
void l3_rappels_un(JNIEnv *e, jclass c, jobjectArray m, jlong a); void l3_rappels_deux(JNIEnv *e, jclass c, jobjectArray m, jlong a);
JNIEXPORT void JNICALL Java_org_lwjgl_system_Callback_getNativeCallbacks(JNIEnv *e, jclass c, jobjectArray m, jlong a) {
    if(java("joueur") == 1) l3_rappels_deux(e, c, m, a); else l3_rappels_un(e, c, m, a);
}
void duoEntrer(void) {
    if(l3_moi || java("joueur") != 1) return;
    l3_moi = 1;
    pthread_mutex_lock(&verrou); veut = 1; attendre(1); pthread_mutex_unlock(&verrou);
}
int duoFenetre(void) {
    if(l3_moi != 1) return 0;
#ifndef PS4_MESA
    glNeuf(PLEIN / 2, HAUT_);
#endif
    vivant = partage = 1; etat = DEUX; placer();
    printf("duo: fenetre du joueur 2\n");
    return 1;
}
int duoLargeur(void) { return partage || l3_moi ? PLEIN / 2 : PLEIN; }
void duoFini(void) {
    if(l3_moi != 1) return;
    printf("duo: le jeu du joueur 2 s'arrete\n");
    pthread_mutex_lock(&verrou);
    vivant = veut = partage = 0; etat = PARTI;
    if(tour == 1) donner(0);
    for(;;) pthread_cond_wait(&passe, &verrou);      /* le jeu finirait par arrêter toute la machine Java */
}

/* Ce que dit la console au joueur 1, dans les langues que notre petit dessin de lettres sait écrire. */
enum { M_MANETTE, M_ARRIVE, M_ECHEC };
static const char *phrase(int n) {
    static const char *const t[][4] = {
        { "en", "Player 2: turn on your controller and press OPTIONS", "Player 2 is coming...", "Player 2: the world could not be opened" },
        { "fr", "Joueur 2 : allume ta manette et appuie sur OPTIONS", "Le joueur 2 arrive...", "Joueur 2 : le monde n'a pas pu s'ouvrir" },
        { "es", "Jugador 2: enciende tu mando y pulsa OPTIONS", "El jugador 2 llega...", "Jugador 2: no se pudo abrir el mundo" },
        { "de", "Spieler 2: Controller einschalten, OPTIONS drücken", "Spieler 2 kommt...", "Spieler 2: Welt konnte nicht geöffnet werden" },
        { "it", "Giocatore 2: accendi il controller e premi OPTIONS", "Il giocatore 2 arriva...", "Giocatore 2: impossibile aprire il mondo" },
        { "pt", "Jogador 2: ligue o controle e aperte OPTIONS", "O jogador 2 está chegando...", "Jogador 2: não foi possível abrir o mundo" } };
    static int l = -1; int i;
    if(l < 0) { int c = java("langue"); for(l = i = 0; i < 6; i++) if(c == (t[i][0][0] << 8 | t[i][0][1])) l = i; }
    return t[l][n + 1];
}
/* À chaque image du joueur 1, avant de passer la main. */
static void surveiller(void) {
    static int images, monde, avant = -1, compte, essai = -1; static uint64_t depuis, message, seul, attend;
    uint64_t t = sceKernelGetProcessTime(); int v[5], la, b, veutIl = 0;
    if(++images % 15 == 0) {
        int m = java("monde");      /* 0 : pas de monde ; sinon le nombre de joueurs reliés ; -1 : le second jeu est tombé */
        if(m < 0) { if(etat != PARTI) { pthread_mutex_lock(&verrou); vivant = veut = partage = 0; etat = PARTI; placer(); pthread_mutex_unlock(&verrou); } m = 0; }
        if(m > 0 && !monde) { depuis = t; message = t + 12000000; avant = -1; }
        if(m > 1) seul = 0; else if(monde > 1 || (monde && !m)) seul = t;
        if(m != monde) printf("duo: %d joueur(s) dans le monde\n", m);
        monde = m;
    }
    if(essai < 0) essai = java("essai");
    if(etat == DEUX && !monde) seul = seul ? seul : t;
    if(etat == DEUX && seul && t - seul > (essai > 0 ? 60000000 : 2500000)) {       /* il a quitté la partie : le premier reprend tout l'écran */
        printf("duo: le joueur 2 attend\n");
        pthread_mutex_lock(&verrou); partage = 0; etat = DORT; placer(); pthread_mutex_unlock(&verrou);
        seul = 0; depuis = t; message = t + 6000000; avant = -1;
    }
    padMessage(NULL);
    if(etat == CHARGE) { padMessage(phrase(M_ARRIVE)); return; }
    if(!monde || etat == DEUX || etat == PARTI) return;
    if(t < message) padMessage(phrase(M_MANETTE));
    if(compte) {                    /* la fenêtre « choisir un compte » de la console */
        if(compteChoisir(2) == 0) return;
        compte = 0; attend = t; return;
    }
    if(attend) {                    /* le temps que sa manette soit de nouveau lisible */
        if(padLireJoueur(1, v)) { attend = 0; veutIl = 1; } else if(t - attend > 10000000) attend = 0;
    } else if(essai) veutIl = t - depuis > 6000000 && (etat == RIEN || essai > 1);
    else {
        la = padLireJoueur(1, v); b = la ? v[0] & 8 : 0;
        if(la && avant < 0) message = t + 8000000;
        if(la && avant >= 0 && b & ~avant) { if(compteChoisir(1) == 0) compte = 1; else veutIl = 1; }
        avant = la ? b : -1;
    }
    if(!veutIl) return;
    if(etat == RIEN) { if(java("ouvrir") == 1) etat = CHARGE; else { depuis = message = t; padMessage(phrase(M_ECHEC)); } }
    else if(java("revenir")) { pthread_mutex_lock(&verrou); revenir = 1; partage = 1; etat = DEUX; seul = t + 25000000; placer(); pthread_mutex_unlock(&verrou); }
}
int duoMontrer(void) {
    static int actif = -1; int j = l3_moi, r = 0;
    if(actif < 0) actif = java("actif");
    if(!actif) return 0;
    if(j == 0) surveiller();
    pthread_mutex_lock(&verrou);
#ifndef PS4_MESA
    if(partage) padDrawPointer(j, j * PLEIN / 2, PLEIN / 2, HAUT_); else if(j == 0) padDrawPointer(0, 0, PLEIN, HAUT_);
    if(partage && vivant ? j == 1 : j == 0) gfxEnd();
#endif
    if(j == 1 || (vivant && etat == DEUX) || (veut && !vivant)) { donner(1 - j); attendre(j); }
    if(j == 1 && revenir) { revenir = 0; r = 1; }
    pthread_mutex_unlock(&verrou);
    if(j == 1) { static int entre, n; if(!entre && ++n % 15 == 0) entre = java("attendre"); }
    if(r) printf("duo: retour du joueur 2 : %d\n", java("revenir"));
    return 1;
}
