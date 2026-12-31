/* Une réverbération de salle, avec les réglages de l'extension EFX d'OpenAL (« EAX reverb »). */
#ifndef SALLE_H
#define SALLE_H
enum { S_DENSITE, S_DIFFUSION, S_GAIN, S_GAINHF, S_GAINLF, S_DUREE, S_DUREEHF, S_DUREELF, S_PREMIERS, S_PREMIERS_DELAI, S_TARDIF, S_TARDIF_DELAI,
       S_ECHO, S_ECHO_FORCE, S_MODULATION, S_MODULATION_FORCE, S_AIR, S_REFHF, S_REFLF, S_LOIN, S_LIMITE, S_NB };
extern const float salle_bornes[S_NB][3];       /* mini, maxi, au départ */
typedef struct Salle Salle;
Salle *salleNouvelle(void);
void salleRegler(Salle *s, const float *v);     /* S_NB réglages */
/* entree : n échantillons ; ajoute à sortie, en stéréo. entree peut être NULL (plus rien n'entre) ; ne coûte plus rien une fois éteinte. */
void salleMelanger(Salle *s, const float *entree, float *sortie, int n, float volume);
#endif
