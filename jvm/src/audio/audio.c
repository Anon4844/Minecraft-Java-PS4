/*
 * Implémentation de la couche audio : mélangeur commun, puis sortie PS4
 * (sceAudioOut) ou sortie factice dans un fichier pour les tests sur PC.
 */
#include "audio.h"

#include <stddef.h>
#include <string.h>

/* La cible PS4 est compilée avec un triplet FreeBSD. */
#if defined(__FreeBSD__) || defined(__ORBIS__)
#define AUDIO_PS4 1
#include <orbis/AudioOut.h>
#else
#include <stdio.h>
#endif

/* ---- Sortie ------------------------------------------------------------- */

#ifdef AUDIO_PS4

static int sortie_ouvrir(AudioPeripherique *p, const char *chemin)
{
    int32_t h;

    (void)chemin;
    /* Le code de retour est ignoré : l'initialisation échoue si elle a déjà
     * été faite, et une vraie panne fera échouer l'ouverture juste après. */
    (void)sceAudioOutInit();

    h = sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM,
                        ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
                        AUDIO_GRAIN, AUDIO_FREQUENCE,
                        ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    if (h <= 0)
        return AUDIO_ERR_SYSTEME;
    p->poignee = h;
    return AUDIO_OK;
}

static int sortie_ecrire(AudioPeripherique *p, const int16_t *grain)
{
    return sceAudioOutOutput(p->poignee, grain) < 0 ? AUDIO_ERR_SYSTEME : AUDIO_OK;
}

static int sortie_fermer(AudioPeripherique *p)
{
    int resultat = AUDIO_OK;

    /* Un pointeur nul attend la fin du grain en cours. */
    if (sceAudioOutOutput(p->poignee, NULL) < 0)
        resultat = AUDIO_ERR_SYSTEME;
    if (sceAudioOutClose(p->poignee) < 0)
        resultat = AUDIO_ERR_SYSTEME;
    return resultat;
}

#else /* PC : écriture dans un fichier */

static int sortie_ouvrir(AudioPeripherique *p, const char *chemin)
{
    if (chemin == NULL)
        return AUDIO_ERR_ARGUMENT;
    p->fichier = fopen(chemin, "wb");
    return p->fichier != NULL ? AUDIO_OK : AUDIO_ERR_SYSTEME;
}

static int sortie_ecrire(AudioPeripherique *p, const int16_t *grain)
{
    size_t n = AUDIO_GRAIN * AUDIO_CANAUX;

    return fwrite(grain, sizeof grain[0], n, p->fichier) == n
               ? AUDIO_OK : AUDIO_ERR_SYSTEME;
}

static int sortie_fermer(AudioPeripherique *p)
{
    return fclose(p->fichier) == 0 ? AUDIO_OK : AUDIO_ERR_SYSTEME;
}

#endif

/* ---- Partie commune ----------------------------------------------------- */

static int source_valide(const AudioPeripherique *p, int source)
{
    return p != NULL && p->ouvert && source >= 0 && source < AUDIO_MAX_SOURCES
           && p->sources[source].utilisee;
}

int audio_ouvrir(AudioPeripherique *p, const char *chemin_pc)
{
    int r;

    if (p == NULL)
        return AUDIO_ERR_ARGUMENT;
    memset(p, 0, sizeof *p);
    r = sortie_ouvrir(p, chemin_pc);
    if (r == AUDIO_OK)
        p->ouvert = 1;
    return r;
}

int audio_source_creer(AudioPeripherique *p)
{
    int i;

    if (p == NULL || !p->ouvert)
        return AUDIO_ERR_ARGUMENT;
    for (i = 0; i < AUDIO_MAX_SOURCES; i++) {
        if (!p->sources[i].utilisee) {
            memset(&p->sources[i], 0, sizeof p->sources[i]);
            p->sources[i].utilisee = 1;
            return i;
        }
    }
    return AUDIO_ERR_PLEIN;
}

int audio_source_detruire(AudioPeripherique *p, int source)
{
    if (!source_valide(p, source))
        return AUDIO_ERR_ARGUMENT;
    memset(&p->sources[source], 0, sizeof p->sources[source]);
    return AUDIO_OK;
}

int audio_source_envoyer(AudioPeripherique *p, int source,
                         const int16_t *pcm, uint32_t trames)
{
    AudioSource *s;
    AudioTampon *t;

    if (!source_valide(p, source) || pcm == NULL || trames == 0)
        return AUDIO_ERR_ARGUMENT;
    s = &p->sources[source];
    if (s->nombre == AUDIO_MAX_TAMPONS)
        return AUDIO_ERR_PLEIN;
    t = &s->file[(s->tete + s->nombre) % AUDIO_MAX_TAMPONS];
    t->pcm = pcm;
    t->trames = trames;
    s->nombre++;
    return AUDIO_OK;
}

int audio_source_en_file(const AudioPeripherique *p, int source)
{
    if (!source_valide(p, source))
        return AUDIO_ERR_ARGUMENT;
    return (int)p->sources[source].nombre;
}

int audio_source_en_lecture(const AudioPeripherique *p, int source)
{
    if (!source_valide(p, source))
        return AUDIO_ERR_ARGUMENT;
    return p->sources[source].en_lecture;
}

int audio_jouer(AudioPeripherique *p, int source)
{
    if (!source_valide(p, source))
        return AUDIO_ERR_ARGUMENT;
    p->sources[source].en_lecture = 1;
    return AUDIO_OK;
}

int audio_arreter(AudioPeripherique *p, int source)
{
    AudioSource *s;

    if (!source_valide(p, source))
        return AUDIO_ERR_ARGUMENT;
    s = &p->sources[source];
    s->en_lecture = 0;
    s->tete = 0;
    s->nombre = 0;
    s->position = 0;
    return AUDIO_OK;
}

/* Ajoute au plus un grain de la source au mélange ; retourne les trames lues. */
static uint32_t melanger_source(AudioSource *s, int32_t *melange)
{
    uint32_t faites = 0;

    while (faites < AUDIO_GRAIN && s->nombre > 0) {
        const AudioTampon *t = &s->file[s->tete];
        const int16_t *lu = t->pcm + (size_t)s->position * AUDIO_CANAUX;
        uint32_t n = t->trames - s->position;
        uint32_t i;

        if (n > AUDIO_GRAIN - faites)
            n = AUDIO_GRAIN - faites;
        for (i = 0; i < n * AUDIO_CANAUX; i++)
            melange[faites * AUDIO_CANAUX + i] += lu[i];
        faites += n;
        s->position += n;
        if (s->position == t->trames) {
            s->position = 0;
            s->tete = (s->tete + 1) % AUDIO_MAX_TAMPONS;
            s->nombre--;
        }
    }
    if (s->nombre == 0)
        s->en_lecture = 0;
    return faites;
}

int audio_pomper(AudioPeripherique *p)
{
    int32_t melange[AUDIO_GRAIN * AUDIO_CANAUX] = {0};
    int16_t *grain;
    uint32_t lues = 0;
    int i, r;

    if (p == NULL || !p->ouvert)
        return AUDIO_ERR_ARGUMENT;
    for (i = 0; i < AUDIO_MAX_SOURCES; i++) {
        if (p->sources[i].utilisee && p->sources[i].en_lecture)
            lues += melanger_source(&p->sources[i], melange);
    }
    if (lues == 0)
        return 0;

    grain = p->sortie[p->grain_courant];
    for (i = 0; i < AUDIO_GRAIN * AUDIO_CANAUX; i++) {
        int32_t v = melange[i];

        if (v > INT16_MAX)
            v = INT16_MAX;
        else if (v < INT16_MIN)
            v = INT16_MIN;
        grain[i] = (int16_t)v;
    }
    r = sortie_ecrire(p, grain);
    if (r != AUDIO_OK)
        return r;
    p->grain_courant ^= 1u;
    return 1;
}

int audio_fermer(AudioPeripherique *p)
{
    int r;

    if (p == NULL || !p->ouvert)
        return AUDIO_ERR_ARGUMENT;
    r = sortie_fermer(p);
    memset(p, 0, sizeof *p);
    return r;
}
