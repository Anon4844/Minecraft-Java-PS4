/* Sur PC : langues/xx.txt -> langues_table.h (vérifiée : mêmes formats, clés présentes dans les sources) et police.h
 * (Source Sans Pro, Noto Sans Arabic et Noto Sans CJK, SIL Open Font License 1.1). Lancé par generer_langues.sh. */
#include <math.h>
#include <pango/pangocairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "arabe.h"

static const char *const codes[] = { "fr", "en", "es", "pt_br", "pt", "de", "it", "nl", "pl", "ru", "uk", "tr", "el", "cs", "hu", "ro", "sv", "da", "fi", "no", "ja", "ko", "zh_cn", "zh_tw", "ar" };
#define NB_L ((int)(sizeof(codes) / sizeof(*codes)))
#define NB_MAX 600
static char *t[NB_L][NB_MAX];
static int nb, ordre[NB_MAX];

static char *lireTout(const char *f) {
    FILE *d = fopen(f, "rb");
    long n;
    char *p;
    if(!d) { fprintf(stderr, "absent : %s\n", f); exit(1); }
    fseek(d, 0, SEEK_END); n = ftell(d); rewind(d);
    p = malloc(n + 1); p[fread(p, 1, n, d)] = 0; fclose(d);
    return p;
}
static void formats(const char *s, char *o) {
    for(; *s; s++) {
        if(*s != '%') continue;
        *o++ = *s++;
        while(*s && strchr("-+0123456789.lh", *s)) *o++ = *s++;
        if(!*s) break;
        *o++ = *s;
    }
    *o = 0;
}
/* Les « \xNN » et « \" » des sources C redeviennent leurs octets. */
static void desechapper(char *s) {
    char *o = s;
    while(*s) {
        if(s[0] == '\\' && s[1] == 'x') { *o++ = strtol((char[]){ s[2], s[3], 0 }, NULL, 16); s += 4; }
        else if(s[0] == '\\' && s[1] == 'u') { gunichar c = strtol((char[]){ s[2], s[3], s[4], s[5], 0 }, NULL, 16); o += g_unichar_to_utf8(c, o); s += 6; }
        else *o++ = *s++;
    }
    *o = 0;
}
static int parCle(const void *a, const void *b) { return strcmp(t[0][*(const int *)a], t[0][*(const int *)b]); }
static void chaine(FILE *f, const char *s) {
    fputc('"', f);
    for(; *s; s++) { if(*s == '"' || *s == '\\') fputc('\\', f); fputc(*s, f); }
    fputs("\",\n", f);
}
static void table(void) {
    static const char *const sources[] = { "ecran.c", "attente.c", "coeur.c", "contenu.c", "https.c", "maj.c", "greffon.c", "compat.h", "partage.c", "ecran_partage.c", "ecran_reglages.c", "reglages.c", "options_jeu.c", "outils.c", "compte.c", "rapport.c", "../java_lwjgl/org/lwjgl/opengl/Partage.java" };
    char *tout = calloc(1, 1 << 21), f[64], a[200], b[200], q[1000];
    int l, i, n, fautes = 0;
    FILE *d;
    for(i = 0; i < (int)(sizeof(sources) / sizeof(*sources)); i++) { char *s = lireTout(sources[i]); strcat(tout, s); free(s); }
    desechapper(tout);
    for(l = 0; l < NB_L; l++) {
        char *p;
        sprintf(f, "langues/%s.txt", codes[l]);
        for(n = 0, p = strtok(lireTout(f), "\n"); p && n < NB_MAX; p = strtok(NULL, "\n")) t[l][n++] = p;
        if(!l) nb = n; else if(n != nb) { fprintf(stderr, "%s : %d lignes au lieu de %d\n", f, n, nb); exit(1); }
        for(i = 0; i < nb; i++) {
            formats(t[0][i], a); formats(t[l][i], b);
            if(strcmp(a, b)) { fprintf(stderr, "%s ligne %d : formats « %s » au lieu de « %s »\n", f, i + 1, b, a); fautes++; }
        }
    }
    for(i = 0; i < nb; i++) { snprintf(q, sizeof(q), "\"%s\"", t[0][i]); if(!strstr(tout, q)) { fprintf(stderr, "clé absente des sources : %s\n", t[0][i]); fautes++; } ordre[i] = i; }
    qsort(ordre, nb, sizeof(int), parCle);
    for(i = 1; i < nb; i++) if(!strcmp(t[0][ordre[i]], t[0][ordre[i - 1]])) { fprintf(stderr, "clé en double : %s\n", t[0][ordre[i]]); fautes++; }
    if(fautes) exit(1);
    d = fopen("langues_table.h", "w");
    fprintf(d, "/* Produit par generer_langues.sh depuis les fichiers de langues/ : ne pas modifier. */\n#define NB_CLES %d\nstatic const char *const cles[NB_CLES] = {\n", nb);
    for(i = 0; i < nb; i++) chaine(d, t[0][ordre[i]]);
    fprintf(d, "};\nstatic const char *const traductions[%d][NB_CLES] = {\n", NB_L - 1);
    for(l = 1; l < NB_L; l++) { fprintf(d, "{ /* %s */\n", codes[l]); for(i = 0; i < nb; i++) chaine(d, t[l][ordre[i]]); fprintf(d, "},\n"); }
    fprintf(d, "};\n"); fclose(d);
    free(tout);
}

/* ---- la police ---- */
#define H 42                /* la hauteur de ligne ; CASE, plus haute, garde les points sous les lettres arabes */
#define CASE 50
#define L 1024
enum { LATIN, ARABE, JP, KR, SC, TC };
static const struct { const char *famille; int poids, taille; } polices[] = { { "Source Sans Pro", 600, 34 }, { "Noto Sans Arabic", 600, 30 },
    { "Noto Sans CJK JP", 500, 31 }, { "Noto Sans CJK KR", 500, 31 }, { "Noto Sans CJK SC", 500, 31 }, { "Noto Sans CJK TC", 500, 31 } };
typedef struct { int code, police; char texte[24]; int x, y, w; float avance; } Signe;
typedef struct { Signe s[4096]; int n; } Page;
static void ajouter(Page *p, int code, int police, const char *texte) {
    int i;
    for(i = 0; i < p->n; i++) if(p->s[i].code == code) return;
    Signe *s = &p->s[p->n++];
    s->code = code; s->police = police;
    if(texte) snprintf(s->texte, sizeof(s->texte), "%s", texte); else s->texte[g_unichar_to_utf8(code, s->texte)] = 0;
}
static void plage(Page *p, int a, int b, int police) { for(; a <= b; a++) if(g_unichar_isdefined(a)) ajouter(p, a, police, NULL); }
static void formeArabe(Page *p, int code, int avant, int apres, int c1, int c2) {
    char s[24], *o = s;
    if(avant) o += g_unichar_to_utf8(0x200D, o);
    o += g_unichar_to_utf8(c1, o); if(c2) o += g_unichar_to_utf8(c2, o);
    if(apres) o += g_unichar_to_utf8(0x200D, o);
    *o = 0; ajouter(p, code, ARABE, s);
}
static void deLaLangue(Page *p, const char *code, int police, const Page *base) {
    char f[64];
    const char *s;
    int i;
    sprintf(f, "langues/%s.txt", code);
    for(s = lireTout(f); *s; s = g_utf8_next_char(s)) {
        int c = g_utf8_get_char(s);
        if(c < 0x2E80) continue;
        for(i = 0; i < base->n && base->s[i].code != c; i++) ;
        if(i == base->n) ajouter(p, c, police, NULL);
    }
}
static int parCode(const void *a, const void *b) { return ((const Signe *)a)->code - ((const Signe *)b)->code; }
static PangoLayout *mettre(cairo_t *c, const Signe *s) {
    PangoLayout *l = pango_cairo_create_layout(c);
    PangoFontDescription *d = pango_font_description_new();
    PangoAttrList *a = pango_attr_list_new();
    pango_font_description_set_family(d, polices[s->police].famille);
    pango_font_description_set_weight(d, polices[s->police].poids);
    pango_font_description_set_absolute_size(d, polices[s->police].taille * PANGO_SCALE);
    pango_attr_list_insert(a, pango_attr_fallback_new(FALSE));
    pango_layout_set_font_description(l, d); pango_layout_set_attributes(l, a); pango_layout_set_text(l, s->texte, -1);
    pango_font_description_free(d); pango_attr_list_unref(a);
    return l;
}
/* Place, dessine et écrit la page « nom » ; y0 : sa place dans la texture. Rend sa hauteur. */
static int ecrirePage(FILE *o, const char *nom, Page *p, int y0) {
    cairo_surface_t *mesure = cairo_image_surface_create(CAIRO_FORMAT_A8, 8, 8);
    cairo_t *c = cairo_create(mesure);
    int i, x = 1, y = 1, haut, pas;
    qsort(p->s, p->n, sizeof(Signe), parCode);
    for(i = 0; i < p->n; i++) {
        PangoLayout *l = mettre(c, &p->s[i]);
        PangoRectangle r;
        if(pango_layout_get_unknown_glyphs_count(l)) { if(p->s[i].code < 0x250 || p->s[i].code > 0x2E80) fprintf(stderr, "absente : %04x\n", p->s[i].code); p->s[i].code = -1; g_object_unref(l); continue; }
        pango_layout_get_extents(l, NULL, &r);
        p->s[i].avance = (float)r.width / PANGO_SCALE; p->s[i].w = (int)ceilf(p->s[i].avance) + 4;
        if(x + p->s[i].w > L - 8) { x = 1; y += CASE + 1; }
        p->s[i].x = x; p->s[i].y = y; x += p->s[i].w + 1;
        g_object_unref(l);
    }
    haut = y + CASE + 2;
    cairo_destroy(c); cairo_surface_destroy(mesure);
    cairo_surface_t *im = cairo_image_surface_create(CAIRO_FORMAT_A8, L, haut);
    c = cairo_create(im);
    cairo_font_options_t *fo = cairo_font_options_create();
    cairo_font_options_set_antialias(fo, CAIRO_ANTIALIAS_GRAY); cairo_font_options_set_hint_metrics(fo, CAIRO_HINT_METRICS_OFF); cairo_font_options_set_hint_style(fo, CAIRO_HINT_STYLE_SLIGHT);
    cairo_set_font_options(c, fo);
    fprintf(o, "static const Lettre lettres_%s[] = {\n", nom);
    for(i = 0; i < p->n; i++) {
        Signe *s = &p->s[i];
        if(s->code < 0) continue;
        PangoLayout *l = mettre(c, s);
        cairo_save(c);
        { PangoRectangle e; double haut_ = 33 - (double)pango_layout_get_baseline(l) / PANGO_SCALE; pango_layout_get_pixel_extents(l, &e, NULL);
          if(haut_ + e.y < -.6 || haut_ + e.y + e.height > CASE + .6) fprintf(stderr, "rognée : %04x (%s) %.0f..%.0f\n", s->code, nom, haut_ + e.y, haut_ + e.y + e.height); }
        cairo_rectangle(c, s->x, s->y, s->w, CASE); cairo_clip(c);
        cairo_move_to(c, s->x + 2, s->y + 33 - (double)pango_layout_get_baseline(l) / PANGO_SCALE);
        pango_cairo_show_layout(c, l);
        cairo_restore(c);
        g_object_unref(l);
        fprintf(o, "{%d,%d,%d,%d,%.2ff},", s->code, s->x, s->y + y0, s->w, s->avance);
    }
    fprintf(o, "\n};\n");
    cairo_surface_flush(im);
    pas = cairo_image_surface_get_stride(im);
    unsigned char *brut = malloc((size_t)L * haut), *z;
    uLongf n = compressBound((uLong)L * haut);
    for(i = 0; i < haut; i++) memcpy(brut + i * L, cairo_image_surface_get_data(im) + i * pas, L);
    z = malloc(n); compress2(z, &n, brut, (uLong)L * haut, 9);
    fprintf(o, "static const unsigned char lettres_%s_z[] = {", nom);
    for(i = 0; i < (int)n; i++) { if(i % 40 == 0) fputc('\n', o); fprintf(o, "%d,", z[i]); }
    fprintf(o, "\n};\n");
    printf("police %s : %d signes, %d lignes, %lu octets\n", nom, p->n, haut, n);
    cairo_destroy(c); cairo_surface_destroy(im); cairo_font_options_destroy(fo); free(brut); free(z);
    return haut;
}
static void police(void) {
    static Page base, p[4];
    static const char *const noms[4] = { "ja", "ko", "zh_cn", "zh_tw" };
    static const int signes[] = { 0x2013, 0x2014, 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2022, 0x2026, 0x2039, 0x203A, 0x20AC, 0x25A0, 0x25B2, 0x25CF, 0x2715, 0x218, 0x219, 0x21A, 0x21B };
    static const struct { const char *s; int police; } propres[] = { { "日本語", JP }, { "한국어", KR }, { "简体中文", SC }, { "繁體", TC } };
    int i, k, h, m = 0;
    const char *s;
    plage(&base, 32, 126, LATIN); plage(&base, 161, 172, LATIN); plage(&base, 174, 0x17F, LATIN);
    plage(&base, 0x384, 0x3CE, LATIN); plage(&base, 0x400, 0x45F, LATIN); plage(&base, 0x490, 0x491, LATIN);
    for(i = 0; i < (int)G_N_ELEMENTS(signes); i++) ajouter(&base, signes[i], LATIN, NULL);
    ajouter(&base, 0x60C, ARABE, NULL); ajouter(&base, 0x61B, ARABE, NULL); ajouter(&base, 0x61F, ARABE, NULL); ajouter(&base, 0x640, ARABE, NULL);
    for(i = 0; i < 0x64A - 0x621 + 1; i++) if(arabe[i].forme > 0xFE00) for(k = 0; k < arabe[i].n; k++)      /* isolée, finale, initiale, médiane */
        formeArabe(&base, arabe[i].forme + k, k == 1 || k == 3, k >= 2, 0x621 + i, 0);
    for(i = 0; i < 4; i++) for(k = 0; k < 2; k++) formeArabe(&base, alefs[i][1] + k, k, 0, 0x644, alefs[i][0]);
    for(i = 0; i < 4; i++) for(s = propres[i].s; *s; s = g_utf8_next_char(s)) ajouter(&base, g_utf8_get_char(s), propres[i].police, NULL);
    plage(&p[0], 0x3041, 0x3096, JP); plage(&p[0], 0x30A1, 0x30FC, JP); plage(&p[0], 0x3001, 0x3002, JP); plage(&p[0], 0x300C, 0x300D, JP);
    for(i = 0; i < 4; i++) deLaLangue(&p[i], noms[i], JP + i, &base);
    FILE *o = fopen("police.h", "w");
    fprintf(o, "/* Produit par generer_langues.sh : Source Sans Pro, Noto Sans Arabic et Noto Sans CJK (SIL Open Font License 1.1). Ne pas modifier. */\n"
               "typedef struct { unsigned short code, x, y, w; float avance; } Lettre;\n"
               "typedef struct { const Lettre *lettres; int n; const unsigned char *z; unsigned zn; int h; } PageLettres;\n");
    h = ecrirePage(o, "base", &base, 0);
    fprintf(o, "enum { LETTRE_H = %d, LETTRE_CASE = %d, LETTRE_L = %d, LETTRE_BASE = %d };\n", H, CASE, L, h);
    int hp[4];
    for(i = 0; i < 4; i++) { hp[i] = ecrirePage(o, noms[i], &p[i], h); if(hp[i] > m) m = hp[i]; }
    fprintf(o, "enum { LETTRE_TEX_H = %d };        /* la page de base, la plus haute des pages en écriture chinoise ou coréenne, et un coin blanc */\n", h + m + 8);
    fprintf(o, "#define PAGE_DE(x, hh) { lettres_##x, sizeof(lettres_##x) / sizeof(Lettre), lettres_##x##_z, sizeof(lettres_##x##_z), hh }\n"
               "static const PageLettres pageBase = PAGE_DE(base, %d), pagesLettres[4] = { PAGE_DE(ja, %d), PAGE_DE(ko, %d), PAGE_DE(zh_cn, %d), PAGE_DE(zh_tw, %d) };\n", h, hp[0], hp[1], hp[2], hp[3]);
    fclose(o);
}
int main(void) { table(); police(); return 0; }
