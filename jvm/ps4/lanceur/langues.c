/* Voir langues.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "langues.h"
#include "langues_table.h"
#include "arabe.h"

static const struct { const char *code, *nom, *ancien, *recent; } langues[L_NB] = {
    { "fr", "Français", "fr_FR", "fr_fr" }, { "en", "English", "en_US", "en_us" }, { "es", "Español", "es_ES", "es_es" },
    { "pt_br", "Português (Brasil)", "pt_BR", "pt_br" }, { "pt", "Português (Portugal)", "pt_PT", "pt_pt" }, { "de", "Deutsch", "de_DE", "de_de" },
    { "it", "Italiano", "it_IT", "it_it" }, { "nl", "Nederlands", "nl_NL", "nl_nl" }, { "pl", "Polski", "pl_PL", "pl_pl" }, { "ru", "Русский", "ru_RU", "ru_ru" },
    { "uk", "Українська", "uk_UA", "uk_ua" }, { "tr", "Türkçe", "tr_TR", "tr_tr" }, { "el", "Ελληνικά", "el_GR", "el_gr" }, { "cs", "Čeština", "cs_CZ", "cs_cz" },
    { "hu", "Magyar", "hu_HU", "hu_hu" }, { "ro", "Română", "ro_RO", "ro_ro" }, { "sv", "Svenska", "sv_SE", "sv_se" }, { "da", "Dansk", "da_DK", "da_dk" },
    { "fi", "Suomi", "fi_FI", "fi_fi" }, { "no", "Norsk", "nb_NO", "nb_no" }, { "ja", "日本語", "ja_JP", "ja_jp" }, { "ko", "한국어", "ko_KR", "ko_kr" },
    { "zh_cn", "简体中文", "zh_CN", "zh_cn" }, { "zh_tw", "繁體中文", "zh_TW", "zh_tw" }, { "ar", "العربية", "ar_SA", "ar_sa" } };
/* Les numéros de la console, dans l'ordre : japonais (0), anglais, français... indonésien (29), ukrainien (30). */
static const signed char console[] = { L_JA, L_EN, L_FR, L_ES, L_DE, L_IT, L_NL, L_PT, L_RU, L_KO, L_ZH_TW, L_ZH_CN, L_FI, L_SV, L_DA, L_NO, L_PL, L_PT_BR,
    L_EN, L_TR, L_ES, L_AR, L_FR, L_CS, L_HU, L_EL, L_RO, L_EN, L_EN, L_EN, L_UK };
static int active = L_FR, choisie = -1, deLaConsole = L_FR;     /* sans langueInit (essais) : le français */
static char fichier[300];

static int comparer(const void *a, const void *b) { return strcmp(a, *(const char *const *)b); }
const char *_T(const char *fr) {
    const char *const *c;
    const char *t;
    int i;
    if(active == L_FR || (c = bsearch(fr, cles, NB_CLES, sizeof(*cles), comparer)) == NULL) return fr;
    i = c - cles;
    t = traductions[active - 1][i];
    if(t == NULL || !*t) t = traductions[L_EN - 1][i];
    return t != NULL && *t ? t : fr;
}
int langueDe(int s) { return s >= 0 && s < (int)sizeof(console) ? console[s] : L_EN; }
int langue(void) { return active; }
int langueChoisie(void) { return choisie; }
const char *langueNom(int l) { return langues[l].nom; }
void langueInit(const char *dossier, int systeme) {
    char t[16] = "";
    FILE *f;
    int i;
    snprintf(fichier, sizeof(fichier), "%s/langue.txt", dossier);
    deLaConsole = active = langueDe(systeme); choisie = -1;
    if((f = fopen(fichier, "rb")) == NULL) return;
    if(fgets(t, sizeof(t), f) != NULL) t[strcspn(t, "\r\n ")] = 0;
    fclose(f);
    for(i = 0; i < L_NB; i++) if(strcmp(t, langues[i].code) == 0) choisie = active = i;
}
void langueChoisir(int l) {
    FILE *f;
    choisie = l >= 0 && l < L_NB ? l : -1;
    active = choisie < 0 ? deLaConsole : choisie;
    if(!*fichier) return;
    if(choisie < 0) remove(fichier);
    else if((f = fopen(fichier, "wb")) != NULL) { fprintf(f, "%s\n", langues[choisie].code); fclose(f); }
}
void langueMinecraft(const char *mc, char *code, int max) {
    int a = 0, b = 0;
    sscanf(mc, "%d.%d", &a, &b);
    snprintf(code, max, "%s", a == 1 && b < 11 ? langues[active].ancien : langues[active].recent);
}

/* ---- l'arabe ---- */
#define SIGNES 512
static int lire(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    int c = *p, n = c < 0x80 ? 0 : c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if(n) c &= 0x3F >> n;
    for(p++; n > 0 && (*p & 0xC0) == 0x80; n--) c = c << 6 | (*p++ & 63);
    *s = (const char *)p;
    return c;
}
static int formes(int c) { return c >= 0x621 && c <= 0x64A ? arabe[c - 0x621].n : 0; }
static int estArabe(int c) { return (c >= 0x621 && c <= 0x64A) || (c >= 0xFE70 && c <= 0xFEFC); }
/* Sens d'un signe : 1 droite à gauche, 2 gauche à droite (lettres et chiffres), 0 neutre. */
static int sens(int c) {
    if(estArabe(c)) return 1;
    if((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= 0xC0 && c < 0x2000 && c != 0xD7 && c != 0xF7 && (c < 0x600 || c > 0x6FF)) || c >= 0x3040) return 2;
    return 0;
}
static int miroir(int c) {
    return c == '(' ? ')' : c == ')' ? '(' : c == '[' ? ']' : c == ']' ? '[' : c == '<' ? '>' : c == '>' ? '<' : c == 0xAB ? 0xBB : c == 0xBB ? 0xAB : c;
}
const char *langueVisuel(const char *s, char *tampon, int max) {
    int l[SIGNES], v[SIGNES], n = 0, m = 0, i, j, k, base = active == L_AR, joint = 0;
    char niveau[SIGNES];
    const unsigned char *u;
    char *o = tampon;
    for(u = (const unsigned char *)s; *u && !(*u >= 0xD8 && *u <= 0xDB); u++) ;
    if(!*u) return s;
    while(*s && n < SIGNES) l[n++] = lire(&s);
    for(i = 0; i < n; i++) {                /* les formes, dans l'ordre de lecture */
        int c = l[i], f = formes(c), suite = i + 1 < n ? l[i + 1] : 0, avant, apres;
        if(!f) { v[m++] = c; joint = 0; continue; }
        if(c == 0x644) {
            for(k = 0; k < 4 && alefs[k][0] != suite; k++) ;
            if(k < 4) { v[m++] = alefs[k][1] + joint; joint = 0; i++; continue; }
        }
        avant = joint && f > 1;
        apres = f == 4 && formes(suite) > 1;
        v[m++] = c == 0x640 ? c : arabe[c - 0x621].forme + (apres ? avant ? 3 : 2 : avant);
        joint = apres;
    }
    for(i = 0; i < m; i++) niveau[i] = sens(v[i]) == 1 ? 1 : sens(v[i]) == 2 ? base ? 2 : 0 : -1;
    for(i = 0; i + 1 < m; i++) if(v[i] == '/' && (i == 0 || v[i - 1] == ' ')) niveau[i] = niveau[i + 1];      /* « /data/pkg » : la barre reste devant le chemin */
    for(i = 0; i < m; i = j) {              /* les neutres prennent le sens de leurs deux voisins s'ils s'accordent */
        int a, b;
        if(niveau[i] >= 0) { j = i + 1; continue; }
        for(j = i; j < m && niveau[j] < 0; j++) ;
        a = i ? niveau[i - 1] : base; b = j < m ? niveau[j] : base;
        for(k = i; k < j; k++) niveau[k] = a == b ? a : base;
    }
    for(i = 0; i < m; i++) if(niveau[i] & 1) v[i] = miroir(v[i]);
    for(k = 2; k >= 1; k--) for(i = 0; i < m; i = j) {      /* retournements, du niveau le plus haut au plus bas */
        if(niveau[i] < k) { j = i + 1; continue; }
        for(j = i; j < m && niveau[j] >= k; j++) ;
        for(int a = i, b = j - 1; a < b; a++, b--) { int t = v[a]; char q = niveau[a]; v[a] = v[b]; v[b] = t; niveau[a] = niveau[b]; niveau[b] = q; }
    }
    for(i = 0; i < m && o - tampon < max - 4; i++) {
        int c = v[i];
        if(c < 0x80) *o++ = c;
        else if(c < 0x800) { *o++ = 0xC0 | c >> 6; *o++ = 0x80 | (c & 63); }
        else { *o++ = 0xE0 | c >> 12; *o++ = 0x80 | (c >> 6 & 63); *o++ = 0x80 | (c & 63); }
    }
    *o = 0;
    return tampon;
}
