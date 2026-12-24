/* Lecture de JSON : un arbre, dont les textes restent dans le tampon d'origine. */
#ifndef JSON_H
#define JSON_H
typedef struct Json { char type; char *cle, *txt; struct Json *fils, *suiv; } Json;   /* type : { [ " n(ombre) t f 0(null) */
Json *jsonLire(char *texte);            /* modifie texte et le garde ; NULL : illisible */
void jsonLiberer(Json *j);              /* libère aussi le texte */
Json *jsonCle(const Json *j, const char *cle);
const char *jsonTexte(const Json *j, const char *cle);      /* "" si absent */
#endif
