/* Raccord de LWJGL 3 : ce qu'il croit trouver dans libglfw, libopenal et libGL. */
#ifndef LWJGL3_H
#define LWJGL3_H
#include <stdint.h>
#include "jni.h"
#include "../gl/gl.h"
typedef struct { const char *nom; void *f; } L3Nom;     /* triés */
extern const L3Nom l3_table[]; extern const int l3_table_n;
#define L3(type, nom) type l3_##nom         /* generer.sh les trouve par ce mot, en début de ligne */
void l3Ecran(int t[2]);                     /* largeur et hauteur */
void *l3Fonction(const char *nom);         /* NULL : inconnue */
extern JavaVM *l3_jvm;                      /* « jvm » dans common_tools.c */
#endif
