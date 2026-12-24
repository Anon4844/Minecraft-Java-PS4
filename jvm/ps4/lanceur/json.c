#include <stdlib.h>
#include <string.h>
#include "json.h"

typedef struct Bloc { struct Bloc *suiv; int n; Json j[256]; } Bloc;
typedef struct { Json racine; Bloc *blocs; char *texte; } Arbre;

static Json *neuf(Arbre *a) {
    if(a->blocs == NULL || a->blocs->n == 256) {
        Bloc *b = calloc(1, sizeof(Bloc));
        if(b == NULL) return NULL;
        b->suiv = a->blocs; a->blocs = b;
    }
    return &a->blocs->j[a->blocs->n++];
}
static char *blanc(char *p) { while(*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++; return p; }
static int hexa(const char *p, unsigned *v) {
    int i;
    for(*v = 0, i = 0; i < 4; i++) {
        int c = p[i] | 32, d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if(d < 0) return 0;
        *v = *v << 4 | d;
    }
    return 1;
}
/* p est après le guillemet ; le texte est décodé sur place. */
static char *chaine(char *p, char **out) {
    char *d = p;
    *out = p;
    for(; *p != '"'; p++) {
        unsigned v, w;
        if((unsigned char)*p < 32) return NULL;
        if(*p != '\\') { *d++ = *p; continue; }
        switch(*++p) {
            case 'n': *d++ = '\n'; break;
            case 't': *d++ = '\t'; break;
            case 'r': *d++ = '\r'; break;
            case 'b': case 'f': *d++ = ' '; break;
            case '"': case '\\': case '/': *d++ = *p; break;
            case 'u':
                if(!hexa(p + 1, &v)) return NULL;
                p += 4;
                if(v >= 0xD800 && v < 0xDC00 && p[1] == '\\' && p[2] == 'u' && hexa(p + 3, &w) && w >= 0xDC00 && w < 0xE000) { v = 0x10000 + ((v - 0xD800) << 10) + (w - 0xDC00); p += 6; }
                if(v == 0) v = ' ';
                if(v < 0x80) *d++ = v;
                else if(v < 0x800) { *d++ = 0xC0 | v >> 6; *d++ = 0x80 | (v & 63); }
                else if(v < 0x10000) { *d++ = 0xE0 | v >> 12; *d++ = 0x80 | (v >> 6 & 63); *d++ = 0x80 | (v & 63); }
                else { *d++ = 0xF0 | v >> 18; *d++ = 0x80 | (v >> 12 & 63); *d++ = 0x80 | (v >> 6 & 63); *d++ = 0x80 | (v & 63); }
                break;
            default: return NULL;
        }
    }
    *d = 0;
    return p + 1;
}
/* fin : caractère écrasé par le zéro final d'un nombre, à relire. */
static char *valeur(Arbre *a, Json *j, char *p, int prof, char *fin) {
    p = blanc(p); *fin = 0;
    if(prof > 100) return NULL;
    if(*p == '{' || *p == '[') {
        char ferme = *p == '{' ? '}' : ']', c;
        Json **bout = &j->fils;
        j->type = *p; p = blanc(p + 1);
        if(*p == ferme) return p + 1;
        for(;;) {
            Json *f = neuf(a);
            if(f == NULL) return NULL;
            if(ferme == '}') {
                p = blanc(p);
                if(*p != '"' || (p = chaine(p + 1, &f->cle)) == NULL || *(p = blanc(p)) != ':') return NULL;
                p++;
            }
            if((p = valeur(a, f, p, prof + 1, fin)) == NULL) return NULL;
            *bout = f; bout = &f->suiv;
            if(*fin) { c = *fin; *fin = 0; } else { p = blanc(p); c = *p; }
            if(c == ' ' || c == '\n' || c == '\r' || c == '\t') { p = blanc(p + 1); c = *p; }
            p++;
            if(c == ferme) return p;
            if(c != ',') return NULL;
        }
    }
    if(*p == '"') { j->type = '"'; return chaine(p + 1, &j->txt); }
    if(strncmp(p, "true", 4) == 0) { j->type = 't'; j->txt = "true"; return p + 4; }
    if(strncmp(p, "false", 5) == 0) { j->type = 'f'; j->txt = "false"; return p + 5; }
    if(strncmp(p, "null", 4) == 0) { j->type = '0'; return p + 4; }
    j->type = 'n'; j->txt = p;
    p += strspn(p, "+-0123456789.eE");
    if(p == j->txt) return NULL;
    *fin = *p; *p = 0;
    return p;
}
Json *jsonLire(char *texte) {
    Arbre *a = calloc(1, sizeof(Arbre));
    char fin;
    if(a == NULL || texte == NULL) { free(a); free(texte); return NULL; }
    a->texte = texte;
    if(valeur(a, &a->racine, texte, 0, &fin) == NULL) { jsonLiberer(&a->racine); return NULL; }
    return &a->racine;
}
void jsonLiberer(Json *j) {
    Arbre *a = (Arbre *)j;          /* la racine est le premier champ */
    if(a == NULL) return;
    while(a->blocs != NULL) { Bloc *b = a->blocs; a->blocs = b->suiv; free(b); }
    free(a->texte); free(a);
}
Json *jsonCle(const Json *j, const char *cle) {
    Json *f;
    if(j == NULL || j->type != '{') return NULL;
    for(f = j->fils; f != NULL; f = f->suiv) if(strcmp(f->cle, cle) == 0) return f;
    return NULL;
}
const char *jsonTexte(const Json *j, const char *cle) {
    Json *f = jsonCle(j, cle);
    return f != NULL && f->txt != NULL ? f->txt : "";
}
