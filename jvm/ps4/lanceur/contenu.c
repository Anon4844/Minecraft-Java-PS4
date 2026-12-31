/* Contenu d'une instance : mods, shaders, packs de ressources, leurs mises à jour et la vérification des dépendances.
 * Inclus à la fin de coeur.c, dont il emploie les fonctions internes : ne pas le compiler à part. */

/* ---- sortes de contenu ---- */
static const char *contenuCadre(const char *id, int quoi, char *mc) {
    char uid[64], ver[64];
    Json *p;
    if(quoi != CONTENU_RESSOURCES) return cadre(id, mc);
    if(!nomSur(id) || (p = paquet(id)) == NULL) { erreur("instance illisible : %s", id); return NULL; }
    decrire(p, mc, uid, ver); jsonLiberer(p);
    return "minecraft";
}
int contenuPermis(const char *id, int quoi) {
    char mc[32], uid[64], ver[64];
    Json *p;
    if(quoi < 0 || quoi >= CONTENU_NB || !nomSur(id) || (p = paquet(id)) == NULL) return 0;
    decrire(p, mc, uid, ver); jsonLiberer(p);
    return quoi == CONTENU_RESSOURCES || chargeurModrinth(uid, mc) != NULL;
}
int contenuChercher(const char *id, int quoi, const char *texte, int tri, const char *categorie, int debut, Ligne *l, int max) {
    char f[400], k[80], mc[32];
    const char *c;
    int n;
    if(quoi < 0 || quoi >= CONTENU_NB || (c = contenuCadre(id, quoi, mc)) == NULL) return -1;
    facetteCategorie(k, sizeof(k), categorie);
    if(quoi == CONTENU_MODS) snprintf(f, sizeof(f), "[[\"versions:%s\"],[\"categories:%s\"%s],[\"project_type:mod\"]%s]", mc, c, strcmp(c, "legacy-fabric") == 0 || strcmp(c, "quilt") == 0 ? ",\"categories:fabric\"" : "", k);
    else snprintf(f, sizeof(f), "[[\"versions:%s\"],[\"project_type:%s\"]%s]", mc, typeDe[quoi], k);
    if((n = resultats(texte, f, tri, debut, l, max)) <= 0) return n;
    contenuIdentifier(id, quoi); avance.erreur[0] = 0;
    contenuMarquer(id, quoi, l, n);
    return n;
}
static void abandonnerTaches(int depuis) { while(ntaches > depuis) { ntaches--; free(taches[ntaches].url); free(taches[ntaches].vers); } }
int contenuInstaller(const char *id, int quoi, const char *projet) {
    char u[500], a[80], e[240], f[700], mc[32];
    const char *c, *nom;
    Json *j, *v, *d, *k;
    if(quoi == CONTENU_MODS) return modInstaller(id, projet);
    if(quoi < 0 || quoi >= CONTENU_NB || !identifiantSur(projet) || (c = contenuCadre(id, quoi, mc)) == NULL) return -1;
    avance.arret = 0; avance.erreur[0] = 0; etape("Recherche du mod");
    snprintf(a, sizeof(a), "[%s]", chargeursDe(quoi, c)); encoder(a, e, sizeof(e));
    snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/version?game_versions=%%5B%%22%s%%22%%5D&loaders=%s", projet, mc, e);
    if((j = jsonLire(texteWeb(u))) == NULL) return -1;
    if((v = choisirVersion(j)) == NULL) { jsonLiberer(j); return erreur("pas de version pour Minecraft %s", mc); }
    for(k = jsonCle(v, "files"), k = k ? k->fils : NULL, d = k; k != NULL; k = k->suiv) if(jsonTexte(k, "primary")[0] == 't') { d = k; break; }
    nom = jsonTexte(d, "filename");
    if(d == NULL || !nomSur(nom) || strchr(nom, '/') || strlen(nom) >= 112 || !finit(nom, ".zip") || !hotePermis(jsonTexte(d, "url"))) { jsonLiberer(j); return erreur("fichier refuse : %s", nom); }
    snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/%s/%s", racine, id, dossierDe[quoi], nom);
    tache(jsonTexte(d, "url"), f, jsonTexte(jsonCle(d, "hashes"), "sha1"), atol(jsonTexte(d, "size")));
    jsonLiberer(j);
    return lancerTaches(quoi == CONTENU_SHADERS ? "Shaders" : "Packs de ressources");
}

/* ---- ce que Modrinth sait de chaque fichier : version, chargeurs, dépendances. Gardé dans meta/versions.txt. ---- */
#define LIENS 16
typedef struct { char g, projet[24], version[24], slug[48], titre[64]; } Lien;       /* g : 'r' obligatoire, 'i' incompatible */
typedef struct { char sha1[41], projet[24], vid[24], date[28], type, numero[48], slug[48], titre[64], chargeurs[96], jeux[1200]; Lien lien[LIENS]; int nl; } Version;
static Version *versions; static int nversions, versionsLues;
static void champ(char *o, int max, const char *s) {         /* sans les séparateurs du fichier */
    int n = 0;
    for(; *s && n < max - 1; s++) o[n++] = (unsigned char)*s < 32 || *s == '|' ? ' ' : *s;
    o[n] = 0;
}
static Version *versionDe(const char *sha1) {
    int i;
    for(i = 0; i < nversions; i++) if(strcmp(versions[i].sha1, sha1) == 0) return &versions[i];
    return NULL;
}
static Version *versionNeuve(const char *sha1) {
    Version *v = versionDe(sha1);
    if(v == NULL) { if(nversions == CONNUS) nversions = 0; v = &versions[nversions++]; }
    memset(v, 0, sizeof(*v)); snprintf(v->sha1, 41, "%s", sha1);
    return v;
}
static char *mot(char **s) { char *m = *s; if(m == NULL) return ""; if((*s = strchr(m, '|')) != NULL) *(*s)++ = 0; return m; }
static int versionsCharger(void) {
    char f[300], *t, *l, *suite, *s;
    if(versions == NULL && (versions = calloc(CONNUS, sizeof(Version))) == NULL) return -1;
    if(versionsLues) return 0;
    versionsLues = 1;
    snprintf(f, sizeof(f), "%s/meta/versions.txt", racine);
    if((t = lire(f)) == NULL) return 0;
    for(l = t; l != NULL; l = suite) {
        Version *v;
        const char *sha;
        if((suite = strchr(l, '\n')) != NULL) *suite++ = 0;
        s = l; sha = mot(&s);
        if(strlen(sha) != 40) continue;
        v = versionNeuve(sha);
        champ(v->projet, sizeof(v->projet), mot(&s)); champ(v->vid, sizeof(v->vid), mot(&s)); champ(v->date, sizeof(v->date), mot(&s));
        v->type = *mot(&s); champ(v->numero, sizeof(v->numero), mot(&s)); champ(v->slug, sizeof(v->slug), mot(&s)); champ(v->titre, sizeof(v->titre), mot(&s));
        champ(v->chargeurs, sizeof(v->chargeurs), mot(&s)); champ(v->jeux, sizeof(v->jeux), mot(&s));
        while(s != NULL && v->nl < LIENS) {
            Lien *d = &v->lien[v->nl++];
            d->g = *mot(&s); champ(d->projet, sizeof(d->projet), mot(&s)); champ(d->slug, sizeof(d->slug), mot(&s)); champ(d->titre, sizeof(d->titre), mot(&s));
        }
    }
    free(t);
    return 0;
}
static void versionsGarder(void) {
    enum { LIGNE = 1700 + LIENS * 160 };
    char f[300], *t = NULL, *p;
    size_t n = 0, cap = 0;
    int i, k;
    for(i = 0; i < nversions; i++) {
        Version *v = &versions[i];
        if(n + LIGNE > cap) { if((p = realloc(t, cap = cap * 2 + LIGNE * 16)) == NULL) { free(t); return; } t = p; }
        n += sprintf(t + n, "%s|%s|%s|%s|%c|%s|%s|%s|%s|%s", v->sha1, v->projet, v->vid, v->date, v->type ? v->type : 'r', v->numero, v->slug, v->titre, v->chargeurs, v->jeux);
        for(k = 0; k < v->nl; k++) n += sprintf(t + n, "|%c|%s|%s|%s", v->lien[k].g, v->lien[k].projet, v->lien[k].slug, v->lien[k].titre);
        t[n++] = '\n'; t[n] = 0;
    }
    snprintf(f, sizeof(f), "%s/meta/versions.txt", racine);
    if(t != NULL) ecrireFichier(f, t);
    free(t);
}
static void listeDe(const Json *t, char *o, int max) {
    Json *v;
    o[0] = 0;
    for(v = t ? t->fils : NULL; v != NULL; v = v->suiv) if(v->txt && !strpbrk(v->txt, "|,\n")) ajouterMot(o, max, ",", v->txt);
}
static void versionDepuis(Version *o, const Json *v) {
    Json *d;
    champ(o->projet, sizeof(o->projet), jsonTexte(v, "project_id")); champ(o->vid, sizeof(o->vid), jsonTexte(v, "id"));
    champ(o->date, sizeof(o->date), jsonTexte(v, "date_published")); o->type = *jsonTexte(v, "version_type");
    champ(o->numero, sizeof(o->numero), jsonTexte(v, "version_number")); texteNettoyer(o->numero);
    listeDe(jsonCle(v, "loaders"), o->chargeurs, sizeof(o->chargeurs)); listeDe(jsonCle(v, "game_versions"), o->jeux, sizeof(o->jeux));
    for(d = jsonCle(v, "dependencies"), d = d ? d->fils : NULL; d != NULL && o->nl < LIENS; d = d->suiv) {
        const char *t = jsonTexte(d, "dependency_type"), *p = jsonTexte(d, "project_id"), *x = jsonTexte(d, "version_id");
        Lien *l = &o->lien[o->nl];
        if(strcmp(t, "required") != 0 && strcmp(t, "incompatible") != 0) continue;
        if(identifiantSur(p)) champ(l->projet, sizeof(l->projet), p); else if(!identifiantSur(x)) continue;
        if(identifiantSur(x)) champ(l->version, sizeof(l->version), x);
        l->g = *t; o->nl++;
    }
}
/* Les dépendances données par leur seul numéro de version : on demande leur projet. */
static void liensCompleter(void) {
    for(;;) {
        char l[3000], e[3300], u[3400];
        Json *j, *v;
        int i, k, n = 0, pris = 0, trouves = 0;
        for(i = 0; i < nversions && pris < 80; i++) for(k = 0; k < versions[i].nl && pris < 80; k++) {
            Lien *d = &versions[i].lien[k];
            if(d->projet[0] || !d->version[0]) continue;
            n += snprintf(l + n, sizeof(l) - n, "%s\"%s\"", pris ? "," : "[", d->version); pris++;
        }
        if(!pris) return;
        snprintf(l + n, sizeof(l) - n, "]"); encoder(l, e, sizeof(e));
        snprintf(u, sizeof(u), "https://api.modrinth.com/v2/versions?ids=%s", e);
        j = jsonLire(texteWeb(u));
        for(v = j && j->type == '[' ? j->fils : NULL; v != NULL; v = v->suiv) for(i = 0; i < nversions; i++) for(k = 0; k < versions[i].nl; k++) {
            Lien *d = &versions[i].lien[k];
            if(!d->projet[0] && strcmp(d->version, jsonTexte(v, "id")) == 0 && identifiantSur(jsonTexte(v, "project_id"))) { champ(d->projet, sizeof(d->projet), jsonTexte(v, "project_id")); trouves++; }
        }
        jsonLiberer(j);
        if(!trouves) return;
    }
}
static void versionsNommer(void) {
    static char ids[CONNUS][24];
    Projet *p;
    int i, k, x, n = 0;
    for(i = 0; i < nversions; i++) for(k = -1; k < versions[i].nl && n < CONNUS; k++) {
        const char *q = k < 0 ? versions[i].projet : versions[i].lien[k].projet;
        if(!identifiantSur(q) || projetConnu(q) != NULL) continue;
        for(x = 0; x < n && strcmp(ids[x], q) != 0; x++) ;
        if(x == n) snprintf(ids[n++], 24, "%s", q);
    }
    projetsDemander(ids, n);
    for(i = 0; i < nversions; i++) {
        Version *v = &versions[i];
        if((p = projetConnu(v->projet)) != NULL) { champ(v->slug, sizeof(v->slug), p->slug); champ(v->titre, sizeof(v->titre), p->titre); }
        for(k = 0; k < v->nl; k++) if((p = projetConnu(v->lien[k].projet)) != NULL) { champ(v->lien[k].slug, sizeof(v->lien[k].slug), p->slug); champ(v->lien[k].titre, sizeof(v->lien[k].titre), p->titre); }
    }
}

/* ---- les fichiers présents et ce que les jars disent d'eux-mêmes ---- */
enum { M_FABRIC = 1, M_QUILT = 2, M_FORGE = 4, M_NEO = 8, M_MCMOD = 16 };
#define DEPS_JAR 32
typedef struct { char id[64]; int genres; char (*fournis)[64]; int nf, capf; struct { char id[64], g; } dep[DEPS_JAR]; int nd; } Manifeste;
typedef struct { char nom[128], sha1[41]; int actif; Manifeste m; } Present;

static void fournit(Manifeste *m, const char *id) {
    void *p;
    if(!*id || strlen(id) > 63) return;
    if(m->nf == m->capf) { if((p = realloc(m->fournis, 64 * (m->capf * 2 + 16))) == NULL) return; m->fournis = p; m->capf = m->capf * 2 + 16; }
    champ(m->fournis[m->nf++], 64, id);
}
static void demande(Manifeste *m, const char *id, char g) {
    static const char *const fournisJeu[] = { "minecraft", "java", "forge", "neoforge", "fml", "mcp", "minecraftforge", "fabricloader", "fabric-loader", "quilt_loader", "quilt_base", "liteloader" };
    const char *s = strrchr(id, ':');
    int i;
    if(s != NULL) id = s + 1;
    for(i = 0; i < 12; i++) if(strcasecmp(id, fournisJeu[i]) == 0) return;
    if(!*id || strlen(id) > 63) return;
    for(i = 0; i < m->nd; i++) if(m->dep[i].g == g && strcasecmp(m->dep[i].id, id) == 0) return;
    if(m->nd < DEPS_JAR) { champ(m->dep[m->nd].id, 64, id); m->dep[m->nd++].g = g; }
}
static void principal(Manifeste *m, const char *id) { if(!m->id[0]) champ(m->id, sizeof(m->id), id); fournit(m, id); }
/* fabric.mod.json et quilt.mod.json. Une incompatibilité n'est retenue que si elle vaut pour toutes les versions. */
static void lireFabric(Manifeste *m, char *texte, int quilt, int fond) {
    Json *j = jsonLire(strdup(texte)), *q, *t;
    if(j == NULL) return;
    q = quilt ? jsonCle(j, "quilt_loader") : j;
    if(fond == 0) principal(m, jsonTexte(q, "id")); else fournit(m, jsonTexte(q, "id"));
    for(t = jsonCle(q, "provides"), t = t ? t->fils : NULL; t != NULL; t = t->suiv) fournit(m, t->txt ? t->txt : jsonTexte(t, "id"));
    if(fond == 0) {
        for(t = jsonCle(q, "depends"), t = t ? t->fils : NULL; t != NULL; t = t->suiv) {
            if(!quilt) demande(m, t->cle ? t->cle : "", 'r');
            else if(jsonTexte(t, "optional")[0] != 't') demande(m, t->txt ? t->txt : jsonTexte(t, "id"), 'r');
        }
        for(t = jsonCle(q, "breaks"), t = t ? t->fils : NULL; t != NULL; t = t->suiv) {
            const char *v = quilt ? jsonTexte(t, "versions") : t->txt ? t->txt : "";
            if(!quilt) { if(strcmp(v, "*") == 0) demande(m, t->cle ? t->cle : "", 'i'); }
            else if(t->txt) demande(m, t->txt, 'i');
            else if(jsonCle(t, "versions") == NULL || strcmp(v, "*") == 0) demande(m, jsonTexte(t, "id"), 'i');
        }
    }
    jsonLiberer(j);
}
/* « cle = "valeur" » d'une ligne TOML ; rend 0 si la ligne ne pose pas cette clé. */
static int toml(const char *l, const char *cle, char *o, int max) {
    size_t n = strlen(cle);
    const char *f;
    if(strncmp(l, cle, n) != 0) return 0;
    for(l += n; *l == ' ' || *l == '\t'; l++) ;
    if(*l++ != '=') return 0;
    for(; *l == ' ' || *l == '\t'; l++) ;
    if(*l == '"' || *l == '\'') { f = strchr(l + 1, *l); snprintf(o, max, "%.*s", f ? (int)(f - l - 1) : 0, l + 1); }
    else snprintf(o, max, "%.*s", (int)strcspn(l, " \t\r#"), l);
    return 1;
}
/* META-INF/mods.toml et neoforge.mods.toml : [[mods]] puis [[dependencies.xxx]]. */
static void lireToml(Manifeste *m, char *t, int fond) {
    char id[64] = "", type[24] = "", plage[64] = "", cote[16] = "", obligatoire[8] = "", v[64], *l, *suite, *bloc = NULL, fin[4] = "";
    int section = 0;            /* 1 : [[mods]], 2 : une dépendance */
    for(l = t; ; l = suite) {
        suite = NULL;
        if(l != NULL) { if((suite = strchr(l, '\n')) != NULL) *suite++ = 0; while(*l == ' ' || *l == '\t') l++; }
        if(l != NULL && fin[0]) { if(strstr(l, fin)) fin[0] = 0; continue; }       /* texte sur plusieurs lignes */
        if(l == NULL || *l == '[') {
            if(section == 2 && fond == 0 && strcmp(cote, "SERVER") != 0) {
                if(strcmp(type, "incompatible") == 0) { if(!plage[0] || strcmp(plage, "[0,)") == 0) demande(m, id, 'i'); }
                else if(*type ? strcmp(type, "required") == 0 : obligatoire[0] == 't') demande(m, id, 'r');
            }
            id[0] = type[0] = plage[0] = cote[0] = obligatoire[0] = 0;
            if(l == NULL) return;
            section = strncmp(l, "[[mods]]", 8) == 0 ? 1 : strncmp(l, "[[dependencies.", 15) == 0 ? 2 : 0;
            continue;
        }
        if((bloc = strstr(l, "'''")) != NULL || (bloc = strstr(l, "\"\"\"")) != NULL) { if(strstr(bloc + 3, *bloc == '\'' ? "'''" : "\"\"\"") == NULL) strcpy(fin, *bloc == '\'' ? "'''" : "\"\"\""); continue; }
        if(section == 1 && toml(l, "modId", v, sizeof(v))) { if(fond == 0) principal(m, v); else fournit(m, v); }
        else if(section == 2) {
            if(!toml(l, "modId", id, sizeof(id)) && !toml(l, "type", type, sizeof(type)) && !toml(l, "versionRange", plage, sizeof(plage)) && !toml(l, "side", cote, sizeof(cote)))
                toml(l, "mandatory", obligatoire, sizeof(obligatoire));
            { char *c; for(c = type; *c; c++) *c = tolower((unsigned char)*c); }
        }
    }
}
/* mcmod.info (Forge jusqu'à 1.12) : souvent du JSON avec des retours à la ligne dans les textes. */
static void lireMcmod(Manifeste *m, char *texte, int fond) {
    char *c = strdup(texte), *p, *s;
    Json *j, *t, *d;
    int premier = fond == 0;
    if(c == NULL) return;
    for(p = c; *p; p++) if((unsigned char)*p < 32) *p = ' ';
    j = jsonLire(c);
    if(j == NULL) return;
    t = j->type == '[' ? j : jsonCle(j, "modList");
    for(t = t ? t->fils : NULL; t != NULL; t = t->suiv) {
        if(premier) principal(m, jsonTexte(t, "modid")); else fournit(m, jsonTexte(t, "modid"));
        premier = 0;
        if(fond || jsonTexte(t, "useDependencyInformation")[0] != 't') continue;
        for(d = jsonCle(t, "requiredMods"), d = d ? d->fils : NULL; d != NULL; d = d->suiv) if(d->txt) {
            char b[64];
            snprintf(b, sizeof(b), "%s", d->txt);
            if((s = strchr(b, '@')) != NULL) *s = 0;
            demande(m, b, 'r');
        }
    }
    jsonLiberer(j);
}
/* Les jars rangés dans META-INF (jar-in-jar) ne comptent que pour ce qu'ils apportent. */
/* Le chargeur de l'instance (posé par modsVerifier) : un jar fait pour plusieurs n'est lu que pour celui-là. 0 : tous. */
static int genresVoulus;
static int genreDe(const char *nom) {
    static const struct { const char *nom; int genre; } fichiers[] = { { "fabric.mod.json", M_FABRIC }, { "quilt.mod.json", M_QUILT }, { "META-INF/mods.toml", M_FORGE }, { "META-INF/neoforge.mods.toml", M_NEO }, { "mcmod.info", M_MCMOD } };
    int i;
    for(i = 0; i < 5; i++) if(strcmp(nom, fichiers[i].nom) == 0) return fichiers[i].genre;
    return 0;
}
static void lireJar(Manifeste *m, Zip *source, int fond);
/* Un gros jar rangé dans un autre passe par un fichier. */
static void lireEmboite(Manifeste *m, const Zip *ou, int fond) {
    char f[400];
    Zip z;
    snprintf(f, sizeof(f), "%s/meta/emboite%d.jar", racine, fond);
    if(zipExtraire(ou, f) == 0 && zipOuvrir(&z, f) == 0) lireJar(m, &z, fond + 1);
    unlink(f);
}
/* z est refermée ici. */
static void lireJar(Manifeste *m, Zip *source, int fond) {
    char nom[400], *c;
    long t;
    Zip z, avant;
    int presents = 0, garder;
    z = *source;
    avant = z;
    while(zipSuivante(&z, nom, sizeof(nom), &c, &t, "") > 0) { presents |= genreDe(nom); free(c); }
    z = avant;
    /* NeoForge lit encore mods.toml quand le jar n'a pas le sien */
    garder = genresVoulus;
    if(garder == M_NEO && !(presents & M_NEO)) garder = M_FORGE;
    if(!(presents & garder)) garder = presents;      /* rien pour ce chargeur : on lit tout, pour le dire */
    if(fond == 0) m->genres |= presents;
    for(;;) {
        int genre, emboite;
        avant = z;
        if(zipSuivante(&z, nom, sizeof(nom), &c, &t, "") <= 0) break;
        genre = genreDe(nom) & garder;
        emboite = fond < 2 && strncmp(nom, "META-INF/", 9) == 0 && finit(nom, ".jar");
        if(!genre && !emboite) continue;
        if(emboite && t > ZIP_MEMOIRE) { lireEmboite(m, &avant, fond); continue; }
        z = avant;
        if(zipSuivante(&z, nom, sizeof(nom), &c, &t, NULL) <= 0) break;
        if(c == NULL) continue;
        if(emboite) {
            Zip d;
            if(zipMemoire(&d, c, t) == 0) lireJar(m, &d, fond + 1);
        } else {
            if(genre == M_FABRIC || genre == M_QUILT) lireFabric(m, c, genre == M_QUILT, fond);
            else if(genre == M_MCMOD) lireMcmod(m, c, fond);
            else lireToml(m, c, fond);
        }
        free(c);
    }
    zipFermer(source);
}
static void presentsLiberer(Present *p, int n) { while(n > 0) free(p[--n].m.fournis); free(p); }
/* Les fichiers d'une sorte, avec leur empreinte ; lireJars : avec leur manifeste. */
static int presentsLire(const char *id, int quoi, Present **o, int lireJars) {
    char d[600], f[900];
    struct dirent *e;
    Present *p = NULL, *q;
    DIR *dir;
    int n = 0, cap = 0;
    *o = NULL;
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/%s", racine, id, dossierDe[quoi]);
    if((dir = opendir(d)) == NULL) return 0;
    while(n < CONNUS && (e = readdir(dir)) != NULL) {
        const char *s;
        if(!estContenu(quoi, e->d_name)) continue;
        snprintf(f, sizeof(f), "%s/%s", d, e->d_name);
        if((s = empreinteJar(f, 1)) == NULL) continue;
        if(n == cap) { if((q = realloc(p, sizeof(*p) * (cap = cap * 2 + 32))) == NULL) break; p = q; }
        memset(&p[n], 0, sizeof(*p));
        snprintf(p[n].nom, sizeof(p[n].nom), "%s", e->d_name); snprintf(p[n].sha1, 41, "%s", s); p[n].actif = !finit(e->d_name, ".disabled");
        if(lireJars) {
            Zip z;
            if(zipOuvrir(&z, f) == 0) lireJar(&p[n].m, &z, 0);
        }
        n++;
    }
    closedir(dir);
    *o = p;
    return n;
}
/* Demande à Modrinth les versions de ces fichiers. -1 : pas de réseau, ce qui est gardé reste. */
static int versionsRelever(const Present *p, int n) {
    int i, k, x, rc = 0, neuf = 0;
    if(versionsCharger() != 0) return -1;
    memoireLire();
    for(i = 0; i < n; i += 100) {
        char *corps = malloc(100 * 45 + 64), *t;
        Json *j, *v;
        if(corps == NULL) return -1;
        k = sprintf(corps, "{\"algorithm\":\"sha1\",\"hashes\":[");
        for(x = i; x < n && x < i + 100; x++) k += sprintf(corps + k, "%s\"%s\"", x > i ? "," : "", p[x].sha1);
        sprintf(corps + k, "]}");
        t = envoyerWeb("https://api.modrinth.com/v2/version_files", corps);
        free(corps);
        if((j = jsonLire(t)) == NULL) { rc = -1; break; }
        for(v = j->type == '{' ? j->fils : NULL; v != NULL; v = v->suiv) {
            if(strlen(v->cle) != 40 || !identifiantSur(jsonTexte(v, "project_id"))) continue;
            if(empreinteProjet(v->cle) == NULL) { empreinteNoter(v->cle, jsonTexte(v, "project_id")); neuf = 1; }
            versionDepuis(versionNeuve(v->cle), v);
        }
        jsonLiberer(j);
    }
    if(rc == 0 && n > 0) { liensCompleter(); versionsNommer(); versionsGarder(); }
    if(neuf) memoireEcrire();
    return rc;
}

/* ---- mises à jour ---- */
typedef struct { MiseAJour pub; char url[600], fichier[128], sha1[41]; } Neuve;
static int chercherNeuves(const char *id, int quoi, Neuve *o, int max) {
    static const char *const types[] = { "[\"release\"]", "[\"release\",\"beta\"]", "[\"release\",\"beta\",\"alpha\"]" };
    char mc[32], a[80];
    const char *c;
    Present *p;
    int n, i, g, nb = 0;
    if(quoi < 0 || quoi >= CONTENU_NB || (c = contenuCadre(id, quoi, mc)) == NULL) return -1;
    avance.erreur[0] = 0;
    n = presentsLire(id, quoi, &p, 0);
    if(versionsRelever(p, n) != 0) { presentsLiberer(p, n); return -1; }
    snprintf(a, sizeof(a), "[%s]", chargeursDe(quoi, c));
    for(g = 0; g < 3 && nb >= 0; g++) {
        char *corps = malloc(n * 45 + 300), *t;
        Json *j, *v;
        int k, pris = 0;
        if(corps == NULL) { nb = -1; break; }
        k = sprintf(corps, "{\"algorithm\":\"sha1\",\"loaders\":%s,\"game_versions\":[\"%s\"],\"version_types\":%s,\"hashes\":[", a, mc, types[g]);
        for(i = 0; i < n; i++) {
            Version *x = versionDe(p[i].sha1);
            if(x != NULL && (x->type == 'a' ? 2 : x->type == 'b' ? 1 : 0) == g) k += sprintf(corps + k, "%s\"%s\"", pris++ ? "," : "", p[i].sha1);
        }
        if(!pris) { free(corps); continue; }
        sprintf(corps + k, "]}");
        t = envoyerWeb("https://api.modrinth.com/v2/version_files/update", corps);
        free(corps);
        if((j = jsonLire(t)) == NULL) { nb = -1; break; }
        for(v = j->type == '{' ? j->fils : NULL; v != NULL && nb < max; v = v->suiv) {
            Version *x = versionDe(v->cle);
            Json *d, *f;
            const char *nom, *sha, *url;
            for(i = 0; i < n && strcmp(p[i].sha1, v->cle) != 0; i++) ;
            if(i == n || x == NULL || strcmp(jsonTexte(v, "id"), x->vid) == 0 || strcmp(jsonTexte(v, "project_id"), x->projet) != 0) continue;
            {   /* jamais en arrière, sauf si la version présente ne va pas avec ce Minecraft */
                char jeux[1220], m[40];
                snprintf(jeux, sizeof(jeux), ",%s,", x->jeux); snprintf(m, sizeof(m), ",%s,", mc);
                if(strcmp(jsonTexte(v, "date_published"), x->date) <= 0 && strstr(jeux, m) != NULL) continue;
            }
            for(f = jsonCle(v, "files"), f = f ? f->fils : NULL, d = f; f != NULL; f = f->suiv) if(jsonTexte(f, "primary")[0] == 't') { d = f; break; }
            nom = jsonTexte(d, "filename"); sha = jsonTexte(jsonCle(d, "hashes"), "sha1"); url = jsonTexte(d, "url");
            if(d == NULL || !nomSur(nom) || strchr(nom, '/') || strlen(nom) >= 112 || !finit(nom, quoi == CONTENU_MODS ? ".jar" : ".zip") || strlen(sha) != 40 || !hotePermis(url) || atol(jsonTexte(d, "size")) <= 0) continue;
            for(k = 0; k < n && strcmp(p[k].sha1, sha) != 0; k++) ;
            if(k < n) continue;         /* la nouvelle est déjà là : c'est un doublon, pas une mise à jour */
            for(k = 0; k < nb && strcmp(o[k].sha1, sha) != 0; k++) ;
            if(k < nb) continue;        /* deux anciens du même : un seul devient le nouveau, l'autre restera un doublon */
            memset(&o[nb], 0, sizeof(*o));
            snprintf(o[nb].pub.fichier, sizeof(o[nb].pub.fichier), "%s", p[i].nom); snprintf(o[nb].pub.projet, 24, "%s", x->projet);
            snprintf(o[nb].pub.nom, sizeof(o[nb].pub.nom), "%s", x->titre[0] ? x->titre : p[i].nom);
            snprintf(o[nb].pub.ancienne, sizeof(o[nb].pub.ancienne), "%s", x->numero);
            champ(o[nb].pub.nouvelle, sizeof(o[nb].pub.nouvelle), jsonTexte(v, "version_number")); texteNettoyer(o[nb].pub.nouvelle);
            o[nb].pub.taille = atol(jsonTexte(d, "size"));
            snprintf(o[nb].url, sizeof(o[nb].url), "%s", url); snprintf(o[nb].fichier, sizeof(o[nb].fichier), "%s", nom); snprintf(o[nb].sha1, 41, "%s", sha);
            nb++;
        }
        jsonLiberer(j);
    }
    presentsLiberer(p, n);
    return nb;
}
int contenuMisesAJour(const char *id, int quoi, MiseAJour *m, int max) {
    Neuve *o = max > 0 ? calloc(max, sizeof(*o)) : NULL;
    int i, n = o != NULL ? chercherNeuves(id, quoi, o, max) : -1;
    for(i = 0; i < n; i++) m[i] = o[i].pub;
    free(o);
    return n;
}
/* L'ancien fichier n'est retiré qu'une fois le nouveau reçu en entier et son empreinte vérifiée. */
int contenuMettreAJour(const char *id, int quoi, const char *fichier) {
    Neuve *o = calloc(CONNUS, sizeof(*o));
    char d[600], vers[800], neuf[830], ancien[800];
    int i, n, faits = 0, rates = 0, rc;
    if(o == NULL) return -1;
    avance.arret = 0; etape("Mises à jour");
    if((n = chercherNeuves(id, quoi, o, CONNUS)) < 0) { free(o); return -1; }
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/%s", racine, id, dossierDe[quoi]);
    for(i = 0; i < n; i++) {
        if(fichier != NULL && strcmp(fichier, o[i].pub.fichier) != 0) { o[i].url[0] = 0; continue; }
        snprintf(neuf, sizeof(neuf), "%s/%s%s.neuf.tmp", d, o[i].fichier, finit(o[i].pub.fichier, ".disabled") ? ".disabled" : "");
        unlink(neuf);
        tache(o[i].url, neuf, o[i].sha1, o[i].pub.taille);
    }
    rc = lancerTaches("Mises à jour");
    for(i = 0; i < n; i++) {
        const char *eteint = finit(o[i].pub.fichier, ".disabled") ? ".disabled" : "", *s;
        if(!o[i].url[0]) continue;
        snprintf(vers, sizeof(vers), "%s/%s%s", d, o[i].fichier, eteint); snprintf(neuf, sizeof(neuf), "%s.neuf.tmp", vers); snprintf(ancien, sizeof(ancien), "%s/%s", d, o[i].pub.fichier);
        if(tailleDe(neuf) != o[i].pub.taille) { unlink(neuf); strcat(neuf, ".tmp"); unlink(neuf); rates++; continue; }     /* un mod est petit : pas de morceau qui traîne dans son dossier */
        /* un autre fichier du même nom n'est jamais écrasé */
        if(strcmp(vers, ancien) != 0 && tailleDe(vers) >= 0 && ((s = empreinteJar(vers, 1)) == NULL || strcmp(s, o[i].sha1) != 0)) { unlink(neuf); erreur("impossible de changer %s", o[i].fichier); rates++; continue; }
        if(rename(neuf, vers) != 0) { unlink(neuf); erreur("ecriture impossible : %s", vers); rates++; continue; }
        if(strcmp(vers, ancien) != 0) unlink(ancien);
        faits++;
    }
    free(o);
    if(faits) contenuIdentifier(id, quoi);
    if(rc != 0 || rates) return -1;
    avance.erreur[0] = 0;
    return faits;
}

/* ---- vérification des dépendances ---- */
static int memeMod(const char *id, const char *slug) {
    static const char *const autres[][2] = { { "fabric", "fabric-api" }, { "fabric_api", "fabric-api" }, { "architectury", "architectury-api" }, { "cloth_config", "cloth-config" }, { "cloth-config2", "cloth-config" },
        { "yet_another_config_lib_v3", "yacl" }, { "kotlinforforge", "kotlin-for-forge" }, { "quilted_fabric_api", "qsl" }, { "forgeconfigapiport", "forge-config-api-port" }, { "puzzleslib", "puzzles-lib" } };
    size_t n = strlen(id);
    int i;
    if(!*slug) return 0;
    if(strcasecmp(id, slug) == 0) return 1;
    for(i = 0; i < 10; i++) if(strcasecmp(id, autres[i][0]) == 0 && strcasecmp(slug, autres[i][1]) == 0) return 1;
    /* les modules de Fabric API : fabric-rendering-v1... */
    return strcmp(slug, "fabric-api") == 0 && strncmp(id, "fabric-", 7) == 0 && (strcmp(id, "fabric-api-base") == 0 || (n > 3 && id[n - 3] == '-' && id[n - 2] == 'v' && isdigit((unsigned char)id[n - 1])));
}
static const char *slugDe(const char *id) {
    static const char *const s[] = { "fabric-api", "architectury-api", "cloth-config", "yacl", "kotlin-for-forge", "qsl", "forge-config-api-port", "puzzles-lib" };
    int i;
    for(i = 0; i < 8; i++) if(memeMod(id, s[i])) return s[i];
    return id;
}
/* Ce fichier apporte-t-il le mod id (manifeste) ou le projet (Modrinth) ? */
static int apporte(const Present *p, const char *modid, const char *projet, const char *slug) {
    Version *v = versionDe(p->sha1);
    const char *q = empreinteProjet(p->sha1);
    int i;
    if(projet && *projet && ((v && strcmp(v->projet, projet) == 0) || (q && strcmp(q, projet) == 0))) return 1;
    for(i = 0; i < p->m.nf; i++) {
        if(modid && strcasecmp(p->m.fournis[i], modid) == 0) return 1;
        if(slug && memeMod(p->m.fournis[i], slug)) return 1;
    }
    return modid != NULL && v != NULL && memeMod(modid, v->slug);
}
static int dansListe(const char *liste, const char *mot_) {
    char a[1220], b[48];
    snprintf(a, sizeof(a), ",%s,", liste); snprintf(b, sizeof(b), ",%s,", mot_);
    return strstr(a, b) != NULL;
}
typedef struct { char mc[32]; const char *c; int genres; } Cadre;
/* 1 : le fichier est fait pour un autre chargeur. */
static int autreChargeur(const Present *p, const Cadre *k) {
    Version *v = versionDe(p->sha1);
    if(v != NULL && v->chargeurs[0])
        return !(dansListe(v->chargeurs, k->c) || ((strcmp(k->c, "quilt") == 0 || strcmp(k->c, "legacy-fabric") == 0) && dansListe(v->chargeurs, "fabric")));
    return p->m.genres && !(p->m.genres & k->genres);
}
static const char *nomPresent(const Present *p) {
    Version *v = versionDe(p->sha1);
    return v && v->titre[0] ? v->titre : p->m.id[0] ? p->m.id : p->nom;
}
static Probleme *probleme(Probleme *o, int *n, int max, int sorte, int gravite, const Present *p, const char *cible) {
    static Probleme rebut;
    Probleme *x = *n < max ? &o[(*n)++] : &rebut;
    memset(x, 0, sizeof(*x));
    x->sorte = sorte; x->gravite = gravite;
    champ(x->mod, sizeof(x->mod), nomPresent(p)); champ(x->fichier, sizeof(x->fichier), p->nom); champ(x->cible, sizeof(x->cible), cible);
    return x;
}
/* Une dépendance obligatoire : rien à dire si un mod actif l'apporte ; sinon éteinte, ou manquante. */
static void exigee(Probleme *o, int *n, int max, const Present *p, int nb, int i, const Cadre *k, const char *modid, const char *projet, const char *slug, const char *titre) {
    Probleme *x;
    char t[240];
    int j, eteint = -1;
    for(j = 0; j < nb; j++) if(apporte(&p[j], modid, projet, slug)) {
        if(p[j].actif) return;
        if(eteint < 0 && !autreChargeur(&p[j], k)) eteint = j;
    }
    /* déjà dit, d'après Modrinth : le manifeste le redit */
    if(modid) for(j = 0; j < *n; j++) if((o[j].sorte == PB_MANQUANTE || o[j].sorte == PB_ETEINTE) && strcmp(o[j].fichier, p[i].nom) == 0
            && (memeMod(modid, o[j].slug) || (eteint >= 0 && strcmp(o[j].cibleFichier, p[eteint].nom) == 0))) return;
    if(eteint >= 0) {
        x = probleme(o, n, max, PB_ETEINTE, 2, &p[i], nomPresent(&p[eteint]));
        champ(x->cibleFichier, sizeof(x->cibleFichier), p[eteint].nom);
        snprintf(t, sizeof(t), _T("%s est éteint, alors que ce mod en a besoin."), x->cible);
    } else {
        x = probleme(o, n, max, PB_MANQUANTE, 2, &p[i], titre);
        snprintf(t, sizeof(t), _T("Il manque %s, dont ce mod a besoin."), x->cible);
    }
    champ(x->texte, sizeof(x->texte), t); champ(x->projet, sizeof(x->projet), projet ? projet : ""); champ(x->slug, sizeof(x->slug), slug ? slug : slugDe(modid));
    x->reparable = 1;
    /* jamais de Sodium ni d'Embeddium d'office : ils ne marchent pas ici */
    if(strcmp(x->projet, SODIUM) == 0 || strcmp(x->projet, EMBEDDIUM) == 0 || strcasecmp(x->slug, "sodium") == 0 || strcasecmp(x->slug, "embeddium") == 0 || strcasecmp(x->slug, "rubidium") == 0) {
        x->reparable = 0;
        snprintf(t, sizeof(t), _T("%s demande OpenGL 4.5 : problème connu sur PS4."), x->cible); champ(x->texte, sizeof(x->texte), t);
    }
}
static void incompatibles(Probleme *o, int *n, int max, const Present *a, const Present *b) {
    Probleme *x;
    char t[240];
    int j;
    for(j = 0; j < *n; j++) if(o[j].sorte == PB_INCOMPATIBLE && ((strcmp(o[j].fichier, a->nom) == 0 && strcmp(o[j].cibleFichier, b->nom) == 0) || (strcmp(o[j].fichier, b->nom) == 0 && strcmp(o[j].cibleFichier, a->nom) == 0))) return;
    x = probleme(o, n, max, PB_INCOMPATIBLE, 2, a, nomPresent(b));
    champ(x->cibleFichier, sizeof(x->cibleFichier), b->nom);
    snprintf(t, sizeof(t), _T("Ne fonctionne pas avec %s."), x->cible); champ(x->texte, sizeof(x->texte), t);
}
static int parGravite(const void *a, const void *b) {
    const Probleme *x = a, *y = b;
    return x->gravite != y->gravite ? y->gravite - x->gravite : strcasecmp(x->mod, y->mod);
}
int modsVerifier(const char *id, Probleme *o, int max, int *horsLigne) {
    Cadre k;
    Present *p;
    Probleme *x;
    char t[240];
    int nb, i, j, d, n = 0;
    if((k.c = cadre(id, k.mc)) == NULL || !nomSur(id)) return -1;
    avance.erreur[0] = 0; etape("Vérification des mods");
    k.genres = strcmp(k.c, "forge") == 0 ? (comparer(k.mc, "1.13") < 0 ? M_MCMOD : M_FORGE) : strcmp(k.c, "neoforge") == 0 ? (comparer(k.mc, "1.20.5") < 0 ? M_FORGE : M_NEO)
             : strcmp(k.c, "quilt") == 0 ? M_FABRIC | M_QUILT : strcmp(k.c, "liteloader") == 0 ? 0 : M_FABRIC;
    genresVoulus = k.genres;
    nb = presentsLire(id, CONTENU_MODS, &p, 1);
    d = versionsRelever(p, nb) != 0;
    if(horsLigne) *horsLigne = d;
    if(versions == NULL) { presentsLiberer(p, nb); return erreur("memoire insuffisante"); }
    avance.erreur[0] = 0;
    for(i = 0; i < nb; i++) {
        Version *v = versionDe(p[i].sha1);
        if(!p[i].actif) continue;
        if(autreChargeur(&p[i], &k)) {
            char pour[64] = "";
            if(v && v->chargeurs[0]) snprintf(pour, sizeof(pour), "%.60s", v->chargeurs);
            else snprintf(pour, sizeof(pour), "%s", p[i].m.genres & M_FABRIC ? "Fabric" : p[i].m.genres & M_QUILT ? "Quilt" : p[i].m.genres & M_NEO ? "NeoForge" : "Forge");
            x = probleme(o, &n, max, PB_CHARGEUR, 2, &p[i], pour);
            snprintf(t, sizeof(t), _T("Fait pour un autre chargeur de mods (%s)."), pour); champ(x->texte, sizeof(x->texte), t);
            continue;                   /* ses dépendances sont celles d'un autre chargeur */
        }
        if(v && v->jeux[0] && !dansListe(v->jeux, k.mc)) {
            const char *s = strrchr(v->jeux, ',');
            x = probleme(o, &n, max, PB_VERSION, 1, &p[i], s ? s + 1 : v->jeux);
            snprintf(t, sizeof(t), _T("Prévu pour Minecraft %s, pas pour %s."), x->cible, k.mc); champ(x->texte, sizeof(x->texte), t);
        }
        for(d = 0; v && d < v->nl; d++) {
            Lien *l = &v->lien[d];
            if(!l->projet[0]) continue;
            if(l->g == 'r') exigee(o, &n, max, p, nb, i, &k, NULL, l->projet, l->slug, l->titre[0] ? l->titre : l->projet);
            else for(j = 0; j < nb; j++) if(j != i && p[j].actif && apporte(&p[j], NULL, l->projet, NULL)) incompatibles(o, &n, max, &p[i], &p[j]);
        }
        for(d = 0; d < p[i].m.nd; d++) {
            const char *m = p[i].m.dep[d].id;
            if(p[i].m.dep[d].g == 'r') exigee(o, &n, max, p, nb, i, &k, m, NULL, NULL, slugDe(m));
            else for(j = 0; j < nb; j++) if(j != i && p[j].actif && apporte(&p[j], m, NULL, NULL)) incompatibles(o, &n, max, &p[i], &p[j]);
        }
        for(j = 0; j < i; j++) {
            Version *w = versionDe(p[j].sha1);
            int meme = p[i].m.id[0] && p[j].m.id[0] ? strcasecmp(p[i].m.id, p[j].m.id) == 0 : v && w && strcmp(v->projet, w->projet) == 0;
            if(!p[j].actif || !meme) continue;
            x = probleme(o, &n, max, PB_DOUBLON, 2, &p[i], p[j].nom);
            champ(x->cibleFichier, sizeof(x->cibleFichier), p[j].nom);
            snprintf(t, sizeof(t), _T("En double avec %s : n'en gardez qu'un."), p[j].nom); champ(x->texte, sizeof(x->texte), t);
            break;
        }
    }
    presentsLiberer(p, nb);
    qsort(o, n, sizeof(*o), parGravite);
    return n;
}
/* Ce projet, ou le mod de ce nom : l'identifiant Modrinth, vide si introuvable. */
static void projetDe(const Probleme *x, char *o) {
    char u[200];
    Json *j;
    o[0] = 0;
    if(identifiantSur(x->projet)) { strcpy(o, x->projet); return; }
    if(!*x->slug || strspn(x->slug, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") != strlen(x->slug)) return;
    snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s", x->slug);
    if((j = jsonLire(texteWeb(u))) != NULL && identifiantSur(jsonTexte(j, "id"))) snprintf(o, 24, "%s", jsonTexte(j, "id"));
    jsonLiberer(j);
}
/* Installe ce qui manque et rallume ce qui est éteint. Ne retire rien. */
int modsReparer(const char *id) {
    enum { MAXI = 200 };
    Probleme *o = malloc(sizeof(*o) * MAXI);
    char mc[32], refus[sizeof(avance.erreur)] = "", (*faitsDeja)[24] = calloc(MAXI, 24);
    const char *c = cadre(id, mc);
    int tour, total = 0, nfaits = 0;
    if(o == NULL || faitsDeja == NULL || c == NULL || !nomSur(id)) { free(o); free(faitsDeja); return -1; }
    avance.arret = 0;
    for(tour = 0; tour < 4 && !avance.arret; tour++) {
        char *verifier[64], id_[64][64];
        int i, k, n, neuf = 0, nv = 0;
        if((n = modsVerifier(id, o, MAXI, NULL)) < 0) break;
        for(i = 0; i < n; i++) if(o[i].sorte == PB_ETEINTE && o[i].reparable) {
            char f[900];
            snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/mods/%s", racine, id, o[i].cibleFichier);
            if(tailleDe(f) >= 0 && contenuBasculer(id, CONTENU_MODS, o[i].cibleFichier) == 0) { total++; neuf++; }
        }
        for(i = 0; i < n && !avance.arret; i++) if(o[i].sorte == PB_MANQUANTE && o[i].reparable) {
            char projet[24], vus[32][32];
            int avant = ntaches, nvus = 0;
            projetDe(&o[i], projet);
            if(!projet[0]) { if(!refus[0]) { erreur("%s introuvable sur Modrinth", o[i].cible); snprintf(refus, sizeof(refus), "%s", avance.erreur); } continue; }
            for(k = 0; k < nfaits && strcmp(faitsDeja[k], projet) != 0; k++) ;
            if(k < nfaits || nfaits == MAXI) continue;
            snprintf(faitsDeja[nfaits++], 24, "%s", projet);
            avance.erreur[0] = 0;
            if(prendreMod(id, projet, mc, c, vus, &nvus) != 0) { abandonnerTaches(avant); if(!refus[0]) snprintf(refus, sizeof(refus), "%s : %.200s", o[i].cible, avance.erreur); continue; }
            if(!o[i].projet[0] && ntaches > avant && nv < 64) { verifier[nv] = strdup(taches[avant].vers); snprintf(id_[nv++], 64, "%s", o[i].slug); }
        }
        k = ntaches;
        if(k > 0) { if(lancerTaches("Mods") == 0) { total += avance.total; neuf += avance.total; } else { if(!refus[0]) snprintf(refus, sizeof(refus), "%s", avance.erreur); } }
        /* trouvé par son seul nom : s'il n'apporte pas le mod attendu, on l'éteint */
        for(i = 0; i < nv; i++) {
            Zip z;
            Manifeste m;
            memset(&m, 0, sizeof(m));
            if(zipOuvrir(&z, verifier[i]) == 0) {
                lireJar(&m, &z, 0);
                for(k = 0; k < m.nf && !memeMod(m.fournis[k], id_[i]); k++) ;
                if(k == m.nf) {
                    contenuBasculer(id, CONTENU_MODS, strrchr(verifier[i], '/') + 1);
                    if(!refus[0]) { erreur("%s introuvable sur Modrinth", id_[i]); snprintf(refus, sizeof(refus), "%s", avance.erreur); }
                    total--;
                }
                free(m.fournis);
            }
            free(verifier[i]);
        }
        if(!neuf) break;
    }
    free(o); free(faitsDeja);
    if(avance.arret) return erreur("annule");
    if(refus[0]) { snprintf(avance.erreur, sizeof(avance.erreur), "%s", refus); return -1; }
    avance.erreur[0] = 0;
    return total;
}

/* ---- mods d'optimisation conseillés ----
 * Peu de mods, qui gagnent de la mémoire ou du temps de calcul côté joueur. Pas de C2ME ni de semblables : ils ouvrent des fils
 * d'exécution, et la PS4 n'en accepte qu'une centaine. Pas de Sodium : c'est au modpack d'en décider. */
static const struct { const char *projet, *modid, *titre, *texte; int image; } conseils[] = {
    { "uXXizFIs", "ferritecore", "FerriteCore", "Réduit la mémoire prise par les blocs et les modèles.", 0 },
    { "nmDcB62a", "modernfix", "ModernFix", "Démarrage plus court et moins de mémoire.", 0 },
    { "gvQqBUqZ", "lithium", "Lithium", "Allège les calculs du monde : créatures, blocs et physique.", 0 },
    { "NNAgCjsB", "entityculling", "Entity Culling", "Ne dessine pas ce qui est caché derrière un mur.", 1 },
    { "5ZwdcRci", "immediatelyfast", "ImmediatelyFast", "Accélère l'affichage des textes, des menus et des créatures.", 1 },
    { "g96Z4WVZ", "badoptimizations", "BadOptimizations", "Évite des calculs d'image inutiles.", 1 } };
static void conseilsFichier(const char *id, char *f, size_t n) { snprintf(f, n, "%s/instances/%s/conseils_vus.txt", racine, id); }
int conseilsVus(const char *id) { char f[700]; conseilsFichier(id, f, sizeof(f)); return tailleDe(f) >= 0; }
void conseilsMarquer(const char *id) {
    char f[700]; FILE *o;
    if(!nomSur(id)) return;
    conseilsFichier(id, f, sizeof(f));
    if((o = fopen(f, "wb")) != NULL) { fputs("1\n", o); fclose(o); }
}
int modsConseilles(const char *id, Ligne *l, int max) {
    char mc[32], a[80], e[240], u[400];
    const char *c = cadre(id, mc);
    Present *p;
    Json *j;
    int nb, i, k, n = 0, optifine = 0, echecs = 0;
    if(c == NULL || !nomSur(id)) return -1;
    avance.erreur[0] = 0; etape("Mods conseillés");
    nb = presentsLire(id, CONTENU_MODS, &p, 1);
    versionsRelever(p, nb); avance.erreur[0] = 0;
    for(k = 0; k < nb; k++) if(p[k].actif && strncasecmp(p[k].nom, "optifine", 8) == 0) optifine = 1;
    snprintf(a, sizeof(a), "[%s]", chargeursDe(CONTENU_MODS, c)); encoder(a, e, sizeof(e));
    for(i = 0; i < (int)(sizeof(conseils) / sizeof(*conseils)) && n < max && !avance.arret; i++) {
        if(conseils[i].image && optifine) continue;                 /* OptiFine touche au même code */
        /* éteint compte comme présent : quelqu'un l'a voulu ainsi. Canary et Radium sont des copies de Lithium. */
        for(k = 0; k < nb && !apporte(&p[k], conseils[i].modid, conseils[i].projet, conseils[i].modid)
                && !(i == 2 && (apporte(&p[k], "canary", NULL, "canary") || apporte(&p[k], "radium", NULL, "radium"))); k++) ;
        if(k < nb) continue;
        snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/version?game_versions=%%5B%%22%s%%22%%5D&loaders=%s", conseils[i].projet, mc, e);
        if((j = jsonLire(texteWeb(u))) == NULL) { if(++echecs == 2) break; continue; }       /* sans réseau : on n'insiste pas */
        if(j->fils != NULL) {
            memset(&l[n], 0, sizeof(*l));
            snprintf(l[n].id, sizeof(l[n].id), "%s", conseils[i].projet); snprintf(l[n].projet, sizeof(l[n].projet), "%s", conseils[i].projet);
            snprintf(l[n].nom, sizeof(l[n].nom), "%s", conseils[i].titre); snprintf(l[n].detail, sizeof(l[n].detail), "%s", conseils[i].texte);
            l[n++].installe = 1;
        }
        jsonLiberer(j);
    }
    presentsLiberer(p, nb);
    avance.erreur[0] = 0;
    return n == 0 && echecs ? -1 : n;
}

/* ---- shaders : OptiFine, Iris ou Oculus ; rien n'a été essayé sur PS4 ---- */
int shadersChargeur(const char *id) {
    static Ligne l[CONNUS];
    int i, n, r = SHADERS_AUCUN;
    contenuIdentifier(id, CONTENU_MODS); avance.erreur[0] = 0;
    n = contenuPresents(id, CONTENU_MODS, l, CONNUS);
    for(i = 0; i < n; i++) {
        char b[128];
        char *s;
        if(l[i].installe != 1) continue;
        snprintf(b, sizeof(b), "%s", l[i].id);
        for(s = b; *s; s++) *s = tolower((unsigned char)*s);
        if(strstr(b, "optifine")) return SHADERS_OPTIFINE;
        if(strcmp(l[i].projet, "YL57xq9U") == 0 || strncmp(b, "iris-", 5) == 0) r = SHADERS_IRIS;
        if(strcmp(l[i].projet, "GchcoXML") == 0 || strncmp(b, "oculus-", 7) == 0) r = SHADERS_OCULUS;
    }
    return r;
}
const char *shadersAvis(int chargeur) {
    return chargeur == SHADERS_AUCUN ? _T("Aucun chargeur de shaders installé : il faut OptiFine, Iris ou Oculus.")
         : chargeur == SHADERS_OPTIFINE ? _T("OptiFine n'a pas été essayé sur PS4 : rien n'est garanti.")
         : _T("Iris et Oculus reposent sur Sodium ou Embeddium (OpenGL 4.5) : ils ne marcheront sans doute pas sur PS4.");
}

/* ---- ce que le rapport de compatibilité peut dire des fichiers actifs ----
 * Appelée d'un fil de fond : elle ne touche à rien de partagé (ni le réseau, ni les listes gardées en mémoire). */
int contenuReferences(const char *id, int quoi, char (*projet)[24], char (*version)[24], int max, int *hors) {
    char d[600], f[900], *t, *l;
    struct dirent *e;
    DIR *dir;
    int n = 0;
    *hors = 0;
    if(quoi < 0 || quoi >= CONTENU_NB || !nomSur(id)) return -1;
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/%s", racine, id, dossierDe[quoi]);
    if((dir = opendir(d)) == NULL) return 0;
    snprintf(f, sizeof(f), "%s/meta/versions.txt", racine);
    t = lire(f);
    while((e = readdir(dir)) != NULL) {
        unsigned char h[20], b[16384];
        char sha[41], p[24] = "", v[24] = "";
        Sha1 s;
        FILE *x;
        int k;
        if(!estContenu(quoi, e->d_name) || finit(e->d_name, ".disabled")) continue;
        snprintf(f, sizeof(f), "%s/%s", d, e->d_name);
        if((x = fopen(f, "rb")) == NULL) { *hors = 1; continue; }
        sha1Debut(&s);
        while((k = fread(b, 1, sizeof(b), x)) > 0) sha1Ajouter(&s, b, k);
        fclose(x);
        sha1Fin(&s, h); enHexa(h, sha);
        /* une ligne de versions.txt : empreinte|projet|version|... */
        for(l = t; l != NULL && strncmp(l, sha, 40) != 0; l = (l = strchr(l, '\n')) != NULL ? l + 1 : NULL) ;
        if(l != NULL && sscanf(l + 40, "|%23[^|\n]|%23[^|\n]", p, v) == 2 && n < max) { strcpy(projet[n], p); strcpy(version[n++], v); }
        else *hors = 1;
    }
    closedir(dir);
    free(t);
    return n;
}
