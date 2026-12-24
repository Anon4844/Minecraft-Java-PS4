/* Du texte de Modrinth (Markdown, HTML mêlé) à un texte que la police de l'écran sait écrire. */
#ifndef TEXTE_H
#define TEXTE_H
int texteSigne(int c);              /* le caractère est dans l'image des lettres */
void texteNettoyer(char *s);        /* sur une ligne, sans les caractères absents (emoji...) */
/* Un bloc par ligne, précédé de son genre : 'T' titre, 'P' paragraphe, 'L' élément de liste, 'C' code. À libérer. */
char *texteReduire(const char *source, int max);
#endif
