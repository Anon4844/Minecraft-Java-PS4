/* Les réglages du jeu (options.txt d'une instance), lus et changés sans lancer le jeu. Sans affichage. */
#ifndef OPTIONS_JEU_H
#define OPTIONS_JEU_H
#define OPTIONS_JEU_MAX 40
enum { OPT_IMAGE, OPT_SON, OPT_CONFORT, OPT_GROUPES };
/* nom et detail : phrases fixes, à passer à _T() ; valeur : ce qu'on montre ; traduire : valeur est aussi une phrase à passer à _T().
 * permis : 1, on peut reculer (-1) ; 2, on peut avancer (+1) ; 0, rien à changer. */
typedef struct { char cle[32]; const char *nom, *detail; int groupe; char valeur[32]; int traduire; int permis; } OptionJeu;
/* racine : le dossier qui contient instances/ ; mc : la version de Minecraft de l'instance. */
int optionsJeuLire(const char *racine, const char *instance, const char *mc, OptionJeu *o, int max);   /* nombre ; 0 si rien */
int optionsJeuChanger(const char *racine, const char *instance, const char *mc, const char *cle, int sens);  /* +1 ou -1 ; 0 ou -1 */
int optionsJeuConseillees(const char *racine, const char *instance, const char *mc);   /* remet les valeurs conseillées sur PS4 ; 0 ou -1 */
#endif
