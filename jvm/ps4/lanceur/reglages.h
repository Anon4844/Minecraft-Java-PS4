/* Les réglages avancés d'une instance : moteur graphique, mémoire, plugins GoldHEN.
 * Gardés dans racine/instances/<instance>/atelier.cfg (« clé=valeur » ; racine : le dossier du launcher). */
#ifndef REGLAGES_H
#define REGLAGES_H
#include <stddef.h>
enum { MOTEUR_AUTO, MOTEUR_ATELIER, MOTEUR_MESA, MOTEUR_NB };
typedef struct {
    int moteur;
    int memoire;            /* Mo, 0 : automatique */
    int plugins;            /* 0 : comme les réglages généraux, 1 : choix propre à l'instance */
} Reglages;
void reglagesLire(const char *racine, const char *instance, Reglages *r);        /* valeurs automatiques si absent ou illisible */
int reglagesEcrire(const char *racine, const char *instance, const Reglages *r); /* 0 ou -1 */
int reglagesMoteurPermis(const char *mc, int moteur);     /* 1 : ce moteur existe pour cette version */
int reglagesMemoire(int actuelle, int sens);              /* valeur voisine permise : 0, 768, 1024, 1536, 2048 */
/* Écrit dans o la ligne « -Dps4.gl=... » utile (ou rien) ; renvoie la mémoire à utiliser. */
int reglagesLignes(const char *racine, const char *instance, const char *mc, int memoireAuto, char *o, size_t max);

#define PLUGINS_MAX 16
typedef struct {
    char fichier[128], nom[64];
    int actif;              /* pour cette instance */
    int partout;            /* dans [default] : pas à nous */
} Plugin;
/* data : ce qui précède /data (vide sur console). Renvoie le nombre ; -1 : plugins.ini illisible. */
int reglagesPlugins(const char *racine, const char *data, const char *instance, Plugin *p, int max);
/* Passe l'instance en choix propre. plugins.ini n'est pas touché avant de jouer. 0, sinon -1 et la raison. */
int reglagesPluginBasculer(const char *racine, const char *data, const char *instance, const char *fichier, char *erreur, int max);
/* Avant de jouer. 0 : déjà bon ; 1 : plugins.ini changé, l'application doit être rouverte ; -1 : erreur. */
int reglagesPluginsAppliquer(const char *racine, const char *data, const char *instance, char *erreur, int max);
#endif
