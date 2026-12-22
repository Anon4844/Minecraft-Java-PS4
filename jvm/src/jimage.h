/* Lecteur minimal du format jimage (fichier lib/modules d'un JDK 9+).
 * C99, stdio uniquement, aucune allocation dynamique : l'index n'est pas
 * chargé en mémoire, chaque recherche lit dans le fichier les quelques
 * entrées dont elle a besoin. L'appelant fournit le buffer de sortie.
 *
 * Format (version 1.0), d'après jdk.internal.jimage (ImageHeader,
 * ImageStringsReader, ImageLocation, BasicImageReader) :
 *
 *   en-tête    7 x u4 : magie 0xCAFEDADA, version (majeure << 16 | mineure),
 *              flags, resource_count, table_length, locations_size,
 *              strings_size
 *   redirect   table_length x s4
 *   offsets    table_length x u4 (offsets dans la zone locations)
 *   locations  locations_size octets
 *   strings    strings_size octets (UTF-8 modifié, terminé par 0)
 *   ressources (les offsets de contenu sont relatifs au début de cette zone)
 *
 * L'en-tête et les tables redirect/offsets ont le boutisme de la machine qui
 * a produit l'image ; la magie permet de le détecter.
 *
 * Location : suite d'attributs. Un octet b = (type << 3) | (n - 1), puis une
 * valeur big-endian de n octets (1 à 8). Un octet b <= 7 termine la liste.
 * Un attribut absent vaut 0. Types : 1 module, 2 parent, 3 base, 4 extension
 * (offsets dans strings), 5 offset du contenu, 6 taille compressée
 * (0 = non compressé), 7 taille décompressée.
 * Nom complet : "/module/parent/base.extension".
 *
 * Recherche (hachage parfait) :
 *   h(s, graine) : pour chaque octet c, graine = (graine * 0x01000193) ^ c ;
 *                  résultat & 0x7FFFFFFF
 *   r = redirect[h(nom, 0x01000193) % table_length]
 *   r < 0 : index = -1 - r
 *   r > 0 : index = h(nom, r) % table_length
 *   r = 0 : absent
 *   Un nom absent peut tomber sur une entrée existante : le nom stocké doit
 *   donc être comparé au nom demandé.
 *
 * Limite : les ressources compressées (jlink --compress) sont détectées mais
 * pas décompressées ; jimage_read retourne JIMAGE_E_COMPRESSED. */
#ifndef JIMAGE_H
#define JIMAGE_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#define JIMAGE_MAGIC 0xCAFEDADAu

enum jimage_status {
    JIMAGE_OK = 0,
    JIMAGE_E_IO = -1,          /* ouverture, lecture ou positionnement */
    JIMAGE_E_MAGIC = -2,       /* pas un fichier jimage */
    JIMAGE_E_VERSION = -3,     /* version différente de 1.0 */
    JIMAGE_E_FORMAT = -4,      /* image tronquée ou incohérente */
    JIMAGE_E_NOT_FOUND = -5,
    JIMAGE_E_COMPRESSED = -6,  /* ressource compressée, non prise en charge */
    JIMAGE_E_TOO_SMALL = -7    /* buffer de l'appelant trop petit */
};

/* Un jimage partage la position de son FILE : pas d'usage concurrent. */
typedef struct {
    FILE *f;
    int big_endian;
    uint32_t resource_count;
    uint32_t table_length;
    uint32_t locations_size;
    uint32_t strings_size;
    /* Positions absolues dans le fichier */
    uint64_t redirect_pos;
    uint64_t offsets_pos;
    uint64_t locations_pos;
    uint64_t strings_pos;
    uint64_t data_pos;
    uint64_t file_size;
} jimage;

typedef struct {
    uint64_t offset;           /* relatif à data_pos */
    uint64_t compressed_size;  /* 0 = non compressé */
    uint64_t size;             /* taille décompressée */
} jimage_location;

/* Ouvre l'image et valide l'en-tête. En cas d'erreur, rien n'est à fermer. */
int jimage_open(jimage *img, const char *filename);
void jimage_close(jimage *img);

/* Cherche une ressource par nom complet, par exemple
 * "/java.base/java/util/ArrayList.class". */
int jimage_find(jimage *img, const char *path, jimage_location *loc);

/* Copie le contenu (loc->size octets) dans buf. */
int jimage_read(jimage *img, const jimage_location *loc,
                uint8_t *buf, size_t cap);

const char *jimage_strerror(int status);

#endif
