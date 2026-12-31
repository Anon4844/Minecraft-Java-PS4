/* Les réglages d'une instance, inclus par ecran.c : ceux du jeu (options_jeu.c, sans le lancer) et les réglages avancés
 * (reglages.c : moteur graphique, mémoire, plugins). Une ligne par réglage, sa valeur à droite, gauche et droite la changent. */

static Reglages rg;
static char mcRegle[32];                /* la version de l'instance ouverte */
static void versionReglee(void) { char ch[64]; decouper(&fiche, mcRegle, ch); }
static const char *const nomsMoteur[MOTEUR_NB] = { "Automatique", "HalfBaked", "Mesa" };
static const char *const nomsGroupe[OPT_GROUPES] = { "Image", "Son", "Confort" };
static void valeur(int p, const char *v, int genre) { Ligne *l = &listes[p][nb[p] - 1]; snprintf(l->auteur, sizeof(l->auteur), "%s", v); l->extra = genre; }

static void ouvrirReglages(int p) {     /* le choix est gardé : la page se relit après chaque changement */
    int i, n;
    nb[p] = 0;
    versionReglee();
    if(p == REGLAGES_JEU) {
        static OptionJeu o[OPTIONS_JEU_MAX];
        n = optionsJeuLire(LANCEUR, instance, mcRegle, o, OPTIONS_JEU_MAX);
        for(i = 0; i < n; i++) { entree(p, o[i].cle, _T(o[i].nom), _T(o[i].detail)); valeur(p, o[i].traduire ? _T(o[i].valeur) : o[i].valeur, o[i].groupe); }
    } else {
        static Plugin g[PLUGINS_MAX];
        char v[24];
        reglagesLire(LANCEUR, instance, &rg);
        entree(p, "moteur", _T("Moteur graphique"), rg.moteur == MOTEUR_ATELIER ? _T("Notre moteur, le plus rapide. Si le jeu refuse de démarrer, revenez à Automatique.")
                 : rg.moteur == MOTEUR_MESA ? _T("Mesa accepte plus de mods et de shaders, mais tourne souvent moins vite.")
                 : _T("Le launcher choisit, et passe à Mesa si un shader est refusé.")); valeur(p, _T(nomsMoteur[rg.moteur]), 0);
        if(rg.memoire) snprintf(v, sizeof(v), _T("%d Mo"), rg.memoire); else snprintf(v, sizeof(v), "%s", _T("Automatique"));
        entree(p, "memoire", _T("Mémoire du jeu"), _T("Plus de mémoire aide les gros modpacks. Trop peut empêcher le jeu de démarrer : dans le doute, laissez Automatique.")); valeur(p, v, 0);
        n = reglagesPlugins(LANCEUR, racineEssai(), instance, g, PLUGINS_MAX);
        for(i = 0; i < n; i++) {
            char id[160];
            snprintf(id, sizeof(id), "p:%.120s", g[i].fichier);
            entree(p, id, g[i].nom, g[i].partout ? _T("Chargé pour toutes les applications par GoldHEN : à régler dans GoldHEN.")
                                                 : _T("Plugin GoldHEN, pour cette instance seulement. Il se charge à l'ouverture de l'application."));
            valeur(p, g[i].actif || g[i].partout ? _T("Oui") : _T("Non"), g[i].partout ? 2 : 1);
        }
        if(n < 0) { entree(p, "illisible", _T("Plugins"), _T("plugins.ini est illisible ou inattendu : le launcher n'y touche pas.")); valeur(p, "", 2); }
        else if(n == 0) { entree(p, "aucun", _T("Plugins"), _T("Aucun plugin GoldHEN sur cette console.")); valeur(p, "", 2); }
    }
    if(choix[p] >= nb[p]) choix[p] = 0;
    if(haut[p] > choix[p]) haut[p] = 0;
    choixAvant = choix[p];
}
static void ecrireImpossible(void) { snprintf(message, sizeof(message), "%s", _T("Impossible d'écrire : vérifiez la place libre de la console.")); messageRouge = 1; }
static void agirReglages(int b) {
    Ligne *l = &listes[page][choix[page]];
    int sens = b & (DROITE | CROIX) ? 1 : b & GAUCHE ? -1 : 0, rc = 0, c = choix[page];
    if(b & ROND) { revenir(); return; }
    if(page == REGLAGES_JEU && nb[page] && (b & (L1 | R1))) {           /* la section voisine */
        int g = l->extra, i = c, pas = b & R1 ? 1 : -1;
        while(i >= 0 && i < nb[page] && listes[page][i].extra == g) i += pas;
        if(i >= 0 && i < nb[page]) { g = listes[page][i].extra; while(pas < 0 && i > 0 && listes[page][i - 1].extra == g) i--; choisir(i); }
        return;
    }
    if((b & CARRE) && nb[page]) {
        message[0] = 0;
        if(page == REGLAGES_JEU) rc = optionsJeuConseillees(LANCEUR, instance, mcRegle);
        else { memset(&rg, 0, sizeof(rg)); rc = reglagesEcrire(LANCEUR, instance, &rg); }
        ouvrirReglages(page);
        if(rc != 0) ecrireImpossible();
        else { snprintf(message, sizeof(message), "%s", page == REGLAGES_JEU ? _T("Réglages conseillés remis") : _T("Tout est de nouveau automatique")); messageRouge = 0; }
        return;
    }
    if(!sens || !nb[page]) return;
    message[0] = 0;
    if(page == REGLAGES_JEU) rc = optionsJeuChanger(LANCEUR, instance, mcRegle, l->id, sens);
    else if(!strcmp(l->id, "moteur")) {
        do rg.moteur = (rg.moteur + MOTEUR_NB + sens) % MOTEUR_NB; while(rg.moteur != MOTEUR_AUTO && !reglagesMoteurPermis(mcRegle, rg.moteur));
        rc = reglagesEcrire(LANCEUR, instance, &rg);
    } else if(!strcmp(l->id, "memoire")) { rg.memoire = reglagesMemoire(rg.memoire, sens); rc = reglagesEcrire(LANCEUR, instance, &rg); }
    else if(!strncmp(l->id, "p:", 2) && l->extra == 1) {
        char e[400] = "";
        if(reglagesPluginBasculer(LANCEUR, racineEssai(), instance, l->id + 2, e, sizeof(e)) != 0) { snprintf(message, sizeof(message), "%s", e); messageRouge = 1; }
    }
    ouvrirReglages(page);
    if(rc != 0) ecrireImpossible();
}
/* 1 : on peut lancer. Un plugin changé ne se charge qu'à l'ouverture de l'application : on le dit, une fois. */
static int pluginsPrets(void) {
    char e[400] = "";
    int r = reglagesPluginsAppliquer(LANCEUR, racineEssai(), instance, e, sizeof(e));
    if(r == 0) return 1;
    snprintf(message, sizeof(message), "%s", r < 0 ? e : _T("Les plugins de cette instance sont prêts : fermez l'application, rouvrez-la, puis lancez la partie.")); messageRouge = r < 0;
    return 0;
}
static void panneauReglage(const Ligne *l, float x, float w) {
    float y = 118;
    if(page == REGLAGES_JEU) { texte(x, y, 24, VERT, w, _T(nomsGroupe[l->extra >= 0 && l->extra < OPT_GROUPES ? l->extra : 0])); y += 32; }
    y += paragraphe(x, y, 40, CLAIR, w, 2, l->nom) + 16;
    if(l->auteur[0]) {
        rect(x, y, w, 56, PANNEAU); centre(x + w / 2, y + 12, 30, CLAIR, w - 90, l->auteur);
        if(l->extra != 2 || page == REGLAGES_JEU) { flecheG(x + 14, y + 28, 10, CLAIR); flecheD(x + w - 14, y + 28, 10, CLAIR); }
        y += 76;
    }
    y += paragraphe(x, y, 28, CLAIR, w, 5, l->detail) + 20;
    paragraphe(x, y, 24, GRIS, w, 3, page == REGLAGES_JEU ? _T("Vaut à la prochaine partie. Le jeu garde aussi ce que vous changez dans ses propres menus.") : _T("Ne vaut que pour cette instance."));
}
