/* Compatibilité partagée : niveaux publiés sur le dépôt (compat.json) et rapport que le joueur choisit d'envoyer.
 * Règles : tests/compatibilite/NIVEAUX.md. Rien ne part d'ici : le rapport n'est qu'un lien que le joueur ouvre sur son téléphone.
 * racine : le dossier du launcher (celui de coeurInit). Sans affichage. */
#ifndef PARTAGE_H
#define PARTAGE_H
#include <stddef.h>
#include "compat.h"
#include "https.h"

#define PARTAGE_URL "https://raw.githubusercontent.com/Anon4844/Minecraft-Java-PS4/compat/compat.json"
#define PARTAGE_FORMULAIRE "https://github.com/Anon4844/Minecraft-Java-PS4/issues/new?template=compat.yml&r="
#define PARTAGE_MAXI (512 << 10)        /* compat.json : au-delà, refusé */
#define PARTAGE_MODS 40                 /* mods donnés au rapport ; le lien n'en garde que ce qui tient */
#define PARTAGE_LIEN 521                /* lien et son zéro : QR version 15, correction L */
#define PARTAGE_QR 77

enum { SORTE_VERSION, SORTE_MODPACK, SORTE_MOD, SORTE_SHADER, SORTE_NB };

/* ---- le réglage, désactivé tant que le joueur ne l'a pas allumé ---- */
int partageActif(const char *racine);
int partageRegler(const char *racine, int oui);             /* 0 ou -1 */

/* ---- le rapport ---- */
/* Identifiants Modrinth seuls (8 lettres ou chiffres). Tout autre contenu n'est jamais écrit : le mod compte comme « hors catalogue ». */
typedef struct { char projet[16], version[16]; } PartageRef;
enum { PARTAGE_MOTEUR_INCONNU, PARTAGE_MOTEUR_ATELIER, PARTAGE_MOTEUR_MESA, PARTAGE_MOTEUR_AUTRE };
typedef struct {
    char mc[16], chargeur[32];      /* chargeur : « fabric », « Forge 14.23... », un uid de Prism ; vide sans mods */
    int pro;                        /* PS4 Pro */
    int emulateur;                  /* shadPS4 : compté à part, « on shadPS4 » */
    int ips, minutes;               /* 0 : pas mesuré */
    int plantage;                   /* 0 : aucun ; sinon 1 + CAUSE_... de rapport.h */
    int avis;                       /* 0 : sans ; 1 cassé, 2 gênant ou plante, 3 défauts mineurs, 4 parfait après réglages, 5 parfait */
    int reglages;                   /* le joueur a dû changer des réglages */
    int modifie;                    /* modpack auquel on a ajouté ou retiré des mods */
    int hors;                       /* des mods ou un shader ajoutés à la main : jamais nommés */
    int moteur;                     /* moteur graphique : PARTAGE_MOTEUR_... */
    int plugins;                    /* greffons GoldHEN actifs pour le jeu ; -1 : on ne sait pas (0 affirme « aucun ») */
    int gnmscale;                   /* 1 : GnmScale est parmi eux */
    int eteints;                    /* mods de l'instance qui ne servent pas sur PS4 : le niveau s'arrête à Argent */
    PartageRef pack, shader, mods[PARTAGE_MODS];     /* mods : laisser vide pour un modpack non modifié */
    int nmods;
} PartageRapport;
/* La ligne envoyée. -1 : version de Minecraft refusée ou tampon trop petit. */
int partageLigne(const PartageRapport *r, char *o, size_t max);
int partageLien(const char *ligne, char *o, size_t max);    /* 0 ou -1 */
/* Ce qu'on montre avant le QR code : des phrases (à passer à _T()), puis la ligne exacte. */
enum { PARTAGE_PHRASES = 7 };
extern const char *const partage_phrases[PARTAGE_PHRASES];
void partageTexte(const char *ligne, const char *(*traduire)(const char *), char *o, size_t max);    /* traduire : _T, ou NULL */
/* Le QR code du lien, plus grand que celui de qr.c. m[y * côté + x] : 1 noir. Renvoie le côté, 0 si trop long. */
int partageQr(const char *texte, unsigned char m[PARTAGE_QR * PARTAGE_QR]);

/* ---- la banderole : une seule, sur la page de lancement d'une instance ; rien ne s'ouvre tout seul ---- */
extern const char *const partage_banniere;                /* une ligne, à passer à _T() */
/* Après une partie (avis et reglages à 0). -1 : rien à montrer (réglage éteint, partie trop courte, ou résultat déjà clos). */
int partagePreparer(const char *racine, const char *instance, const PartageRapport *r);
int partagePret(const char *racine, const char *instance, char *ligne, size_t max);     /* 1 : montrer la banderole */
int partageAvis(char *ligne, int avis, int reglages);       /* la réponse du joueur, dans la ligne ; 0 ou -1 */
void partageClos(const char *racine, const char *instance);  /* partagé ou refusé : ne revient que si le résultat change */

/* ---- ce que le launcher sait de la dernière partie ---- */
/* Images par seconde (médiane) et minutes jouées, d'après les lignes « gfx: image » du journal (fichier /data/mcps4/mesurer). */
void partageSeance(const char *journal, int *ips, int *minutes);
/* Le modpack d'une instance : à noter une fois ses fichiers posés ; *modifie dit si ses mods ont changé depuis. */
int partageNoterPack(const char *racine, const char *instance, const char *projet, const char *version);
int partageLirePack(const char *racine, const char *instance, PartageRef *pack, int *modifie);      /* 0 ou -1 */

/* ---- compat.json ---- */
typedef struct {
    int sorte, source, niveau, rapports, ips, ancien, joueur;        /* source : COMPAT_CONSOLE... ; niveau 1 à 5 */
    char projet[16], version[16], mc[16], chargeur[16], lanceur[8], date[11];
    int moteur;                 /* celui de tous les rapports : ATELIER ou MESA ; INCONNU si mélangé ou non dit */
} PartageEntree;
typedef struct { PartageEntree *e; int n; char maj[11]; } PartageBase;
/* 0 ou -1 (illisible : la base reste vide). Une entrée mal formée est sautée, un champ inconnu ignoré. */
int partageLire(char *texte, PartageBase *b);               /* texte : alloué, pris en charge et libéré */
int partageCharger(const char *racine, PartageBase *b);     /* le dernier reçu */
void partageLiberer(PartageBase *b);
int partageGarder(const char *racine, const char *texte);   /* remplace le dernier reçu seulement s'il est valable */
int partageRecevoir(Connexion *c, const char *racine);      /* télécharge puis garde ; 0 ou -1 */
/* Une mesure de l'émulateur ne passe jamais devant une de PS4 ou de la communauté sur la même chose.
 * Ce qu'on sait, par source : o[COMPAT_CONSOLE..COMPAT_EMULATEUR] ; vu[i] : 0 rien, 1 cette version exacte, 2 une autre
 * version du même projet (à annoncer comme telle). Les mesures de compat_table.h servent si compat.json n'en a pas.
 * Renvoie la source à montrer en premier, -1 si rien. */
int partageChercher(const PartageBase *b, int sorte, const char *projet, const char *version, const char *mc, const char *chargeur,
                    PartageEntree o[COMPAT_SOURCES], int vu[COMPAT_SOURCES]);
#endif
