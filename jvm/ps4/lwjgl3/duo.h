/* Écran partagé des versions 1.13 et plus (duo.c). Les variables d'un fichier placées entre DUO et DUO_FIN existent une fois par joueur :
 * elles vont dans une section à part, rangée et remise à chaque changement de joueur. Tout le reste est commun aux deux. */
#ifndef DUO_H
#define DUO_H
#define DUO _Pragma("clang section bss=\"duo_vide\" data=\"duo_plein\"")
#define DUO_FIN _Pragma("clang section bss=\"\" data=\"\"")
extern __thread int l3_moi __attribute__((tls_model("local-exec")));      /* 0 : seul ou à gauche ; 1 : à droite */
void duoPret(void);                     /* au chargement de LWJGL, avant toute fenêtre */
void duoEntrer(void);                   /* glfwInit : le fil du second attend d'avoir la main */
int duoFenetre(void);                   /* le second ouvre sa fenêtre : l'écran se partage */
int duoLargeur(void);                   /* celle de la fenêtre de ce joueur */
int duoMontrer(void);                   /* fin d'image ; 0 : personne d'autre, à l'appelant de montrer */
void duoFini(void);                     /* le jeu du second s'arrête : ne revient pas */
#endif
