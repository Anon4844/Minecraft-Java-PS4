/* Compatibilité mesurée sur de vraies PS4 : une ligne par version et chargeur (tests/compatibilite). */
#ifndef COMPAT_H
#define COMPAT_H
#include <string.h>
#include <strings.h>
/* niveau : 1 Cassé à 5 Platine (tests/compatibilite/NIVEAUX.md) ; ips : images par seconde ; monde : secondes du lancement au jeu ;
 * emulateur : essayée dans shadPS4 seulement, à dire avec COMPAT_SHADPS4 ; joueur : une vraie personne y a joué, sinon c'est un parcours
 * automatique, à dire avec COMPAT_AUTO, et Platine lui est refusé. */
typedef struct { const char *mc, *chargeur; int niveau, joues, ips, monde, emulateur, joueur; } Compat;
static const Compat compats[] = {
#include "compat_table.h"
    { NULL, NULL, 0, 0, 0, 0, 0, 0 }
};
/* chargeur : « Forge 11.15... », « NeoForge », vide sans mods. NULL si jamais essayé. */
static inline const Compat *compatDe(const char *mc, const char *chargeur) {
    const Compat *c; size_t n = strcspn(chargeur, " ");
    for(c = compats; c->mc != NULL; c++) if(strcmp(c->mc, mc) == 0 && strlen(c->chargeur) == n && strncasecmp(c->chargeur, chargeur, n) == 0) return c;
    return NULL;
}
static inline int compatMeilleure(const char *mc) {      /* tous chargeurs confondus ; l'émulateur seulement faute de PS4 */
    const Compat *c; int m = 0, e = 0;
    for(c = compats; c->mc != NULL; c++) if(strcmp(c->mc, mc) == 0) { if(c->emulateur) { if(c->niveau > e) e = c->niveau; } else if(c->niveau > m) m = c->niveau; }
    return m ? m : e;
}
static inline const char *compatNom(int niveau) {
    static const char *const noms[] = { "Pas testée", "Cassé", "Bronze", "Argent", "Or", "Platine" };
    return noms[niveau < 0 || niveau > 5 ? 0 : niveau];
}
#define COMPAT_SHADPS4 "on shadPS4"       /* tel quel dans toutes les langues */
#define COMPAT_AUTO "test automatique"      /* à passer à _T() */
/* D'où vient un niveau (compat.json, partage.h) et combien on peut s'y fier : noms à passer à _T(). */
enum { COMPAT_CONSOLE, COMPAT_COMMUNAUTE, COMPAT_EMULATEUR, COMPAT_SOURCES };
static inline const char *compatSourceNom(int source) {
    static const char *const noms[] = { "Mesuré par nous sur PS4", "Communauté", COMPAT_SHADPS4 };
    return noms[source < 0 || source >= COMPAT_SOURCES ? COMPAT_EMULATEUR : source];
}
static inline const char *compatConfiance(int joueurs) { return joueurs >= 10 ? "Confiance forte" : joueurs >= 3 ? "Confiance moyenne" : "Confiance faible"; }
#endif
