/* essai reglages : une commande par appel, sur un launcher et une console d'essai.
 * essai L D lire|ecrire|permis|memoire|lignes|plugins|basculer|appliquer|greffon ... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "greffon.h"
#include "reglages.h"
int main(int c, char **a) {
    const char *L, *D, *q;
    char e[300] = "";
    Reglages r;
    int rc = 0, i, n;
    if(c < 4) return 2;
    L = a[1]; D = a[2]; q = a[3];
    if(!strcmp(q, "lire")) { reglagesLire(L, a[4], &r); printf("moteur %d memoire %d plugins %d\n", r.moteur, r.memoire, r.plugins); }
    else if(!strcmp(q, "ecrire")) { r.moteur = atoi(a[5]); r.memoire = atoi(a[6]); r.plugins = atoi(a[7]); rc = reglagesEcrire(L, a[4], &r); printf("rc %d\n", rc); }
    else if(!strcmp(q, "permis")) printf("%d%d%d\n", reglagesMoteurPermis(a[4], 0), reglagesMoteurPermis(a[4], 1), reglagesMoteurPermis(a[4], 2));
    else if(!strcmp(q, "memoire")) printf("%d\n", reglagesMemoire(atoi(a[4]), atoi(a[5])));
    else if(!strcmp(q, "lignes")) { char o[40]; n = reglagesLignes(L, a[4], a[5], 1234, o, sizeof(o)); o[strcspn(o, "\n")] = 0; printf("%d [%s]\n", n, o); }
    else if(!strcmp(q, "plugins")) {
        Plugin p[PLUGINS_MAX];
        n = reglagesPlugins(L, D, a[4], p, PLUGINS_MAX);
        printf("n %d :", n);
        for(i = 0; i < n; i++) printf(" %s=%d%s", p[i].nom, p[i].actif, p[i].partout ? "p" : "");
        printf("\n");
    } else if(!strcmp(q, "basculer")) { rc = reglagesPluginBasculer(L, D, a[4], a[5], e, sizeof(e)); printf("rc %d %s\n", rc, e); }
    else if(!strcmp(q, "appliquer")) { rc = reglagesPluginsAppliquer(L, D, a[4], e, sizeof(e)); printf("rc %d %s\n", rc, e); }
    else if(!strcmp(q, "greffon")) {
        Greffon g;
        if(c > 4) rc = greffonActiver(D, atoi(a[4]), e, sizeof(e));
        greffonLire(D, &g);
        printf("rc %d etat %d %s\n", rc, g.etat, e);
    } else return 2;
    return 0;
}
