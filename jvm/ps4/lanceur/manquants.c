/* Des modpacks ne peuvent pas redistribuer certains de leurs fichiers : le mod « Missing Mods Checker » en tient la liste
 * dans config/missing_mods_checker.json et arrête le jeu tant qu'il en manque un. À l'installation, on prend chez Modrinth
 * ceux qui y sont sous le même nom de projet et exactement le même nom de fichier ; les autres sont dits au joueur.
 * Inclus par coeur.c. */
#define MANQUANTS_LISTE "fichiers_manquants.txt"

typedef struct { const char *nom, *fichier, *dossier, *page; } Voulu;

static Json *listeVoulue(const char *id) {
    char f[700], *t;
    Json *j;
    snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/config/missing_mods_checker.json", racine, id);
    if((t = lire(f)) == NULL) return NULL;
    j = jsonLire(t);        /* qui garde le texte */
    if(j != NULL && j->type != '[') { jsonLiberer(j); j = NULL; }
    return j;
}
/* Sans le mod, ou le mod éteint par le joueur, rien n'arrête le jeu. */
static int controleurActif(const char *id) {
    char d[700], n[200];
    struct dirent *e;
    DIR *o;
    int i, oui = 0;
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/mods", racine, id);
    if((o = opendir(d)) == NULL) return 0;
    while(!oui && (e = readdir(o)) != NULL) {
        for(i = 0; e->d_name[i] && i < (int)sizeof(n) - 1; i++) n[i] = tolower((unsigned char)e->d_name[i]);
        n[i] = 0;
        oui = i > 4 && strcmp(n + i - 4, ".jar") == 0 && strstr(n, "missingmodschecker") != NULL;
    }
    closedir(o);
    return oui;
}
static int lireVoulu(const Json *x, Voulu *v) {
    v->nom = jsonTexte(x, "displayName"); v->fichier = jsonTexte(x, "pattern"); v->dossier = jsonTexte(x, "destination"); v->page = jsonTexte(x, "url");
    if(!*v->dossier) v->dossier = "mods";
    if(!*v->nom) v->nom = v->fichier;
    /* un motif à jokers ne se vérifie pas ici : on laisse le mod juger */
    return *v->fichier && strpbrk(v->fichier, "*\\^$|") == NULL && nomSur(v->dossier) && !strchr(v->dossier, '/');
}
static int fichierLa(const char *id, const Voulu *v) {
    char d[900];
    struct dirent *e;
    DIR *o;
    int oui = 0;
    snprintf(d, sizeof(d), "%s/instances/%s/.minecraft/%s", racine, id, v->dossier);
    if((o = opendir(d)) == NULL) return 0;
    while(!oui && (e = readdir(o)) != NULL) oui = strcasecmp(e->d_name, v->fichier) == 0;
    closedir(o);
    return oui;
}
/* Combien de fichiers manquent encore ; leurs noms dans noms, la liste complète (avec la page donnée par l'auteur) dans
 * fichiers_manquants.txt. 0 aussi quand rien ne les réclame. */
int packManquants(const char *id, char *noms, int max) {
    char f[700], *t = NULL, *p;
    Json *j, *x;
    Voulu v;
    int n = 0, k = 0;
    size_t long_ = 0;
    if(noms != NULL && max > 0) noms[0] = 0;
    if(!nomSur(id)) return 0;
    snprintf(f, sizeof(f), "%s/instances/%s/" MANQUANTS_LISTE, racine, id);
    if(!controleurActif(id) || (j = listeVoulue(id)) == NULL) { unlink(f); return 0; }
    for(x = j->fils; x != NULL && n < 500; x = x->suiv) {
        size_t m;
        if(!lireVoulu(x, &v) || fichierLa(id, &v)) continue;
        n++;
        if(noms != NULL && k < max - 1) k += snprintf(noms + k, max - k, "%s%s", k ? ", " : "", v.nom);
        m = strlen(v.nom) + strlen(v.fichier) + strlen(v.dossier) + strlen(v.page) + 8;
        if((p = realloc(t, long_ + m + 1)) == NULL) continue;
        t = p; long_ += snprintf(t + long_, m + 1, "%s\n  %s/%s\n  %s\n", v.nom, v.dossier, v.fichier, v.page);
    }
    jsonLiberer(j);
    if(t != NULL) ecrireFichier(f, t); else if(n == 0) unlink(f);
    free(t);
    return n;
}
/* Le titre d'un projet et le nom voulu, sans ce qui est entre parenthèses ou crochets, ni signes : « Balm (Fabric Edition) » = « balm ». */
static void nomNu(const char *s, char *o, int max) {
    int n = 0, dedans = 0;
    for(; *s && n < max - 1; s++) {
        if(*s == '(' || *s == '[') dedans++;
        else if((*s == ')' || *s == ']') && dedans) dedans--;
        else if(!dedans && ((unsigned char)*s >= 128 || isalnum((unsigned char)*s))) o[n++] = tolower((unsigned char)*s);
    }
    o[n] = 0;
}
/* 0 : cherché (trouvé ou non) ; -1 : le réseau n'a pas répondu. */
static int chercherVoulu(const char *id, const Voulu *v, const char *mc, const char *chargeur) {
    int ressource = strcmp(v->dossier, "resourcepacks") == 0, donnees = strcmp(v->dossier, "datapacks") == 0, i, n;
    char q[160], e[500], a[500], u[1400], voulu[120], titre[120], f[900];
    Json *j, *h, *vs, *x, *k;
    if(!ressource && !donnees && strcmp(v->dossier, "mods") != 0) return 0;
    if(strlen(v->fichier) >= 112 || strchr(v->fichier, '/') || !nomSur(v->fichier) || !nomSur(mc)) return 0;
    nomNu(v->nom, voulu, sizeof(voulu));
    if(!*voulu) return 0;
    for(i = n = 0; v->nom[i] && v->nom[i] != '(' && v->nom[i] != '[' && n < (int)sizeof(q) - 1; i++) q[n++] = v->nom[i];
    q[n] = 0;
    encoder(q, e, sizeof(e));
    snprintf(a, sizeof(a), "[[\"versions:%s\"],[\"%s\"]]", mc, ressource ? "project_type:resourcepack" : donnees ? "categories:datapack" : "project_type:mod");
    encoder(a, u + 1000, 400);
    { char facettes[400]; snprintf(facettes, sizeof(facettes), "%s", u + 1000);
      snprintf(u, sizeof(u), "https://api.modrinth.com/v2/search?query=%s&limit=10&facets=%s", e, facettes); }
    if((j = jsonLire(texteWeb(u))) == NULL) return -1;
    for(h = jsonCle(j, "hits"), h = h ? h->fils : NULL; h != NULL; h = h->suiv) {
        const char *projet = jsonTexte(h, "project_id");
        nomNu(jsonTexte(h, "title"), titre, sizeof(titre));
        if(strcmp(titre, voulu) != 0 || !identifiantSur(projet)) continue;
        snprintf(a, sizeof(a), "[%s]", ressource ? "\"minecraft\"" : donnees ? "\"datapack\"" : chargeursDe(CONTENU_MODS, chargeur));
        encoder(a, e, sizeof(e));
        snprintf(u, sizeof(u), "https://api.modrinth.com/v2/project/%s/version?include_changelog=false&game_versions=%%5B%%22%s%%22%%5D&loaders=%s", projet, mc, e);
        if((vs = jsonLire(texteWeb(u))) == NULL) { jsonLiberer(j); return -1; }
        for(x = vs->fils; x != NULL; x = x->suiv)
            for(k = jsonCle(x, "files"), k = k ? k->fils : NULL; k != NULL; k = k->suiv) {
                const char *nom = jsonTexte(k, "filename"), *url = jsonTexte(k, "url"), *sha1 = jsonTexte(jsonCle(k, "hashes"), "sha1");
                if(strcasecmp(nom, v->fichier) != 0 || !hotePermis(url) || strlen(sha1) != 40) continue;
                snprintf(f, sizeof(f), "%s/instances/%s/.minecraft/%s/%s", racine, id, v->dossier, v->fichier);
                n = ntaches;
                tache(url, f, sha1, atol(jsonTexte(k, "size")));
                if(ntaches > n) taches[n].borne = 1;
                jsonLiberer(vs); jsonLiberer(j);
                return 0;
            }
        jsonLiberer(vs);
    }
    jsonLiberer(j);
    return 0;
}
/* Après les fichiers d'un modpack. -1 : le réseau ou la place ont manqué (l'installation reprendra). */
static int completerPack(const char *id, const char *mc, const char *uid) {
    const char *chargeur = chargeurModrinth(uid, mc);
    Json *j, *x;
    Voulu v;
    int n = 0;
    if(chargeur == NULL || !controleurActif(id) || (j = listeVoulue(id)) == NULL) return 0;
    etape("Recherche du mod");
    for(x = j->fils; x != NULL && n++ < 500; x = x->suiv) {
        if(avance.arret || !lireVoulu(x, &v) || fichierLa(id, &v)) continue;
        if(chercherVoulu(id, &v, mc, chargeur) != 0) { coupures++; jsonLiberer(j); return -1; }
    }
    jsonLiberer(j);
    if(avance.arret) return erreur("annule");
    return lancerTaches("Mods du modpack");
}
