/* GnmScale : greffon GoldHEN d'un autre développeur, que l'utilisateur installe lui-même. Le launcher ne fait que constater
 * son installation et ajouter ou retirer sa ligne pour cette application dans /data/GoldHEN/plugins.ini. */
#ifndef GREFFON_H
#define GREFFON_H
#define GREFFON_APPLI "MCPS00189"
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
#endif
