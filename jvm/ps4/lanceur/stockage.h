/* Ce qui occupe le disque, et le ménage sans risque. Sans affichage. racine : /data/mcps4. Aucun lien symbolique n'est
 * suivi. Appelable d'un fil de fond ; *arret (ou NULL) passé à 1 abandonne. */
#ifndef STOCKAGE_H
#define STOCKAGE_H
#define STOCKAGE_INSTANCES 64
typedef struct { char id[128]; long long total, mondes, mods, shaders, packs; } StockageInstance;
typedef struct {
    long long libre, total;             /* du disque ; -1 : la console ne le dit pas */
    long long jeu, assets;              /* bibliothèques ; sons, langues et textures */
    long long instances;                /* toutes, y compris celles au-delà de la liste */
    long long journaux, temporaires;    /* journaux et rapports ; fichiers inachevés et images gardées */
    long long autres;                   /* programmes, catalogue, réglages */
    int ninstances; StockageInstance inst[STOCKAGE_INSTANCES];      /* les plus grosses d'abord */
} StockageVue;
int stockageMesurer(const char *racine, StockageVue *v, volatile int *arret);       /* 0 ou -1 */
/* Le ménage ne touche jamais aux instances ni aux mondes. MENAGE_JEU (bibliothèques et assets, retéléchargés au prochain
 * lancement) n'est proposé que sans aucune instance : sinon on ne sait pas à coup sûr ce qui sert encore. */
enum { MENAGE_JOURNAUX, MENAGE_TEMPORAIRES, MENAGE_JEU, MENAGE_NB };
/* Octets qui seraient libérés, et nombre de fichiers (ou NULL). Rien n'est effacé. -1 : pas proposé. */
long long stockagePrevoir(const char *racine, int quoi, int *fichiers, volatile int *arret);
/* Efface ce que stockagePrevoir annonce ; octets libérés, -1 : pas proposé. Seulement quand rien ne se télécharge. */
long long stockageVider(const char *racine, int quoi, int *fichiers, volatile int *arret);
#endif
