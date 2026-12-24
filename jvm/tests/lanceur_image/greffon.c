/* greffon essai : lit ou change le plugins.ini d'une racine d'essai. greffon RACINE [1|0] */
#include <stdio.h>
#include <stdlib.h>
#include "greffon.h"
int main(int c, char **a) {
    Greffon g;
    char e[200] = "";
    int rc = 0;
    if(c > 2) rc = greffonActiver(a[1], atoi(a[2]), e, sizeof(e));
    greffonLire(a[1], &g);
    printf("rc %d etat %d partout %d pkg %d illisible %d [%s] %s\n", rc, g.etat, g.partout, g.pkg, g.illisible, g.fichier, e);
    return rc != 0;
}
