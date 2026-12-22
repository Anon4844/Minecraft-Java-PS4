#include <limits.h>
#include <string.h>
#include "jimage.h"

#define HEADER_SIZE     28u
#define HASH_MULTIPLIER 0x01000193u

enum {
    ATTR_MODULE = 1,
    ATTR_PARENT = 2,
    ATTR_BASE = 3,
    ATTR_EXTENSION = 4,
    ATTR_OFFSET = 5,
    ATTR_COMPRESSED = 6,
    ATTR_UNCOMPRESSED = 7,
    ATTR_COUNT = 8
};

/* 7 attributs de 9 octets au plus, et l'octet de fin. */
#define LOCATION_MAX 64u

static uint32_t get_u4(const uint8_t *b, int big_endian) {
    if (big_endian)
        return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) |
               ((uint32_t)b[2] << 8) | (uint32_t)b[3];
    return ((uint32_t)b[3] << 24) | ((uint32_t)b[2] << 16) |
           ((uint32_t)b[1] << 8) | (uint32_t)b[0];
}

static int read_at(FILE *f, uint64_t pos, void *buf, size_t n) {
    if (pos > (uint64_t)LONG_MAX) return JIMAGE_E_IO;
    if (fseek(f, (long)pos, SEEK_SET) != 0) return JIMAGE_E_IO;
    if (fread(buf, 1, n, f) != n) return JIMAGE_E_IO;
    return JIMAGE_OK;
}

static uint32_t hash_path(const char *s, uint32_t seed) {
    for (; *s != '\0'; s++)
        seed = (seed * HASH_MULTIPLIER) ^ (uint8_t)*s;
    return seed & 0x7FFFFFFFu;
}

static int read_header(jimage *img) {
    uint8_t h[HEADER_SIZE];
    long end;
    int r;

    if (fseek(img->f, 0, SEEK_END) != 0) return JIMAGE_E_IO;
    end = ftell(img->f);
    if (end < 0) return JIMAGE_E_IO;
    img->file_size = (uint64_t)end;
    if (img->file_size < HEADER_SIZE) return JIMAGE_E_MAGIC;

    r = read_at(img->f, 0, h, sizeof h);
    if (r != JIMAGE_OK) return r;

    if (get_u4(h, 0) == JIMAGE_MAGIC) img->big_endian = 0;
    else if (get_u4(h, 1) == JIMAGE_MAGIC) img->big_endian = 1;
    else return JIMAGE_E_MAGIC;

    if (get_u4(h + 4, img->big_endian) != 0x00010000u) return JIMAGE_E_VERSION;
    img->resource_count = get_u4(h + 12, img->big_endian);
    img->table_length   = get_u4(h + 16, img->big_endian);
    img->locations_size = get_u4(h + 20, img->big_endian);
    img->strings_size   = get_u4(h + 24, img->big_endian);

    img->redirect_pos  = HEADER_SIZE;
    img->offsets_pos   = img->redirect_pos + (uint64_t)img->table_length * 4;
    img->locations_pos = img->offsets_pos + (uint64_t)img->table_length * 4;
    img->strings_pos   = img->locations_pos + img->locations_size;
    img->data_pos      = img->strings_pos + img->strings_size;

    if (img->table_length == 0 || img->data_pos > img->file_size)
        return JIMAGE_E_FORMAT;
    return JIMAGE_OK;
}

int jimage_open(jimage *img, const char *filename) {
    int r;
    memset(img, 0, sizeof *img);
    img->f = fopen(filename, "rb");
    if (!img->f) return JIMAGE_E_IO;
    r = read_header(img);
    if (r != JIMAGE_OK) jimage_close(img);
    return r;
}

void jimage_close(jimage *img) {
    if (img->f) fclose(img->f);
    img->f = NULL;
}

static int read_location(const jimage *img, uint32_t off,
                         uint64_t attrs[ATTR_COUNT]) {
    uint8_t b[LOCATION_MAX];
    size_t n = sizeof b, p = 0;
    int r;

    memset(attrs, 0, ATTR_COUNT * sizeof attrs[0]);
    if (off >= img->locations_size) return JIMAGE_E_FORMAT;
    if (img->locations_size - off < n) n = img->locations_size - off;
    r = read_at(img->f, img->locations_pos + off, b, n);
    if (r != JIMAGE_OK) return r;

    while (p < n) {
        unsigned kind = b[p] >> 3;
        size_t len = (size_t)(b[p] & 7u) + 1;
        uint64_t v = 0;
        if (kind == 0) return JIMAGE_OK;
        p++;
        if (kind >= ATTR_COUNT || len > n - p) return JIMAGE_E_FORMAT;
        while (len-- > 0) v = (v << 8) | b[p++];
        attrs[kind] = v;
    }
    return JIMAGE_E_FORMAT;             /* pas d'octet de fin */
}

/* Vérifie que la chaîne stockée à `off` est un préfixe de *path et avance
 * *path d'autant. JIMAGE_E_NOT_FOUND si elle diffère. */
static int match_string(const jimage *img, uint64_t off, const char **path) {
    uint8_t b[64];
    while (off < img->strings_size) {
        size_t n = sizeof b, i;
        int r;
        if (img->strings_size - off < n) n = (size_t)(img->strings_size - off);
        r = read_at(img->f, img->strings_pos + off, b, n);
        if (r != JIMAGE_OK) return r;
        for (i = 0; i < n; i++) {
            if (b[i] == 0) return JIMAGE_OK;
            if ((uint8_t)**path != b[i]) return JIMAGE_E_NOT_FOUND;
            (*path)++;
        }
        off += n;
    }
    return JIMAGE_E_FORMAT;             /* chaîne non terminée */
}

static int match_char(const char **path, char c) {
    if (**path != c) return JIMAGE_E_NOT_FOUND;
    (*path)++;
    return JIMAGE_OK;
}

/* Compare `path` à "/module/parent/base.extension". */
static int match_path(const jimage *img, const uint64_t attrs[ATTR_COUNT],
                      const char *path) {
    int r;
    if (attrs[ATTR_MODULE] != 0) {
        if ((r = match_char(&path, '/')) != JIMAGE_OK) return r;
        if ((r = match_string(img, attrs[ATTR_MODULE], &path)) != JIMAGE_OK) return r;
        if ((r = match_char(&path, '/')) != JIMAGE_OK) return r;
    }
    if (attrs[ATTR_PARENT] != 0) {
        if ((r = match_string(img, attrs[ATTR_PARENT], &path)) != JIMAGE_OK) return r;
        if ((r = match_char(&path, '/')) != JIMAGE_OK) return r;
    }
    if ((r = match_string(img, attrs[ATTR_BASE], &path)) != JIMAGE_OK) return r;
    if (attrs[ATTR_EXTENSION] != 0) {
        if ((r = match_char(&path, '.')) != JIMAGE_OK) return r;
        if ((r = match_string(img, attrs[ATTR_EXTENSION], &path)) != JIMAGE_OK) return r;
    }
    return *path == '\0' ? JIMAGE_OK : JIMAGE_E_NOT_FOUND;
}

int jimage_find(jimage *img, const char *path, jimage_location *loc) {
    uint8_t b[4];
    uint64_t attrs[ATTR_COUNT];
    uint32_t v, index;
    int r;

    index = hash_path(path, HASH_MULTIPLIER) % img->table_length;
    r = read_at(img->f, img->redirect_pos + (uint64_t)index * 4, b, sizeof b);
    if (r != JIMAGE_OK) return r;
    v = get_u4(b, img->big_endian);
    if (v == 0) return JIMAGE_E_NOT_FOUND;
    if (v & 0x80000000u) index = ~v;    /* -1 - v en complément à deux */
    else index = hash_path(path, v) % img->table_length;
    if (index >= img->table_length) return JIMAGE_E_FORMAT;

    r = read_at(img->f, img->offsets_pos + (uint64_t)index * 4, b, sizeof b);
    if (r != JIMAGE_OK) return r;
    r = read_location(img, get_u4(b, img->big_endian), attrs);
    if (r != JIMAGE_OK) return r;
    r = match_path(img, attrs, path);
    if (r != JIMAGE_OK) return r;

    loc->offset = attrs[ATTR_OFFSET];
    loc->compressed_size = attrs[ATTR_COMPRESSED];
    loc->size = attrs[ATTR_UNCOMPRESSED];
    return JIMAGE_OK;
}

int jimage_read(jimage *img, const jimage_location *loc,
                uint8_t *buf, size_t cap) {
    uint64_t avail = img->file_size - img->data_pos;
    if (loc->compressed_size != 0) return JIMAGE_E_COMPRESSED;
    if (loc->offset > avail || loc->size > avail - loc->offset)
        return JIMAGE_E_FORMAT;
    if (loc->size > cap) return JIMAGE_E_TOO_SMALL;
    return read_at(img->f, img->data_pos + loc->offset, buf, (size_t)loc->size);
}

const char *jimage_strerror(int status) {
    switch (status) {
    case JIMAGE_OK:           return "ok";
    case JIMAGE_E_IO:         return "erreur d'entrée/sortie";
    case JIMAGE_E_MAGIC:      return "magie jimage absente";
    case JIMAGE_E_VERSION:    return "version jimage non prise en charge";
    case JIMAGE_E_FORMAT:     return "image jimage incohérente";
    case JIMAGE_E_NOT_FOUND:  return "ressource introuvable";
    case JIMAGE_E_COMPRESSED: return "ressource compressée non prise en charge";
    case JIMAGE_E_TOO_SMALL:  return "buffer trop petit";
    default:                  return "erreur inconnue";
    }
}
