/* Clavier de la PS4 (celui du système), pour les champs de texte du jeu. Un seul à la fois, pour l'un ou l'autre joueur. */
#ifndef PS4_IME_H
#define PS4_IME_H
#include <stdint.h>
#define IME_MAX 1024
enum { IME_RIEN, IME_OUVERT, IME_VALIDE, IME_ANNULE };
enum { IME_LIGNES = 1, IME_ENVOYER = 2 };       /* plusieurs lignes ; la touche Entrée dit « Envoyer » */
/* 0 : ouvert. Sinon le système le refuse : à notre clavier (clavier.c) de prendre la suite. */
int imeOuvrir(int joueur, const uint16_t *texte, int max, int options);
/* IME_VALIDE et IME_ANNULE ne sont dits qu'une fois ; texte : UTF-16, valable jusqu'à la prochaine ouverture. */
int imeEtat(int joueur, const uint16_t **texte);
#endif
