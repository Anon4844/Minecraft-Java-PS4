/* Où en est le démarrage du jeu, d'après ce qu'il écrit : étape et pourcentage pour l'écran de préparation (ecran.c). */
#include <string.h>
#include "attente.h"

enum { JAVA, F_PREPARE, F_ADAPTE, F_CORRIGE, CHERCHE, CHARGE, OUVRE, FIN };
static const struct { int debut, lent; const char *nom; } etapes[FIN + 1] = {      /* lent : lignes pour faire la moitié de l'étape */
    { 2, 15, "Démarrage de Java" }, { 8, 3000, "Forge : préparation de Minecraft" }, { 20, 3000, "Forge : adaptation de Minecraft" },
    { 35, 1500, "Forge : application des correctifs" }, { 50, 60, "Recherche des mods" }, { 65, 150, "Chargement des mods" },
    { 85, 60, "Ouverture du jeu" }, { 100, 1, "" }
};
static const struct { const char *signe; int etape; } signes[] = {
    { "  Slim  ", F_PREPARE }, { "  Data  ", F_PREPARE }, { "  Extra ", F_PREPARE }, { "jarsplitter", F_PREPARE }, { "installertools", F_PREPARE },
    { "MainClass: net.minecraftforge.fart", F_ADAPTE }, { "MainClass: net.neoforged.art", F_ADAPTE },
    { "MainClass: net.minecraftforge.binarypatcher", F_CORRIGE }, { "MainClass: net.neoforged.binarypatcher", F_CORRIGE },
    { "ModLauncher running", CHERCHE }, { "classe net.fabricmc", CHERCHE }, { "classe org.quiltmc", CHERCHE }, { "FML", CHERCHE }, { "Forge Mod Loader", CHERCHE },
    { " mods:", CHARGE }, { "Mixin Subsystem", CHARGE }, { "mods to load", CHARGE },
    { "Setting user", OUVRE }, { "Backend library", OUVRE }, { "LWJGL Version", OUVRE }, { "sans fenetre AWT", OUVRE }
};
static int etape, lignes;       /* lignes : depuis le début de l'étape */

void attenteZero(void) { __atomic_store_n(&etape, JAVA, __ATOMIC_RELAXED); __atomic_store_n(&lignes, 0, __ATOMIC_RELAXED); }

void attenteLigne(const char *l) {
    int e = __atomic_load_n(&etape, __ATOMIC_RELAXED), n = (int)strnlen(l, 300), i;
    for(i = 0; i < (int)(sizeof(signes) / sizeof(signes[0])); i++)
        if(signes[i].etape > e && memmem(l, n, signes[i].signe, strlen(signes[i].signe)) != NULL) {
            /* le compte d'abord : un autre fil ne verra pas l'étape neuve avec les lignes de l'ancienne */
            __atomic_store_n(&lignes, 0, __ATOMIC_RELEASE); __atomic_store_n(&etape, e = signes[i].etape, __ATOMIC_RELEASE);
        }
    if(__atomic_load_n(&lignes, __ATOMIC_RELAXED) < 1000000) __atomic_add_fetch(&lignes, 1, __ATOMIC_RELAXED);
}

int attentePourcent(void) {
    int e = __atomic_load_n(&etape, __ATOMIC_ACQUIRE), n = __atomic_load_n(&lignes, __ATOMIC_RELAXED);
    return etapes[e].debut + (int)((long)(etapes[e + 1].debut - etapes[e].debut) * n / (n + etapes[e].lent + 1));
}
const char *attenteEtape(void) { return etapes[__atomic_load_n(&etape, __ATOMIC_ACQUIRE)].nom; }
