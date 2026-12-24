/* Les langues du launcher. Le français est la source : chaque phrase est sa propre clé, _T("...") rend sa traduction,
 * sinon l'anglais, sinon la phrase. Traductions dans langues/xx.txt, table et police produites par generer_langues.sh. */
#ifndef LANGUES_H
#define LANGUES_H
enum { L_FR, L_EN, L_ES, L_PT_BR, L_PT, L_DE, L_IT, L_NL, L_PL, L_RU, L_UK, L_TR, L_EL, L_CS, L_HU, L_RO, L_SV, L_DA, L_FI, L_NO, L_JA, L_KO, L_ZH_CN, L_ZH_TW, L_AR, L_NB };
const char *_T(const char *fr);
/* systeme : la langue de la console (SCE_SYSTEM_SERVICE_PARAM_ID_LANG) ; le choix gardé dans dossier/langue.txt passe devant. */
void langueInit(const char *dossier, int systeme);
int langueDe(int systeme);                  /* anglais si on ne la connaît pas */
int langue(void);                           /* celle qui s'affiche */
int langueChoisie(void);                    /* -1 : celle de la console */
void langueChoisir(int l);                  /* -1 aussi ; gardé dans langue.txt */
const char *langueNom(int l);               /* dans sa propre écriture */
/* Le code « lang » d'options.txt pour cette version de Minecraft (fr_FR avant la 1.11, fr_fr ensuite). */
void langueMinecraft(const char *mc, char *code, int max);
/* La phrase dans l'ordre où l'écrire de gauche à droite : lettres arabes liées, passages de droite à gauche retournés.
 * Sans lettre arabe, rend s lui-même ; sinon tampon. Aucune allocation. */
const char *langueVisuel(const char *s, char *tampon, int max);
#endif
