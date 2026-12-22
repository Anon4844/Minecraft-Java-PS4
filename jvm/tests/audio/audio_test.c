/*
 * Test de la couche audio. Sur PC, joue une rampe dans un fichier .raw puis
 * vérifie sa taille et son contenu. Compilé pour la PS4, le même programme ne
 * fait que dérouler l'API (il n'y a alors pas de fichier à relire).
 *
 * Usage (PC) : audio_test [chemin.raw]
 */
#include <stdio.h>

#include "../../src/audio/audio.h"

#define TRAMES 1000 /* volontairement non multiple du grain */

static int echecs;

#define VERIFIER(cond) do { \
    if (!(cond)) { \
        printf("ECHEC ligne %d : %s\n", __LINE__, #cond); \
        echecs++; \
    } \
} while (0)

static AudioPeripherique dev;
static int16_t rampe[TRAMES * AUDIO_CANAUX];
static int16_t fort[AUDIO_GRAIN * AUDIO_CANAUX];

int main(int argc, char **argv)
{
    const char *chemin = argc > 1 ? argv[1] : "audio_test.raw";
    int a, b, i, grains = 0;

    for (i = 0; i < TRAMES; i++) {
        rampe[2 * i] = (int16_t)(i * 30);     /* gauche : montante */
        rampe[2 * i + 1] = (int16_t)(-i * 30); /* droite : descendante */
    }
    for (i = 0; i < AUDIO_GRAIN; i++) {
        fort[2 * i] = 30000;
        fort[2 * i + 1] = -30000;
    }

    if (audio_ouvrir(&dev, chemin) != AUDIO_OK) {
        printf("ECHEC : ouverture impossible\n");
        return 1;
    }
    a = audio_source_creer(&dev);
    VERIFIER(a >= 0);
    VERIFIER(audio_pomper(&dev) == 0);

    /* Rampe coupée en deux tampons, avec une jonction au milieu d'un grain. */
    VERIFIER(audio_source_envoyer(&dev, a, rampe, 300) == AUDIO_OK);
    VERIFIER(audio_source_envoyer(&dev, a, rampe + 600, TRAMES - 300) == AUDIO_OK);
    VERIFIER(audio_source_en_file(&dev, a) == 2);
    VERIFIER(audio_jouer(&dev, a) == AUDIO_OK);
    while (audio_pomper(&dev) == 1)
        grains++;
    VERIFIER(grains == 4);
    VERIFIER(audio_source_en_lecture(&dev, a) == 0);
    VERIFIER(audio_source_en_file(&dev, a) == 0);

    /* Deux sources fortes mélangées : le résultat doit être écrêté. */
    b = audio_source_creer(&dev);
    VERIFIER(b >= 0 && b != a);
    VERIFIER(audio_source_envoyer(&dev, a, fort, AUDIO_GRAIN) == AUDIO_OK);
    VERIFIER(audio_source_envoyer(&dev, b, fort, AUDIO_GRAIN) == AUDIO_OK);
    VERIFIER(audio_jouer(&dev, a) == AUDIO_OK);
    VERIFIER(audio_jouer(&dev, b) == AUDIO_OK);
    VERIFIER(audio_pomper(&dev) == 1);
    VERIFIER(audio_pomper(&dev) == 0);

    /* Arrêt : la file est vidée et plus rien n'est envoyé. */
    VERIFIER(audio_source_envoyer(&dev, a, rampe, TRAMES) == AUDIO_OK);
    VERIFIER(audio_jouer(&dev, a) == AUDIO_OK);
    VERIFIER(audio_arreter(&dev, a) == AUDIO_OK);
    VERIFIER(audio_pomper(&dev) == 0);
    VERIFIER(audio_source_en_file(&dev, a) == 0);

    /* Limites et arguments invalides. */
    for (i = 0; i < AUDIO_MAX_TAMPONS; i++)
        VERIFIER(audio_source_envoyer(&dev, a, rampe, 1) == AUDIO_OK);
    VERIFIER(audio_source_envoyer(&dev, a, rampe, 1) == AUDIO_ERR_PLEIN);
    for (i = 2; i < AUDIO_MAX_SOURCES; i++)
        VERIFIER(audio_source_creer(&dev) >= 0);
    VERIFIER(audio_source_creer(&dev) == AUDIO_ERR_PLEIN);
    VERIFIER(audio_source_detruire(&dev, b) == AUDIO_OK);
    VERIFIER(audio_jouer(&dev, b) == AUDIO_ERR_ARGUMENT);
    VERIFIER(audio_jouer(&dev, -1) == AUDIO_ERR_ARGUMENT);
    VERIFIER(audio_source_envoyer(&dev, a, NULL, 1) == AUDIO_ERR_ARGUMENT);

    VERIFIER(audio_fermer(&dev) == AUDIO_OK);
    VERIFIER(audio_fermer(&dev) == AUDIO_ERR_ARGUMENT);

#if !defined(__FreeBSD__) && !defined(__ORBIS__)
    {
        /* 4 grains de rampe + 1 grain mélangé. */
        const long attendu = 5L * AUDIO_GRAIN * AUDIO_CANAUX * 2;
        static int16_t lu[5 * AUDIO_GRAIN * AUDIO_CANAUX];
        FILE *f = fopen(chemin, "rb");
        long taille = -1;
        size_t n = 0;

        if (f != NULL) {
            if (fseek(f, 0, SEEK_END) == 0)
                taille = ftell(f);
            rewind(f);
            n = fread(lu, sizeof lu[0], sizeof lu / sizeof lu[0], f);
            fclose(f);
        }
        printf("taille du .raw : %ld octets (attendu %ld)\n", taille, attendu);
        VERIFIER(taille == attendu);
        VERIFIER(n == sizeof lu / sizeof lu[0]);
        for (i = 0; i < TRAMES * AUDIO_CANAUX; i++) {
            if (lu[i] != rampe[i])
                break;
        }
        VERIFIER(i == TRAMES * AUDIO_CANAUX);
        for (; i < 4 * AUDIO_GRAIN * AUDIO_CANAUX; i++) {
            if (lu[i] != 0)
                break;
        }
        VERIFIER(i == 4 * AUDIO_GRAIN * AUDIO_CANAUX); /* complément en silence */
        VERIFIER(lu[i] == INT16_MAX);
        VERIFIER(lu[i + 1] == INT16_MIN);
    }
#endif

    printf("audio_test : %s (%d echec(s))\n", echecs ? "ECHEC" : "OK", echecs);
    return echecs ? 1 : 0;
}
