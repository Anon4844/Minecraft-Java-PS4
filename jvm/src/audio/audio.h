/*
 * Petite couche audio, destinée à tenir la place d'OpenAL.
 *
 * Un périphérique mélange plusieurs sources en un seul flux PCM signé 16 bits,
 * stéréo entrelacé (gauche, droite), à 48000 Hz. Sur PS4 le flux part vers
 * sceAudioOut ; sur PC il est écrit dans un fichier .raw (implémentation factice).
 *
 * Aucune allocation dynamique : la structure AudioPeripherique est fournie par
 * l'appelant et toutes les tailles sont fixes. La couche n'est pas protégée
 * contre les accès concurrents : un même périphérique doit être utilisé par un
 * seul fil d'exécution.
 */
#ifndef AUDIO_H
#define AUDIO_H

#include <stdint.h>

#define AUDIO_FREQUENCE     48000 /* Hz */
#define AUDIO_CANAUX        2
#define AUDIO_GRAIN         256   /* trames envoyées par appel à audio_pomper */
#define AUDIO_MAX_SOURCES   16    /* sources simultanées par périphérique */
#define AUDIO_MAX_TAMPONS   4     /* tampons en file par source */

#define AUDIO_OK             0
#define AUDIO_ERR_ARGUMENT  (-1) /* argument ou source invalide, périphérique fermé */
#define AUDIO_ERR_PLEIN     (-2) /* plus de source libre ou file pleine */
#define AUDIO_ERR_SYSTEME   (-3) /* échec de sceAudioOut ou du fichier */

typedef struct {
    const int16_t *pcm;  /* appartient à l'appelant */
    uint32_t trames;
} AudioTampon;

typedef struct {
    AudioTampon file[AUDIO_MAX_TAMPONS]; /* file circulaire */
    uint32_t tete;
    uint32_t nombre;
    uint32_t position;   /* trames déjà lues dans le tampon de tête */
    int utilisee;
    int en_lecture;
} AudioSource;

/* Les champs sont internes : ne passer que par les fonctions ci-dessous. */
typedef struct {
    AudioSource sources[AUDIO_MAX_SOURCES];
    /* Deux grains en alternance : la PS4 peut encore lire le précédent. */
    int16_t sortie[2][AUDIO_GRAIN * AUDIO_CANAUX];
    uint32_t grain_courant;
    int32_t poignee;     /* PS4 : poignée sceAudioOut */
    void *fichier;       /* PC : FILE * */
    int ouvert;
} AudioPeripherique;

/*
 * Ouvre le périphérique. chemin_pc désigne le fichier .raw à créer sur PC ;
 * il est ignoré sur PS4 (NULL accepté).
 */
int audio_ouvrir(AudioPeripherique *p, const char *chemin_pc);

/* Retourne l'identifiant (>= 0) d'une nouvelle source, ou un code d'erreur. */
int audio_source_creer(AudioPeripherique *p);
int audio_source_detruire(AudioPeripherique *p, int source);

/*
 * Ajoute un tampon PCM stéréo à la file de la source. trames compte les paires
 * gauche/droite. Les données ne sont pas copiées : elles doivent rester valides
 * et inchangées tant que le tampon est dans la file.
 */
int audio_source_envoyer(AudioPeripherique *p, int source,
                         const int16_t *pcm, uint32_t trames);

/* Nombre de tampons pas encore entièrement consommés, ou un code d'erreur. */
int audio_source_en_file(const AudioPeripherique *p, int source);

/* 1 si la source est en lecture, 0 sinon, ou un code d'erreur. */
int audio_source_en_lecture(const AudioPeripherique *p, int source);

int audio_jouer(AudioPeripherique *p, int source);

/* Arrête la source et vide sa file. */
int audio_arreter(AudioPeripherique *p, int source);

/*
 * Mélange et envoie un grain. À appeler en boucle ; sur PS4 l'appel bloque tant
 * que le grain précédent n'est pas consommé. Une source dont la file est vide
 * s'arrête. Retourne 1 si un grain a été envoyé, 0 s'il n'y avait rien à jouer,
 * ou un code d'erreur.
 */
int audio_pomper(AudioPeripherique *p);

/* Attend la fin du dernier grain (PS4) puis ferme le périphérique. */
int audio_fermer(AudioPeripherique *p);

#endif
