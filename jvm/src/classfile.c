#include <string.h>
#include "classfile.h"

/* Lecture big-endian (format .class) avec vérification de bornes. */
static int rd_u1(const uint8_t *d, size_t len, size_t *p, uint8_t *v) {
    if (*p + 1 > len) return -1;
    *v = d[*p]; *p += 1;
    return 0;
}

static int rd_u2(const uint8_t *d, size_t len, size_t *p, uint16_t *v) {
    if (*p + 2 > len) return -1;
    *v = (uint16_t)((d[*p] << 8) | d[*p + 1]);
    *p += 2;
    return 0;
}

static int rd_u4(const uint8_t *d, size_t len, size_t *p, uint32_t *v) {
    if (*p + 4 > len) return -1;
    *v = ((uint32_t)d[*p] << 24) | ((uint32_t)d[*p + 1] << 16) |
         ((uint32_t)d[*p + 2] << 8) | (uint32_t)d[*p + 3];
    *p += 4;
    return 0;
}

/* Lit une liste d'attributs et les range à partir de `*ai` dans la pool
 * partagée. Met à jour start/count. */
static int parse_attributes(const uint8_t *d, size_t len, size_t *p,
                            const classfile_mem *mem, uint16_t *ai,
                            uint16_t *start, uint16_t *count) {
    uint16_t n, k;
    if (rd_u2(d, len, p, &n) != 0) return -1;
    if ((size_t)*ai + n > mem->attr_max) return -6;
    *start = *ai;
    *count = n;
    for (k = 0; k < n; k++) {
        attribute *a = &mem->attrs[*ai];
        if (rd_u2(d, len, p, &a->name_idx) != 0) return -1;
        if (rd_u4(d, len, p, &a->length) != 0) return -1;
        if (*p + a->length > len) return -1;
        a->data = d + *p;
        *p += a->length;
        (*ai)++;
    }
    return 0;
}

/* Lit fields_count ou methods_count suivi de leurs entrées. */
static int parse_members(const uint8_t *d, size_t len, size_t *p,
                         const classfile_mem *mem, uint16_t *ai,
                         member *dst, uint16_t max, uint16_t *out_count) {
    uint16_t n, k;
    if (rd_u2(d, len, p, &n) != 0) return -1;
    if (n > max) return -7;
    *out_count = n;
    for (k = 0; k < n; k++) {
        member *m = &dst[k];
        if (rd_u2(d, len, p, &m->access_flags) != 0) return -1;
        if (rd_u2(d, len, p, &m->name_idx) != 0) return -1;
        if (rd_u2(d, len, p, &m->desc_idx) != 0) return -1;
        if (parse_attributes(d, len, p, mem, ai, &m->attr_start, &m->attr_count) != 0)
            return -1;
    }
    return 0;
}

int classfile_parse(const uint8_t *data, size_t len, classfile *out,
                    const classfile_mem *mem) {
    size_t p = 0;
    uint32_t magic;
    uint16_t cp_count, i, ai = 0;
    cp_entry *cp = mem->cp;

    if (rd_u4(data, len, &p, &magic) != 0) return -1;
    if (magic != CLASS_MAGIC) return -2;

    if (rd_u2(data, len, &p, &out->minor_version) != 0) return -1;
    if (rd_u2(data, len, &p, &out->major_version) != 0) return -1;

    if (rd_u2(data, len, &p, &cp_count) != 0) return -1;
    if (cp_count == 0 || cp_count > mem->cp_max) return -3;
    out->cp_count = cp_count;
    out->cp = cp;

    /* La constant pool commence à 1 ; Long et Double occupent deux index
     * (JVMS 4.4.5). */
    for (i = 1; i < cp_count; i++) {
        uint8_t tag;
        cp_entry *e = &cp[i];
        if (rd_u1(data, len, &p, &tag) != 0) return -1;
        e->tag = tag;
        e->utf8 = NULL;
        e->utf8_len = 0;
        e->ref1 = 0;
        e->ref2 = 0;
        e->value = 0;

        switch (tag) {
        case CP_UTF8: {
            uint16_t n;
            if (rd_u2(data, len, &p, &n) != 0) return -1;
            if (p + n > len) return -1;
            e->utf8 = data + p;
            e->utf8_len = n;
            p += n;
            break;
        }
        case CP_INTEGER:
        case CP_FLOAT:
            if (rd_u4(data, len, &p, &e->value) != 0) return -1;
            break;
        case CP_FIELDREF:
        case CP_METHODREF:
        case CP_INTERFACE_METHODREF:
        case CP_NAME_AND_TYPE:
        case CP_DYNAMIC:
        case CP_INVOKE_DYNAMIC:
            if (rd_u2(data, len, &p, &e->ref1) != 0) return -1;
            if (rd_u2(data, len, &p, &e->ref2) != 0) return -1;
            break;
        case CP_LONG:
        case CP_DOUBLE:
            p += 8;
            if (p > len) return -1;
            i++;
            if (i >= cp_count) return -4;
            cp[i].tag = 0;              /* entrée fantôme */
            break;
        case CP_CLASS:
        case CP_STRING:
        case CP_METHOD_TYPE:
        case CP_MODULE:
        case CP_PACKAGE:
            if (rd_u2(data, len, &p, &e->ref1) != 0) return -1;
            break;
        case CP_METHOD_HANDLE:
            p += 3;
            if (p > len) return -1;
            break;
        default:
            return -5;                  /* tag inconnu */
        }
    }

    if (rd_u2(data, len, &p, &out->access_flags) != 0) return -1;
    if (rd_u2(data, len, &p, &out->this_class) != 0) return -1;
    if (rd_u2(data, len, &p, &out->super_class) != 0) return -1;

    /* Interfaces : on ne les garde pas pour l'instant, on les saute. */
    {
        uint16_t ni, k;
        if (rd_u2(data, len, &p, &ni) != 0) return -1;
        for (k = 0; k < ni; k++) {
            uint16_t skip;
            if (rd_u2(data, len, &p, &skip) != 0) return -1;
        }
    }

    out->fields = mem->fields;
    if (parse_members(data, len, &p, mem, &ai, mem->fields, mem->field_max,
                      &out->field_count) != 0)
        return -1;

    out->methods = mem->methods;
    if (parse_members(data, len, &p, mem, &ai, mem->methods, mem->method_max,
                      &out->method_count) != 0)
        return -1;

    if (parse_attributes(data, len, &p, mem, &ai, &out->attr_start,
                         &out->attr_count) != 0)
        return -1;

    return 0;
}

int classfile_utf8_eq(const classfile *cf, uint16_t idx, const char *s) {
    size_t n = strlen(s);
    if (idx == 0 || idx >= cf->cp_count) return 0;
    if (cf->cp[idx].tag != CP_UTF8) return 0;
    return cf->cp[idx].utf8_len == n &&
           memcmp(cf->cp[idx].utf8, s, n) == 0;
}

int classfile_get_code(const classfile *cf, const member *m,
                       const attribute *attrs, code_attr *out) {
    uint16_t k;
    size_t p = 0;
    uint16_t exc_len;

    for (k = 0; k < m->attr_count; k++) {
        const attribute *a = &attrs[m->attr_start + k];
        if (!classfile_utf8_eq(cf, a->name_idx, "Code")) continue;

        /* max_stack u2, max_locals u2, code_length u4, code[] */
        if (a->length < 8) return -1;
        out->max_stack = (uint16_t)((a->data[0] << 8) | a->data[1]);
        out->max_locals = (uint16_t)((a->data[2] << 8) | a->data[3]);
        out->code_length = ((uint32_t)a->data[4] << 24) | ((uint32_t)a->data[5] << 16) |
                           ((uint32_t)a->data[6] << 8) | (uint32_t)a->data[7];
        p = 8;
        if (p + out->code_length > a->length) return -1;
        out->code = a->data + p;
        p += out->code_length;

        /* On vérifie seulement les bornes de la table des exceptions. */
        if (p + 2 > a->length) return -1;
        exc_len = (uint16_t)((a->data[p] << 8) | a->data[p + 1]);
        p += 2;
        if (p + (size_t)exc_len * 8 > a->length) return -1;
        return 0;
    }
    return -1;
}
