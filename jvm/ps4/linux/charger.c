/* Charge une bibliothèque Linux x86-64 (.so) sur PS4. Le processeur et la façon d'appeler les fonctions sont les mêmes ; seuls changent le format
 * du programme et le système. Les mods apportent la leur (PhysX, zstd, SQLite, ImGui, Caxton) : on la lit dans le fichier que Java a extrait du mod,
 * on la place en mémoire, et linux.c lui répond à la place de la glibc. Rien des mods n'est copié ni modifié dans l'Atelier.
 * Se compile aussi sur PC (tests/linux), où linuxFonction() rend celles de la vraie glibc. */
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "linux.h"

#define PAGE 0x4000UL
#define MAX_SO 48
#define TALON 32                /* une fonction absente : un petit code qui dit son nom */
#ifndef R_X86_64_IRELATIVE
#define R_X86_64_IRELATIVE 37
#endif
#ifndef STT_GNU_IFUNC
#define STT_GNU_IFUNC 10
#endif
#ifndef DT_GNU_HASH
#define DT_GNU_HASH 0x6ffffef5
#endif

struct So {
    char chemin[512]; const char *nom;
    char *base; size_t taille;
    Elf64_Phdr *ph; int nph;
    const Elf64_Sym *sym; const char *str; uint32_t nsym;
    const uint32_t *gnu, *sysv;
    const char *var; size_t varInit, varTaille, varAlign;     /* variables par fil */
    char *cadre;                    /* .eh_frame_hdr, pour les exceptions C++ */
    So *dep[8]; int ndep;
    int pret;                       /* prête à répondre ; une place prise mais pas prête est en cours de chargement */
};
static So libs[MAX_SO + 1];         /* la dernière place : le système */
static volatile int nlibs;
static pthread_mutex_t verrou = PTHREAD_MUTEX_INITIALIZER;
static __thread int dedans;     /* une bibliothèque en ouvre une autre pendant sa mise en route */
static char erreur[300];

const char *soErreur(void) { return erreur; }
int soEst(const void *p) { return (const char *)p >= (const char *)libs && (const char *)p < (const char *)(libs + MAX_SO + 1); }
static So *rate(const char *f, ...) {
    va_list a; va_start(a, f); vsnprintf(erreur, sizeof(erreur), f, a); va_end(a);
    printf("linux: %s\n", erreur);
    return NULL;
}

/* ---- chercher un nom dans une bibliothèque ---- */
static const Elf64_Sym *chercher(const So *s, const char *nom) {
    uint32_t i;
    if(s->gnu != NULL) {
        const uint32_t nb = s->gnu[0], premier = s->gnu[1], nf = s->gnu[2], dec = s->gnu[3];
        const uint64_t *filtre = (const uint64_t *)(s->gnu + 4);
        const uint32_t *seaux = (const uint32_t *)(filtre + nf), *chaine = seaux + nb;
        uint32_t h = 5381; const unsigned char *p; uint64_t m;
        for(p = (const unsigned char *)nom; *p; p++) h = h * 33 + *p;
        m = 1ULL << h % 64 | 1ULL << (h >> dec) % 64;
        if((filtre[h / 64 % nf] & m) != m || (i = seaux[h % nb]) < premier) return NULL;
        for(;; i++) {
            uint32_t c = chaine[i - premier];
            if((c | 1) == (h | 1) && strcmp(s->str + s->sym[i].st_name, nom) == 0 && s->sym[i].st_shndx != SHN_UNDEF) return &s->sym[i];
            if(c & 1) return NULL;
        }
    }
    if(s->sysv != NULL) {
        uint32_t h = 0, g; const unsigned char *p;
        for(p = (const unsigned char *)nom; *p; p++) { h = (h << 4) + *p; g = h & 0xf0000000; if(g) h ^= g >> 24; h &= ~g; }
        for(i = s->sysv[2 + h % s->sysv[0]]; i != 0; i = s->sysv[2 + s->sysv[0] + i])
            if(strcmp(s->str + s->sym[i].st_name, nom) == 0 && s->sym[i].st_shndx != SHN_UNDEF) return &s->sym[i];
    }
    return NULL;
}
static void *adresse(const So *s, const Elf64_Sym *y) {
    char *p = s->base + y->st_value;
    if(ELF64_ST_TYPE(y->st_info) == STT_GNU_IFUNC) return ((void *(*)(void))p)();     /* la variante faite pour ce processeur */
    return p;
}
void *soSymbole(So *s, const char *nom) {
    const Elf64_Sym *y;
    int i;
    if(s == &libs[MAX_SO]) return linuxFonction(nom);
    if((y = chercher(s, nom)) != NULL) return adresse(s, y);
    for(i = 0; i < s->ndep; i++) if((y = chercher(s->dep[i], nom)) != NULL) return adresse(s->dep[i], y);
    return NULL;
}

/* ---- variables par fil : chaque bibliothèque a son numéro, chaque fil sa copie, faite au premier usage ---- */
struct fin { void (*f)(void *); void *o; struct fin *avant; };
static __thread void *copies[MAX_SO];
static __thread struct fin *fins;
void *soVariable(size_t *index) {
    size_t k = index[0];
    if(k >= MAX_SO) abort();
    if(copies[k] == NULL) {
        const So *s = &libs[k];
        size_t a = s->varAlign < 16 ? 16 : s->varAlign;
        if(posix_memalign(&copies[k], a, s->varTaille + a) != 0) abort();
        memcpy(copies[k], s->var, s->varInit); memset((char *)copies[k] + s->varInit, 0, s->varTaille - s->varInit);
    }
    return (char *)copies[k] + index[1];
}
int soDestructeur(void (*f)(void *), void *o, void *so) {
    struct fin *n = malloc(sizeof(*n));
    (void)so;
    if(n == NULL) return -1;
    n->f = f; n->o = o; n->avant = fins; fins = n;
    return 0;
}
void soFilFini(void) {
    int i;
    while(fins != NULL) { struct fin *n = fins; fins = n->avant; n->f(n->o); free(n); }
    for(i = 0; i < nlibs; i++) if(copies[i] != NULL) { free(copies[i]); copies[i] = NULL; }
}

/* ---- retrouver une bibliothèque par une adresse de code : exceptions C++ ---- */
int soObjet(void *a, struct linux_objet *o) {
    int i;
    for(i = 0; i < nlibs; i++) if(libs[i].base != NULL && libs[i].chemin[0] && (char *)a >= libs[i].base && (char *)a < libs[i].base + libs[i].taille) {
        memset(o, 0, sizeof(*o)); o->debut = libs[i].base; o->fin = libs[i].base + libs[i].taille; o->cadre = libs[i].cadre;
        return libs[i].cadre != NULL ? 0 : -1;
    }
    return -1;
}
const char *soFichier(const void *a, void **base) {
    int i;
    for(i = 0; i < nlibs; i++) if(libs[i].base != NULL && libs[i].chemin[0] && (const char *)a >= libs[i].base && (const char *)a < libs[i].base + libs[i].taille) { *base = libs[i].base; return libs[i].chemin; }
    return NULL;
}
int soParcourir(int (*f)(void *, size_t, void *), void *d) {
    struct { Elf64_Addr base; const char *nom; const Elf64_Phdr *ph; Elf64_Half n; unsigned long long ajouts, retraits; size_t var; void *donnees; } x;
    int i, r = 0;
    for(i = 0; i < nlibs && r == 0; i++) if(libs[i].pret) {
        memset(&x, 0, sizeof(x)); x.base = (Elf64_Addr)libs[i].base; x.nom = libs[i].chemin; x.ph = libs[i].ph; x.n = libs[i].nph; x.ajouts = nlibs;
        r = f(&x, sizeof(x), d);
    }
    return r;
}

/* ---- charger ---- */
static long absente(const char *nom) { printf("linux: fonction absente appelee : %s\n", nom); fflush(stdout); errno = ENOSYS; return -1; }
/* movabs $nom,%rdi ; movabs $absente,%rax ; jmp *%rax */
static void *talon(char *t, const char *nom) {
    static const unsigned char c[] = { 0x48, 0xbf, 0, 0, 0, 0, 0, 0, 0, 0, 0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xe0 };
    void *f = (void *)absente;
    memcpy(t, c, sizeof(c)); memcpy(t + 2, &nom, 8); memcpy(t + 12, &f, 8);
    return t;
}
static int fourni(const char *n) {       /* ce que linux.c remplace */
    static const char *const l[] = { "libc.so", "libm.so", "libpthread.so", "libdl.so", "librt.so", "ld-linux", "libutil.so", "linux-vdso", "libc.musl", "ld-musl", "libjava.so", "libjvm.so" };
    unsigned i;
    for(i = 0; i < sizeof(l) / sizeof(*l); i++) if(strncmp(n, l[i], strlen(l[i])) == 0) return 1;
    return 0;
}
static So *ouvrir(const char *chemin, int profondeur);
static So *dependance(const So *s, const char *nom, int profondeur) {
    static const char *const la[] = { NULL, "/data/mcps4/launcher/linux", "/app0/linux" };
    char c[700]; int i;
    for(i = 0; i < nlibs; i++) if(libs[i].pret && strcmp(libs[i].nom, nom) == 0) return &libs[i];
    for(i = 0; i < 3; i++) {
        if(i == 0) snprintf(c, sizeof(c), "%.*s%s", (int)(s->nom - s->chemin), s->chemin, nom); else snprintf(c, sizeof(c), "%s/%s", la[i], nom);
        if(access(c, R_OK) == 0) return ouvrir(c, profondeur + 1);
    }
    if(getenv("LINUX_LIBS") != NULL) { snprintf(c, sizeof(c), "%s/%s", getenv("LINUX_LIBS"), nom); if(access(c, R_OK) == 0) return ouvrir(c, profondeur + 1); }
    return rate("%s demande %s, absente", s->nom, nom);
}
static void *resoudre(So *s, const char *nom) {
    const Elf64_Sym *y; void *p; int i;
    if((p = linuxFonction(nom)) != NULL) return p;
    if((y = chercher(s, nom)) != NULL) return adresse(s, y);
    for(i = 0; i < s->ndep; i++) if((y = chercher(s->dep[i], nom)) != NULL) return adresse(s->dep[i], y);
    for(i = 0; i < nlibs; i++) if(libs[i].pret && (y = chercher(&libs[i], nom)) != NULL) return adresse(&libs[i], y);
    return NULL;
}
static So *ouvrir(const char *chemin, int profondeur) {
    struct stat st;
    Elf64_Ehdr *eh; Elf64_Phdr *ph; Elf64_Dyn *d = NULL, *q; const Elf64_Rela *rela = NULL, *plt = NULL;
    size_t nrela = 0, nplt = 0, span = 0, got = 0, i, ninit = 0; ssize_t k;
    void (*init)(void) = NULL; void (**tab)(int, char **, char **) = NULL;
    char *f, *base, *place; const uint64_t *relr = NULL; size_t nrelr = 0;
    uint32_t demandes[16]; int nd = 0, fd, j, manque = 0, passe; So *s;
    for(j = 0; j < nlibs; j++) if(strcmp(libs[j].chemin, chemin) == 0) return libs[j].pret ? &libs[j] : rate("%s se demande elle-meme", chemin);
    if(nlibs == MAX_SO || profondeur > 6) return rate("trop de bibliotheques");
    if(strlen(chemin) >= sizeof(s->chemin)) return rate("chemin trop long");
    if((fd = open(chemin, O_RDONLY)) < 0) return rate("%s illisible", chemin);
    if(fstat(fd, &st) != 0 || st.st_size < (off_t)sizeof(*eh) || (f = malloc(st.st_size)) == NULL) { close(fd); return rate("%s illisible", chemin); }
    while(got < (size_t)st.st_size && (k = read(fd, f + got, st.st_size - got)) > 0) got += k;
    close(fd);
    eh = (Elf64_Ehdr *)f; ph = (Elf64_Phdr *)(f + eh->e_phoff);
    if(got != (size_t)st.st_size || memcmp(eh->e_ident, "\177ELF\2\1", 6) != 0 || eh->e_machine != EM_X86_64 || eh->e_type != ET_DYN
            || eh->e_phentsize != sizeof(*ph) || eh->e_phoff > got || eh->e_phnum * sizeof(*ph) > got - eh->e_phoff) { free(f); return rate("%s n'est pas une bibliotheque Linux 64 bits", chemin); }
    for(j = 0; j < eh->e_phnum; j++) if(ph[j].p_type == PT_LOAD) {
        size_t fin = ph[j].p_vaddr + ph[j].p_memsz;
        if(ph[j].p_offset > got || ph[j].p_filesz > got - ph[j].p_offset || ph[j].p_filesz > ph[j].p_memsz || fin < ph[j].p_vaddr || fin > 1UL << 30) { free(f); return rate("%s abimee", chemin); }
        if(fin > span) span = fin;
    }
    for(j = 0; j < nlibs && libs[j].chemin[0] != 0; j++) ;       /* la place d'un échec ressert */
    s = &libs[j]; memset(s, 0, sizeof(*s)); if(j == nlibs) nlibs++;
    snprintf(s->chemin, sizeof(s->chemin), "%s", chemin); s->nom = strrchr(s->chemin, '/') ? strrchr(s->chemin, '/') + 1 : s->chemin;
    /* au plus un talon par ajustement de fonction : la place est comptée après lecture de la table, d'où cette réserve large mais jamais touchée */
    span = (span + PAGE - 1) & -PAGE; s->taille = span + ((eh->e_phnum * sizeof(*ph) + 4096 * TALON + PAGE - 1) & -PAGE);
    base = mmap(NULL, s->taille, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON, -1, 0);
    if(base == MAP_FAILED) { free(f); s->chemin[0] = 0; return rate("%s : %zu Ko executables refuses", s->nom, s->taille >> 10); }
    for(j = 0; j < eh->e_phnum; j++) if(ph[j].p_type == PT_LOAD) memcpy(base + ph[j].p_vaddr, f + ph[j].p_offset, ph[j].p_filesz);
    s->base = base; s->nph = eh->e_phnum; s->ph = (Elf64_Phdr *)(base + span); memcpy(s->ph, ph, eh->e_phnum * sizeof(*ph));
    place = base + span + ((eh->e_phnum * sizeof(*ph) + 63) & -64UL);
    free(f); ph = s->ph;
    for(j = 0; j < s->nph; j++) {
        if(ph[j].p_type == PT_DYNAMIC) d = (Elf64_Dyn *)(base + ph[j].p_vaddr);
        else if(ph[j].p_type == PT_GNU_EH_FRAME) s->cadre = base + ph[j].p_vaddr;
        else if(ph[j].p_type == PT_TLS) { s->var = base + ph[j].p_vaddr; s->varInit = ph[j].p_filesz; s->varTaille = ph[j].p_memsz; s->varAlign = ph[j].p_align; }
    }
    if(d == NULL) { s->chemin[0] = 0; munmap(base, s->taille); return rate("%s sans table", chemin); }
    for(q = d; q->d_tag != DT_NULL; q++) {
        void *p = base + q->d_un.d_ptr;
        switch(q->d_tag) {
            case DT_SYMTAB: s->sym = p; break;
            case DT_STRTAB: s->str = p; break;
            case DT_GNU_HASH: s->gnu = p; break;
            case DT_HASH: s->sysv = p; break;
            case DT_RELA: rela = p; break;
            case DT_RELASZ: nrela = q->d_un.d_val / sizeof(*rela); break;
            case DT_JMPREL: plt = p; break;
            case DT_PLTRELSZ: nplt = q->d_un.d_val / sizeof(*plt); break;
            case 36: relr = p; break;                                        /* DT_RELR */
            case 35: nrelr = q->d_un.d_val / 8; break;
            case DT_INIT: init = (void (*)(void))p; break;
            case DT_INIT_ARRAY: tab = p; break;
            case DT_INIT_ARRAYSZ: ninit = q->d_un.d_val / 8; break;
            case DT_NEEDED: if(nd < 16) demandes[nd++] = q->d_un.d_val; break;
        }
    }
    if(s->sym == NULL || s->str == NULL) { s->chemin[0] = 0; munmap(base, s->taille); return rate("%s sans symboles", chemin); }
    for(j = 0; j < nd; j++) {
        So *x;
        if(fourni(s->str + demandes[j])) continue;
        if((x = dependance(s, s->str + demandes[j], profondeur)) == NULL) { s->chemin[0] = 0; munmap(base, s->taille); return NULL; }
        if(s->ndep < 8) s->dep[s->ndep++] = x;
    }
    for(i = 0; i < nrelr; i++) {         /* ajustements relatifs condensés */
        static uint64_t *w;
        if(!(relr[i] & 1)) { w = (uint64_t *)(base + relr[i]); *w++ += (uint64_t)base; }
        else { uint64_t b = relr[i] >> 1; for(j = 0; b; j++, b >>= 1) if(b & 1) w[j] += (uint64_t)base; w += 63; }
    }
    for(passe = 0; passe < 2; passe++) for(i = 0; i < nrela + nplt; i++) {      /* les variantes par processeur en dernier : leur choix se sert du reste */
        const Elf64_Rela *r = i < nrela ? &rela[i] : &plt[i - nrela];
        uint64_t *ou = (uint64_t *)(base + r->r_offset); unsigned t = ELF64_R_TYPE(r->r_info);
        const Elf64_Sym *y = &s->sym[ELF64_R_SYM(r->r_info)]; const char *nom = s->str + y->st_name;
        if((t == R_X86_64_IRELATIVE) != passe) continue;
        switch(t) {
            case R_X86_64_NONE: break;
            case R_X86_64_RELATIVE: *ou = (uint64_t)base + r->r_addend; break;
            case R_X86_64_IRELATIVE: *ou = (uint64_t)((void *(*)(void))(base + r->r_addend))(); break;
            case R_X86_64_DTPMOD64: case R_X86_64_DTPOFF64: {        /* variable par fil, d'ici ou d'une autre bibliothèque (std::call_once) */
                const So *de = s; const Elf64_Sym *z = y; int m;
                if(ELF64_R_SYM(r->r_info) != 0 && y->st_shndx == SHN_UNDEF) for(z = NULL, m = 0; m < nlibs && z == NULL; m++) if(libs[m].pret && (z = chercher(&libs[m], nom)) != NULL) de = &libs[m];
                if(z == NULL) { s->chemin[0] = 0; munmap(base, s->taille); return rate("%s : variable par fil absente", chemin); }
                *ou = t == R_X86_64_DTPMOD64 ? (uint64_t)(de - libs) : z->st_value + r->r_addend; break; }
            case R_X86_64_64: case R_X86_64_GLOB_DAT: case R_X86_64_JUMP_SLOT: {
                char *p = ELF64_ST_BIND(y->st_info) == STB_LOCAL ? base + y->st_value : resoudre(s, nom);
                if(p == NULL && ELF64_ST_BIND(y->st_info) != STB_WEAK && place + TALON <= base + s->taille) {
                    p = talon(place, nom); place += TALON;
                    if(manque++ < 12) printf("linux: %s, absente : %s\n", s->nom, nom);
                }
                *ou = p == NULL ? 0 : (uint64_t)p + (t == R_X86_64_64 ? r->r_addend : 0); break; }
            default: s->chemin[0] = 0; munmap(base, s->taille); return rate("%s : ajustement %u inconnu", chemin, t);
        }
    }
    s->pret = 1;
    printf("linux: %s chargee en %p, %zu Ko, %d fonction(s) absente(s)\n", s->nom, (void *)base, s->taille >> 10, manque);
    if(init != NULL && (char *)init != base) init();
    { static char *av[] = { "java", NULL }; extern char **environ; for(i = 0; i < ninit; i++) if(tab[i] != NULL && tab[i] != (void *)-1) tab[i](1, av, environ); }
    return s;
}
So *soOuvrir(const char *chemin) {
    /* le système lui-même, demandé par son nom (RSLS) : linux.c répond */
    static const char *const systeme[] = { "libc.so.6", "libm.so.6", "libpthread.so.0", "libdl.so.2", "librt.so.1", "libc.so" };
    unsigned j;
    for(j = 0; j < sizeof(systeme) / sizeof(*systeme); j++) if(strcmp(chemin, systeme[j]) == 0) return &libs[MAX_SO];
    if(strstr(chemin, "/libsyslookup.so") != NULL) return &libs[MAX_SO];        /* le « système » vu par java.lang.foreign */
    if(chemin[0] != '/') { snprintf(erreur, sizeof(erreur), "%s : inconnue sur PS4", chemin); return NULL; }
    /* celles-ci ne servent qu'au vrai Linux (réseau epoll, signaux, console de texte) : leur mod sait s'en passer */
    static const char *const refus[] = { "netty", "asyncProfiler", "async-profiler", "jansi", "jline", "epoll", "io_uring", "jnidispatch", "flite", "junixsocket" };
    const char *n = strrchr(chemin, '/') ? strrchr(chemin, '/') + 1 : chemin;
    So *s; unsigned i;
    for(i = 0; i < sizeof(refus) / sizeof(*refus); i++) if(strstr(n, refus[i]) != NULL) { snprintf(erreur, sizeof(erreur), "%s : reservee a Linux", n); return NULL; }
    if(!dedans++) pthread_mutex_lock(&verrou);
    s = ouvrir(chemin, 0);
    if(!--dedans) pthread_mutex_unlock(&verrou);
    return s;
}
