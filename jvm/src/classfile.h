/* Parseur minimal du format de fichier .class Java (JVMS chapitre 4).
 * Portable C99 : n'utilise que la libc standard, pour rester compatible
 * avec une libc PS4 plus tard. Aucune allocation dynamique : l'appelant
 * fournit toute la mémoire via classfile_mem. */
#ifndef CLASSFILE_H
#define CLASSFILE_H

#include <stdint.h>
#include <stddef.h>

#define CLASS_MAGIC 0xCAFEBABEu

/* Tags de la constant pool (JVMS 4.4) */
enum cp_tag {
    CP_UTF8 = 1,
    CP_INTEGER = 3,
    CP_FLOAT = 4,
    CP_LONG = 5,
    CP_DOUBLE = 6,
    CP_CLASS = 7,
    CP_STRING = 8,
    CP_FIELDREF = 9,
    CP_METHODREF = 10,
    CP_INTERFACE_METHODREF = 11,
    CP_NAME_AND_TYPE = 12,
    CP_METHOD_HANDLE = 15,
    CP_METHOD_TYPE = 16,
    CP_DYNAMIC = 17,
    CP_INVOKE_DYNAMIC = 18,
    CP_MODULE = 19,
    CP_PACKAGE = 20
};

typedef struct {
    uint8_t tag;
    /* Pour CP_UTF8 : pointeur dans le buffer d'origine et longueur */
    const uint8_t *utf8;
    uint16_t utf8_len;
    /* Pour CP_CLASS, CP_STRING, etc. : premier index référencé
     * (pour CP_CLASS, index de l'UTF8 du nom) */
    uint16_t ref1;
    /* Pour CP_FIELDREF, CP_METHODREF, CP_INTERFACE_METHODREF, CP_NAME_AND_TYPE :
     * second index (name_and_type, ou descripteur). */
    uint16_t ref2;
    /* Pour CP_INTEGER et CP_FLOAT : bits bruts de la valeur (big-endian lu). */
    uint32_t value;
} cp_entry;

/* Attribut générique (JVMS 4.7) : le nom est un index de constant pool. */
typedef struct {
    uint16_t name_idx;
    uint32_t length;
    const uint8_t *data;
} attribute;

/* Champ ou méthode (JVMS 4.5, 4.6). Les attributs sont dans la pool
 * partagée `attrs`, à partir de attr_start sur attr_count entrées. */
typedef struct {
    uint16_t access_flags;
    uint16_t name_idx;
    uint16_t desc_idx;
    uint16_t attr_start;
    uint16_t attr_count;
} member;

/* Contenu décodé de l'attribut Code (JVMS 4.7.3) */
typedef struct {
    uint16_t max_stack;
    uint16_t max_locals;
    uint32_t code_length;
    const uint8_t *code;
} code_attr;

typedef struct {
    uint16_t minor_version;
    uint16_t major_version;
    uint16_t cp_count;        /* valeur du champ constant_pool_count */
    cp_entry *cp;             /* index 1..cp_count-1 (index 0 inutilisé) */
    uint16_t access_flags;
    uint16_t this_class;
    uint16_t super_class;
    uint16_t field_count;
    member *fields;
    uint16_t method_count;
    member *methods;
    uint16_t attr_start;      /* attributs de classe dans la pool partagée */
    uint16_t attr_count;
} classfile;

/* Mémoire fournie par l'appelant (tailles maximales). */
typedef struct {
    cp_entry *cp;          uint16_t cp_max;
    member *fields;        uint16_t field_max;
    member *methods;       uint16_t method_max;
    attribute *attrs;      uint16_t attr_max;
} classfile_mem;

/* Retourne 0 si OK, négatif en cas d'erreur. */
int classfile_parse(const uint8_t *data, size_t len, classfile *out,
                    const classfile_mem *mem);

/* Retourne 0 si la méthode `m` a un attribut Code, décodé dans `out`.
 * Retourne -1 si pas de Code (méthode abstraite ou native). */
int classfile_get_code(const classfile *cf, const member *m,
                       const attribute *attrs, code_attr *out);

/* Compare un UTF8 de la pool à une chaîne C. */
int classfile_utf8_eq(const classfile *cf, uint16_t idx, const char *s);

#endif
