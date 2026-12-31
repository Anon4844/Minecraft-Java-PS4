/* Petit OpenAL 1.0 : ce que Minecraft demande, mélangé en logiciel. Mêmes noms et mêmes constantes qu'OpenAL. */
#ifndef SON_H
#define SON_H
#include <stdint.h>
#define SON_HZ 48000
#define SON_BLOC 512            /* 10,7 ms */
#define SON_VOIX 64
void sonMelanger(int16_t *sortie, int n);       /* n échantillons stéréo ; appelé par le fil de sortie */
void sonTaire(void);                            /* arrête et oublie toutes les voix */
int  sonErreur(void);
void sonGenSources(int n, int *ids);    void sonDeleteSources(int n, const int *ids);   int sonIsSource(int id);
void sonGenBuffers(int n, int *ids);    void sonDeleteBuffers(int n, const int *ids);   int sonIsBuffer(int id);
void sonBufferData(int id, int format, const void *d, int octets, int hz);
int  sonGetBuffer(int id, int quoi);
void sonSourcefv(int id, int quoi, const float *v, int n);
void sonSourcei(int id, int quoi, int v);
float sonGetSource(int id, int quoi);
void sonEtat(int id, int etat);                 /* 0x1011 rembobiner, 0x1012 jouer, 0x1013 pause, 0x1014 arrêter */
void sonQueue(int id, int n, const int *b);     void sonUnqueue(int id, int n, int *b);
void sonListener(int quoi, const float *v);
void sonModele(int m);
void sonModeleVoix(int id, int m);              /* pour une seule voix, 0 : aucun */
/* contextes : chacun sa position d'écoute, son volume et ses voix */
int  sonContexte(void);    void sonFinContexte(int c);     int sonChoisir(int c, int fil);     int sonCourant(int fil);
/* extension EFX : filtres et réverbérations */
enum { SON_EFFET, SON_FILTRE, SON_PIECE };
void sonGenEfx(int genre, int n, int *ids);     void sonDeleteEfx(int genre, int n, const int *ids);     int sonIsEfx(int genre, int id);
void sonEfx(int genre, int id, int quoi, float v);      float sonGetEfx(int genre, int id, int quoi);
void sonEnvoi(int id, int piece, int envoi, int filtre);
/* son_ps4.c */
int  sonOuvrir(void);                           /* démarre la sortie ; 0 : prête */
#endif
