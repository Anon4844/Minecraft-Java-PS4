/* Les greffons GoldHEN que l'utilisateur installe lui-même (dont GnmScale, d'un autre développeur). Le launcher ne fait que
 * constater leur installation et ajouter ou retirer leurs lignes pour cette application dans /data/GoldHEN/plugins.ini. */
#ifndef GREFFON_H
#define GREFFON_H
#define GREFFON_APPLI "MCPS00189"
#define GREFFON_DOSSIER "/data/GoldHEN/plugins/"
enum { GREFFON_ABSENT, GREFFON_COUPE, GREFFON_ACTIF };
typedef struct {
    int etat;
    int partout;            /* sa ligne est dans [default] : chargé par toutes les applications, nous n'y touchons pas */
    int pkg;                /* un PKG à son nom attend dans /data/pkg */
    int illisible;          /* plugins.ini présent mais refusé : ni lu ni écrit */
    char fichier[128];      /* nom du .prx trouvé */
} Greffon;
/* racine : devant /data, "" sur la console. */
void greffonLire(const char *racine, Greffon *g);
/* 0, sinon -1 et la raison dans erreur ; plugins.ini est alors resté tel quel. */
int greffonActiver(const char *racine, int actif, char *erreur, int max);

/* ---- pour reglages.c : le même travail, sur n'importe quel .prx du dossier des plugins ---- */
/* Texte à libérer, « » si absent. NULL : illisible, trop gros ou pas du texte. */
char *greffonFichierLire(const char *f, int *present);
int greffonFichierEcrire(const char *f, const char *t);     /* à côté puis renommé ; 0 ou -1 */
char *greffonIniLire(const char *racine, int *present);
/* Copie de secours la première fois, puis écriture. 0, sinon -1 et la raison. */
int greffonIniEcrire(const char *racine, const char *ancien, const char *neuf, int present, char *erreur, int max);
void greffonChercher(const char *t, const char *fichier, int *chezNous, int *partout);
char *greffonRefaire(const char *t, const char *fichier, int actif);     /* nouveau contenu à libérer ; NULL : plus de mémoire */
/* L'état général gardé à part. NULL : pas de fichier, ou abîmé (abimee). */
char *greffonBaseLire(const char *racine, int *abimee);
int greffonBaseContient(const char *base, const char *fichier);
int greffonBaseEcrire(const char *racine, char *const *fichiers, int n);
void greffonBaseOter(const char *racine, int garder);       /* garder : renommé en .abime */
#endif
