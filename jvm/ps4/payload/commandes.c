/* Commandes : ssh -p 2223 user@ps4 COMMANDE [ARGUMENTS]. « aide » les liste. */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "commun.h"

static void ecrire(Sortie *o, const char *fmt, ...) {
    char b[2048];
    va_list ap;
    int n;
    va_start(ap, fmt); n = vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
    if(n > 0) sshWrite(o, b, n < (int)sizeof(b) ? n : (int)sizeof(b) - 1);
}

static int lister(Sortie *o, const char *path) {
    char full[1024];
    struct dirent *e;
    struct stat s;
    DIR *d = opendir(path);
    if(d == NULL) {
        if(stat(path, &s) == 0 && !S_ISDIR(s.st_mode)) { ecrire(o, "%12lld %s\n", (long long)s.st_size, path); return 0; }
        ecrire(o, "%s : errno %d\n", path, errno); return 1;
    }
    while((e = readdir(d)) != NULL && !o->closed) {
        snprintf(full, sizeof(full), "%s/%s", path, e->d_name);
        if(stat(full, &s) != 0) ecrire(o, "?            %s\n", e->d_name);
        else ecrire(o, "%12lld %s%s\n", (long long)s.st_size, e->d_name, S_ISDIR(s.st_mode) ? "/" : "");
    }
    closedir(d);
    return 0;
}

static int montrer(Sortie *o, const char *path) {
    char b[8192];
    int n, fd = open(path, O_RDONLY);
    if(fd < 0) { ecrire(o, "%s : errno %d\n", path, errno); return 1; }
    while((n = (int)read(fd, b, sizeof(b))) > 0 && sshWrite(o, b, n) == 0) ;
    close(fd);
    if(n < 0) ecrire(o, "%s : errno %d\n", path, errno);
    return n != 0;
}

/* Découpe sur les espaces ; '...' ou "..." gardent un nom qui en contient. */
static int decouper(char *s, char **mots, int max) {
    int n = 0;
    while(n < max) {
        char q = ' ';
        while(*s == ' ') s++;
        if(!*s) break;
        if(*s == '\'' || *s == '"') q = *s++;
        mots[n++] = s;
        while(*s && *s != q) s++;
        if(*s) *s++ = 0;
    }
    return n;
}

static const char aide[] =
    "etat                    logiciel systeme, durees de marche, processus hote\n"
    "ls [D] | cat F | rm F | rmdir D | mkdir D | mv A B    (guillemets si espace)\n"
    "lancer [TITRE]          demande au systeme de lancer l'application (" TITRE " par defaut)\n"
    "tourne [TITRE]          dit si elle tourne\n"
    "clore                   demande au systeme de clore notre application, meme sans processus\n"
    "reprendre               remet en marche les processus suspendus (interface figee)\n"
    "processus               processus de la console (numero, nom, attente)\n"
    "tuer                    tue notre application si elle est figee (etat de ses fils)\n"
    "fermer [TITRE]          ferme l'application\n"
    "notifier TEXTE          message a l'ecran\n"
    "journal                 journal du payload\n"
    "arreter                 arrete ce serveur SSH (renvoyer le payload pour le relancer)\n"
    "Fichiers : sftp ou scp -P 2223, dossier " RACINE "\n";

int commande(Sortie *o, const char *line) {
    char b[1024], *m[3], msg[1024];
    int n, rc;
    snprintf(b, sizeof(b), "%s", line);
    if(strncmp(b, "notifier ", 9) == 0) { sysNotifier(b + 9); return 0; }
    n = decouper(b, m, 3);
    if(n == 0 || strcmp(m[0], "aide") == 0) { ecrire(o, "%s", aide); return 0; }
    if(strcmp(m[0], "etat") == 0) { sysEtat(msg, sizeof(msg)); ecrire(o, "%sport %d\n", msg, PORT); return 0; }
    if(strcmp(m[0], "ls") == 0) return lister(o, n > 1 ? m[1] : RACINE);
    if(strcmp(m[0], "journal") == 0) return montrer(o, DOSSIER "/journal.txt");
    if(strcmp(m[0], "lancer") == 0) {
        rc = sysLancer(n > 1 ? m[1] : TITRE, msg, sizeof(msg));
        ecrire(o, "%s\n", msg);
        return rc;
    }
    if(strcmp(m[0], "fermer") == 0) {
        rc = sysFermer(n > 1 ? m[1] : TITRE, msg, sizeof(msg));
        ecrire(o, "%s\n", msg);
        return rc;
    }
    if(strcmp(m[0], "clore") == 0) { rc = sysClore(msg, sizeof(msg)); ecrire(o, "%s\n", msg); return rc; }
    if(strcmp(m[0], "reprendre") == 0) { rc = sysReprendre(msg, sizeof(msg)); ecrire(o, "%s\n", msg); return rc; }
    if(strcmp(m[0], "processus") == 0) { sysProcessus(o); return 0; }
    if(strcmp(m[0], "tuer") == 0) { rc = sysTuer(msg, sizeof(msg)); ecrire(o, "%s\n", msg); return rc; }
    if(strcmp(m[0], "tourne") == 0) {
        rc = sysTourne(n > 1 ? m[1] : TITRE);
        if(rc < 0) ecrire(o, "impossible a savoir\n");
        else if(rc == 0) ecrire(o, "non\n");
        else ecrire(o, "oui, pid %d\n", rc);
        return rc < 0 ? 2 : rc == 0;
    }
    if(strcmp(m[0], "arreter") == 0) { ecrire(o, "arret du serveur\n"); arretDemande(); return 0; }
    if(strcmp(m[0], "cat") == 0 && n == 2) return montrer(o, m[1]);
    if(strcmp(m[0], "rm") == 0 && n == 2) rc = unlink(m[1]);
    else if(strcmp(m[0], "rmdir") == 0 && n == 2) rc = rmdir(m[1]);
    else if(strcmp(m[0], "mkdir") == 0 && n == 2) rc = mkdir(m[1], 0777);
    else if(strcmp(m[0], "mv") == 0 && n == 3) rc = rename(m[1], m[2]);
    else { ecrire(o, "commande inconnue ou incomplete : %s\n%s", m[0], aide); return 127; }
    if(rc != 0) ecrire(o, "errno %d\n", errno);
    return rc != 0;
}
