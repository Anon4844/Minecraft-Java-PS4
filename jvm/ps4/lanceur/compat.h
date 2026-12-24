/* Compatibilité mesurée sur de vraies PS4 : une ligne par version et chargeur (tests/compatibilite). */
#ifndef COMPAT_H
#define COMPAT_H
#include <string.h>
#include <strings.h>
typedef struct { const char *mc, *chargeur; int niveau, joues, ips, monde; } Compat;     /* ips : images par seconde ; monde : secondes du lancement au jeu */
static const Compat compats[] = {
#include "compat_table.h"
    { NULL, NULL, 0, 0, 0, 0 }
};
/* chargeur : « Forge 11.15... », « NeoForge », vide sans mods. NULL si jamais essayé. */
static inline const Compat *compatDe(const char *mc, const char *chargeur) {
    const Compat *c; size_t n = strcspn(chargeur, " ");
    for(c = compats; c->mc != NULL; c++) if(strcmp(c->mc, mc) == 0 && strlen(c->chargeur) == n && strncasecmp(c->chargeur, chargeur, n) == 0) return c;
    return NULL;
}
static inline int compatMeilleure(const char *mc) {      /* tous chargeurs confondus */
    const Compat *c; int m = 0;
    for(c = compats; c->mc != NULL; c++) if(strcmp(c->mc, mc) == 0 && c->niveau > m) m = c->niveau;
    return m;
}
static inline const char *compatNom(int niveau) {
    static const char *const noms[] = { "Pas testée", "Ne marche pas", "Moyenne", "Bonne", "Excellente" };
    return noms[niveau < 0 || niveau > 4 ? 0 : niveau];
}
#endif
