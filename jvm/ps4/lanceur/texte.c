/* Voir texte.h. Rien n'est interprété : ni liens, ni images, ni style ; il ne reste que la lecture. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "texte.h"

int texteSigne(int c) {
    return (c >= 32 && c <= 126) || (c >= 161 && c <= 255 && c != 173) || c == 338 || c == 339 || c == 0x2019 || c == 0x2013 || c == 0x2014
        || c == 0x2026 || c == 0x2022 || c == 0x20AC || c == 0x25B2 || c == 0x25CF || c == 0x25A0;
}
static int lireSigne(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    int c = *p, n = c < 0x80 ? 0 : c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if(n) c &= 0x3F >> n;
    else if(c >= 0x80) c = 0;           /* suite d'un caractère sans son début */
    for(p++; n > 0 && (*p & 0xC0) == 0x80; n--) c = c << 6 | (*p++ & 63);
    *s = (const char *)p;
    return n ? 0 : c;
}
typedef struct { char *p; int n, max; int debut, espace; char genre; } Sortie;
static void octet(Sortie *o, int c) { if(o->n < o->max - 1) o->p[o->n++] = c; }
/* Ajoute un caractère au bloc en cours ; les blancs se réduisent à un. */
static void mettre(Sortie *o, int c) {
    if(c == ' ' || c == '\t' || c == 160 || c == 0x2009 || c == 0x202F) { if(o->debut >= 0) o->espace = 1; return; }
    if(c == 0x2018) c = 0x2019;
    if(c == 0x201C || c == 0x201D || c == 0x201E) c = '"';
    if(c >= 0x2010 && c <= 0x2012) c = '-';
    if(c == 0x2192) { mettre(o, '-'); c = '>'; }
    if(!texteSigne(c)) return;
    if(o->debut < 0) { o->debut = o->n; octet(o, o->genre); o->espace = 0; }
    if(o->espace) octet(o, ' ');
    o->espace = 0;
    if(c < 0x80) octet(o, c);
    else if(c < 0x800) { if(o->n < o->max - 3) { octet(o, 0xC0 | c >> 6); octet(o, 0x80 | (c & 63)); } }
    else if(o->n < o->max - 4) { octet(o, 0xE0 | c >> 12); octet(o, 0x80 | (c >> 6 & 63)); octet(o, 0x80 | (c & 63)); }
}
static void finir(Sortie *o) {
    if(o->debut >= 0) octet(o, '\n');
    o->debut = -1; o->espace = 0; o->genre = 'P';
}
void texteNettoyer(char *s) {
    const char *p = s;
    Sortie o = { s, 0, (int)strlen(s) + 2, -1, 0, ' ' };
    /* sur place : debut est posé avant d'écrire, aucun genre n'est ajouté, et rien ne s'allonge */
    while(*p) {
        int c = lireSigne(&p);
        if(c == '\n' || c == '\r') c = ' ';
        if(o.debut < 0 && c != ' ' && texteSigne(c < 0x80 ? c : c == 0x2018 ? 0x2019 : c)) { o.debut = 0; o.espace = 0; }
        if(o.debut >= 0) mettre(&o, c);
    }
    s[o.n] = 0;
}
/* « &nom; » : le caractère, et la longueur lue ; 0 si ce n'en est pas un. */
static int entite(const char *p, int *lu) {
    static const struct { const char *n; int c; } t[] = { { "amp;", '&' }, { "lt;", '<' }, { "gt;", '>' }, { "quot;", '"' }, { "apos;", '\'' }, { "nbsp;", ' ' },
        { "mdash;", 0x2014 }, { "ndash;", 0x2013 }, { "hellip;", 0x2026 }, { "bull;", 0x2022 }, { "eacute;", 0xE9 }, { "rarr;", 0x2192 } };
    unsigned i;
    for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) if(strncmp(p + 1, t[i].n, strlen(t[i].n)) == 0) { *lu = 1 + strlen(t[i].n); return t[i].c; }
    if(p[1] == '#') {
        char *f;
        long v = p[2] == 'x' || p[2] == 'X' ? strtol(p + 3, &f, 16) : strtol(p + 2, &f, 10);
        if(*f == ';' && f - p < 12 && v > 0 && v < 0x110000) { *lu = f - p + 1; return v; }
    }
    return 0;
}
static int balise(const char *p, const char *nom) {     /* p est après « < » ou « </ » */
    size_t n = strlen(nom);
    return strncasecmp(p, nom, n) == 0 && !isalnum((unsigned char)p[n]);
}
/* Après la parenthèse ou le crochet fermant qui répond à p (p sur l'ouvrant), NULL s'il manque sur la ligne. */
static const char *apres(const char *p) {
    char o = *p, f = o == '(' ? ')' : ']';
    int n = 0;
    for(; *p && *p != '\n'; p++) { if(*p == o) n++; else if(*p == f && --n == 0) return p + 1; }
    return NULL;
}
char *texteReduire(const char *s, int max) {
    Sortie o = { malloc(max), 0, max, -1, 0, 'P' };
    const char *q;
    int debut = 1, cloture = 0, lien = 0;
    if(o.p == NULL) return NULL;
    while(*s && o.n < o.max - 8) {
        if(debut) {                                 /* début de ligne : la marque de Markdown */
            const char *p = s;
            debut = 0;
            while(*p == ' ' || *p == '\t') p++;
            if(strncmp(p, "```", 3) == 0 || strncmp(p, "~~~", 3) == 0) { finir(&o); cloture = !cloture; s = p + strcspn(p, "\n"); continue; }
            if(cloture) { o.genre = 'C'; }
            else {
                while(*p == '>') { p++; while(*p == ' ') p++; }
                if(*p == '\n' || *p == '\r' || !*p) { finir(&o); s = p; continue; }
                q = p + strspn(p, "-=*_ |:\r");      /* traits, soulignés, séparations de tableau */
                if((*q == '\n' || !*q) && q - p >= 3) { finir(&o); s = q; continue; }
                if(*p == '#') { finir(&o); o.genre = 'T'; while(*p == '#') p++; }
                else if((*p == '-' || *p == '*' || *p == '+') && p[1] == ' ') { finir(&o); o.genre = 'L'; p += 2; }
                else if(isdigit((unsigned char)*p)) { q = p + strspn(p, "0123456789"); if((*q == '.' || *q == ')') && q[1] == ' ' && q - p < 4) { finir(&o); o.genre = 'L'; p = q + 2; } }
                else if(*p == '|') { finir(&o); p++; }
                s = p;
                if(!*s) break;
            }
        }
        if(*s == '\n') {
            s++; debut = 1;
            if(cloture || o.genre == 'T' || o.genre == 'L' || o.genre == 'C') finir(&o); else mettre(&o, ' ');
            continue;
        }
        if(!cloture) {
            if(*s == '<') {
                const char *f;
                if(strncmp(s, "<!--", 4) == 0) { f = strstr(s + 4, "-->"); s = f ? f + 3 : s + strlen(s); continue; }
                q = s + 1 + (s[1] == '/');
                if(isalpha((unsigned char)*q) && (f = strchr(q, '>')) != NULL) {
                    if(s[1] != '/' && (balise(q, "style") || balise(q, "script"))) {
                        const char *g = f;
                        while((g = strstr(g, "</")) != NULL && !balise(g + 2, "style") && !balise(g + 2, "script")) g += 2;
                        f = g ? strchr(g, '>') : NULL;
                        if(f == NULL) break;
                    } else if(balise(q, "h1") || balise(q, "h2") || balise(q, "h3") || balise(q, "h4") || balise(q, "summary")) { finir(&o); if(s[1] != '/') o.genre = 'T'; }
                    else if(balise(q, "li")) { finir(&o); if(s[1] != '/') o.genre = 'L'; }
                    else if(balise(q, "p") || balise(q, "br") || balise(q, "div") || balise(q, "center") || balise(q, "tr") || balise(q, "ul") || balise(q, "ol") || balise(q, "hr") || balise(q, "details")) finir(&o);
                    else if(balise(q, "td") || balise(q, "th")) mettre(&o, ' ');
                    s = f + 1; continue;
                }
                if(strncmp(s, "<http", 5) == 0 && (f = strchr(s, '>')) != NULL) { s = f + 1; continue; }
            }
            if(*s == '!' && s[1] == '[' && (q = apres(s + 1)) != NULL && (*q == '(' || *q == '[') && apres(q) != NULL) { s = apres(q); continue; }     /* image */
            if(*s == '[') { lien++; s++; continue; }
            if(*s == ']' && lien) {                 /* la fin d'un lien : son adresse ne se lit pas */
                lien--; s++;
                if((*s == '(' || *s == '[') && (q = apres(s)) != NULL) s = q;
                continue;
            }
            if(strncmp(s, "http://", 7) == 0 || strncmp(s, "https://", 8) == 0) { s += strcspn(s, " \n\r\t<>)]\""); continue; }
            if(*s == '*' || *s == '`' || (*s == '_' && s[1] == '_') || (*s == '~' && s[1] == '~')) { s += *s == '_' || *s == '~' ? 2 : 1; continue; }
            if(*s == '\\' && ispunct((unsigned char)s[1])) { mettre(&o, s[1]); s += 2; continue; }
            if(*s == '|') { s++; if(*s && *s != '\n' && *s != '\r' && o.debut >= 0) { mettre(&o, ' '); mettre(&o, 0x2022); mettre(&o, ' '); } continue; }
            if(*s == '&') { int lu, c = entite(s, &lu); if(c) { mettre(&o, c); s += lu; continue; } }
        }
        mettre(&o, lireSigne(&s));
    }
    finir(&o);
    o.p[o.n] = 0;
    return o.p;
}
