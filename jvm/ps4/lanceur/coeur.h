/* Coeur du launcher : catalogue de Prism, instances au format de Prism, téléchargements, Modrinth. Sans affichage. */
#ifndef COEUR_H
#define COEUR_H
#include <stdlib.h>
#include <string.h>
#include "json.h"
#define META "https://meta.prismlauncher.org/v1"

/* Une entrée de liste, pour l'écran. projet, auteur, icone et installe (1 actif, 2 éteint) : pour les mods et modpacks. */
typedef struct { char nom[128], detail[160], id[128]; int extra; char projet[24], auteur[40], icone[200]; int installe; } Ligne;
/* La fiche d'un mod ou d'un modpack. Rien n'y est propre à Modrinth : une autre source (CurseForge, avec sa propre clé) la remplirait de même. */
#define VUES_MAX 12
#define DEPS_MAX 10
typedef struct { char url[200], brute[200], titre[100]; } Vue;
typedef struct {
    int pack;
    char projet[24], titre[128], auteur[40], resume[300], icone[200], entete[200];
    char *texte;                        /* description, voir texteReduire ; à rendre par ficheLiberer */
    long telechargements, abonnes;
    char creee[11], maj[11], categories[200], licence[120], cote[120], minecraft[240], chargeurs[100];
    Vue vues[VUES_MAX]; int nvues;
    int compatible;                     /* 1 : une version convient à l'instance (au launcher, pour un modpack) ; -1 : pas pu le savoir */
    char version[96], fichier[160], date[11]; long taille;
    char vid[24], vmc[16], vch[24];     /* la version proposée : identifiant Modrinth, Minecraft et chargeur */
    int ndeps; char deps[DEPS_MAX][64], depsProjet[DEPS_MAX][24]; int depsInstalle[DEPS_MAX];
    int installe; char installeFichier[200];
    char alerte[320];                   /* problème connu sur PS4 ; vide : pas testé */
} Fiche;
/* 26.2 charge FreeType au démarrage, et 26.3 remplace GLFW par SDL : notre LWJGL n'a ni l'un ni l'autre, la version ne peut pas
 * démarrer. À retirer quand ils y seront. */
static inline int mcImpossible(const char *mc) { const char *p = strchr(mc, '.'); int a = atoi(mc); return a > 26 || (a == 26 && p != NULL && atoi(p + 1) >= 2); }
typedef struct { volatile long octets, attendus; volatile int faits, total, echecs; volatile int arret; char etape[192], erreur[400]; } Avance;
extern Avance avance;

int coeurInit(const char *dossier);         /* dossier/{meta,libraries,assets,instances,ps4} */
/* Versions de Minecraft jouables avec le Java 8 et l'affichage actuels (LWJGL 2). extra : 1 si essayée. Renvoie le nombre. */
int versionsMinecraft(Ligne *l, int max);
/* uid : net.minecraftforge, net.fabricmc.fabric-loader... Les plus récentes d'abord ; extra : 1 si recommandée. */
int versionsChargeur(const char *uid, const char *minecraft, Ligne *l, int max);
int instances(Ligne *l, int max);           /* id : dossier, detail : « 1.8.9, Forge ... » */
int duoPossible(const char *mc, const char *ch);     /* écran partagé : cette version sait-elle le faire ? */
int duoActif(const char *id, const char *ch);
void duoRegler(const char *id, int actif);
int duoDefaut(void);                    /* ... pour les instances sans choix */
void duoDefautRegler(int actif);
int instanceCreer(const char *nom, const char *minecraft, const char *uid, const char *version, char *id, int max);
/* Efface le dossier instances/id et son contenu, sans suivre de lien symbolique. */
int instanceSupprimer(const char *id);
/* Télécharge ce qui manque et écrit le fichier d'options pour runJava. */
int instancePreparer(const char *id, const char *joueur, char *args, int max);
/* tri : TRI_*. categorie : nom de Modrinth, ou vide. extra : téléchargements. */
enum { TRI_TELECHARGEMENTS, TRI_PERTINENCE, TRI_RECENTS, TRI_NB };
int modsChercher(const char *id, const char *texte, int tri, const char *categorie, int debut, Ligne *l, int max);
/* Reconnaît les jars de l'instance par leur empreinte (réseau ; sans lui, ce qui est déjà connu reste). */
void modsIdentifier(const char *id);
/* Marque dans une liste ceux que l'instance a déjà, d'après ce qui est connu. */
void modsMarquer(const char *id, Ligne *l, int n);
int modRetirer(const char *id, const char *fichier);
/* instance NULL : un modpack. auteur : NULL ou vide pour le demander. */
int ficheChercher(const char *instance, const char *projet, const char *auteur, Fiche *f);
void ficheLiberer(Fiche *f);
int modInstaller(const char *id, const char *projet);       /* avec ses dépendances obligatoires */
int modsPresents(const char *id, Ligne *l, int max);        /* extra : 1 actif, 0 éteint */
int modBasculer(const char *id, const char *fichier);      /* actif <-> éteint */
int packsChercher(const char *texte, int tri, const char *categorie, int debut, Ligne *l, int max);      /* modpacks Modrinth */
int packInstaller(const char *projet, const char *titre, char *id, int max);     /* crée une instance */

/* ---- contenu d'une instance (contenu.c) ----
 * Trois sortes : les mods (dossier mods), les shaders (shaderpacks) et les packs de ressources (resourcepacks). Les deux
 * dernières sont des .zip ; éteindre ajoute « .disabled ». Elles se choisissent ensuite dans les options du jeu. */
enum { CONTENU_MODS, CONTENU_SHADERS, CONTENU_RESSOURCES, CONTENU_NB };
int contenuPermis(const char *id, int quoi);           /* 0 : cette instance n'a pas cette section (mods et shaders sans chargeur) */
int contenuChercher(const char *id, int quoi, const char *texte, int tri, const char *categorie, int debut, Ligne *l, int max);
int contenuInstaller(const char *id, int quoi, const char *projet);
void contenuIdentifier(const char *id, int quoi);
int contenuPresents(const char *id, int quoi, Ligne *l, int max);
int contenuBasculer(const char *id, int quoi, const char *fichier);
int contenuRetirer(const char *id, int quoi, const char *fichier);
int ficheContenu(const char *id, int quoi, const char *projet, const char *auteur, Fiche *f);
/* Projet et version Modrinth des fichiers actifs d'une sorte, pour le rapport de compatibilité ; *hors : d'autres ne sont pas
 * reconnus. Renvoie le nombre. Sans réseau, sûre depuis un fil de fond. */
int contenuReferences(const char *id, int quoi, char (*projet)[24], char (*version)[24], int max, int *hors);
/* Mises à jour pour le même Minecraft et le même chargeur. -1 : pas pu le savoir. */
typedef struct { char fichier[128], nom[100], projet[24], ancienne[48], nouvelle[48]; long taille; } MiseAJour;
int contenuMisesAJour(const char *id, int quoi, MiseAJour *m, int max);
/* fichier NULL : toutes. Renvoie le nombre faites ; -1 si l'une a échoué (l'ancien fichier reste alors en place). */
int contenuMettreAJour(const char *id, int quoi, const char *fichier);
/* Vérification des mods, les plus graves d'abord. gravite : 2 le jeu risque de ne pas démarrer, 1 à surveiller.
 * reparable : « tout réparer » s'en charge. cibleFichier : l'autre fichier en cause. horsLigne (ou NULL) : 1 sans Modrinth. */
enum { PB_MANQUANTE, PB_ETEINTE, PB_INCOMPATIBLE, PB_DOUBLON, PB_CHARGEUR, PB_VERSION };
typedef struct { int sorte, gravite, reparable; char mod[100], fichier[128], cible[100], cibleFichier[128], projet[24], slug[64], texte[240]; } Probleme;
int modsVerifier(const char *id, Probleme *p, int max, int *horsLigne);
/* Installe ce qui manque, rallume ce qui est éteint, ne retire rien. Nombre de réparations ; -1 : il en reste (avance.erreur). */
int modsReparer(const char *id);
enum { SHADERS_AUCUN, SHADERS_OPTIFINE, SHADERS_IRIS, SHADERS_OCULUS };
int shadersChargeur(const char *id);                   /* celui qui est actif dans l'instance */
const char *shadersAvis(int chargeur);                 /* l'avertissement à montrer sur la page des shaders */
#endif
