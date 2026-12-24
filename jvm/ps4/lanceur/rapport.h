/* Rapport de plantage à partager : un seul texte, nettoyé de ce qui désigne une personne. Sans affichage.
 * Tout peut s'appeler d'un fil de fond ; *arret (ou NULL) passé à 1 abandonne. racine : /data/mcps4.
 * Un Rapport par demande, mis à zéro avant rapportComposer ; chaque fonction y note son résultat ou son erreur. */
#ifndef RAPPORT_H
#define RAPPORT_H
#define RAPPORT_MAXI (1 << 20)
enum { CAUSE_INCONNUE, CAUSE_MEMOIRE, CAUSE_DOUBLON, CAUSE_MANQUANT, CAUSE_JAVA, CAUSE_FICHIERS, CAUSE_SHADER, CAUSE_PROGRAMME, CAUSE_NB };
/* La cause en une phrase, en français : à passer à _T() une fois traduite. */
extern const char *const rapport_causes[CAUSE_NB];
typedef struct {
    int cause, plantage;            /* plantage : un rapport de Minecraft ou du programme a été trouvé */
    char instance[128];
    char fichier[300];              /* rapportEnregistrer */
    char usb[300];                  /* rapportCopierUsb */
    char lien[80];                  /* rapportEnvoyer : https://mclo.gs/... ; qrFaire(lien, ...) pour le code */
    char erreur[320];
} Rapport;
/* Le texte, à libérer. instance NULL : celle du dernier lancement. NULL : erreur ou abandon. */
char *rapportComposer(const char *racine, const char *instance, Rapport *r, volatile int *arret);
/* 0 ou -1. Dans racine/rapports/ (les dix derniers sont gardés). */
int rapportEnregistrer(const char *racine, const char *texte, Rapport *r);
int rapportUsbPresente(void);       /* numéro de la première clé, -1 sans clé */
int rapportCopierUsb(const char *texte, Rapport *r);
/* Publie sur mclo.gs : à n'appeler QU'APRÈS la demande ET la confirmation de la personne. 0 ou -1.
 * L'abandon n'est plus sûr une fois le texte parti : le lien est alors rendu quand même. */
int rapportEnvoyer(const char *texte, Rapport *r, volatile int *arret);
int rapportPermis(const char *url);         /* filtre de l'envoi : api.mclo.gs seul */
/* Copie nettoyée (adresses, noms, jetons, courriels, uuid), à libérer. noms : ceux qu'on connaît, en plus de ceux du texte. */
char *rapportNettoyer(const char *texte, const char *const *noms, int nnoms);
#endif
