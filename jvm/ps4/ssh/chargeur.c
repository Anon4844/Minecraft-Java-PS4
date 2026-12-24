/* Mises à jour sans PKG : si /data/mcps4/nouveau.elf existe (c'est build/ps4_jvm/java.elf),
 * on le charge en mémoire et on lui passe la main, avant toute autre chose.
 * Au moindre doute, on renvoie et le programme installé démarre normalement. */
#include <elf.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "atelier.h"
#include "bascule.h"              /* mises à jour : échange des fichiers et retour en arrière */
#include "version.h"

#define NOUVEAU ATELIER "/nouveau.elf"
#define DEBUG_ELF ATELIER "/debug/nouveau.elf"  /* version Debug, voir bascule.h */
#define TEMOIN  ATELIER "/nouveau.essai"        /* retiré quand SSH est prêt */
#define PAGE 0x4000UL

int sceKernelGetModuleList(int *list, size_t max, size_t *count);
int sceKernelDlsym(int module, const char *name, void **addr);
int sceKernelMprotect(const void *addr, size_t len, int prot);

/* Variables par thread du programme chargé : elles prennent la place des nôtres,
 * d'où cette réserve. */
#ifndef TLS_RESERVE
#define TLS_RESERVE 16384
#endif
__thread char tls_reserve[TLS_RESERVE];
#define TLS_PLACE 16384     /* celle du programme installé, où qu'on en soit dans la chaîne */

/* Sortie audio (son_ps4.c) : liée dans le programme installé ; une mise à jour la cherche elle-même, car trouver() ne
 * verrait pas un module que le PKG n'a pas chargé. */
#if TLS_RESERVE == 16384
int sceAudioOutInit(void); int sceAudioOutOpen(int, int, int, unsigned, unsigned, unsigned); int sceAudioOutOutput(int, const void *);
void *const son_lien[3] = { (void *)sceAudioOutInit, (void *)sceAudioOutOpen, (void *)sceAudioOutOutput };
#else
void *const son_lien[3];
#endif

/* Fonctions du système dont se sert la version Debug, et pas la version publique : liées ici pour que trouver() les ait. */
int sceKernelGetSystemSwVersion(void *); int sceKernelAvailableFlexibleMemorySize(size_t *);
void *const debug_lien[2] = { (void *)sceKernelGetSystemSwVersion, (void *)sceKernelAvailableFlexibleMemorySize };

extern Elf64_Dyn _DYNAMIC[] __attribute__((weak));
extern char __text_start[];

static void dire(const char *fmt, ...) {
    char b[512];
    va_list ap;
    int n, fd = open(ATELIER "/chargeur.txt", O_WRONLY | O_CREAT | O_APPEND, 0666);
    va_start(ap, fmt); n = vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
    if(fd >= 0) { write(fd, b, n < (int)sizeof(b) ? n : (int)sizeof(b) - 1); close(fd); }
}

static void chargerFichier(const char *nom, const char *options, void *at_exit);

typedef struct { Elf64_Rela *rela, *plt; size_t nrela, nplt; Elf64_Sym *sym; const char *str; } Tables;

static void lireTables(Tables *t, char *base, const Elf64_Dyn *d) {
    memset(t, 0, sizeof(*t));
    for(; d->d_tag != DT_NULL; d++) switch(d->d_tag) {
        case DT_RELA: t->rela = (void *)(base + d->d_un.d_ptr); break;
        case DT_RELASZ: t->nrela = d->d_un.d_val / sizeof(Elf64_Rela); break;
        case DT_JMPREL: t->plt = (void *)(base + d->d_un.d_ptr); break;
        case DT_PLTRELSZ: t->nplt = d->d_un.d_val / sizeof(Elf64_Rela); break;
        case DT_SYMTAB: t->sym = (void *)(base + d->d_un.d_ptr); break;
        case DT_STRTAB: t->str = base + d->d_un.d_ptr; break;
    }
}

/* Fonction du système : celle que nous utilisons déjà, sinon on la demande au noyau. */
static void *trouver(const Tables *self, const char *name) {
    static int mods[128];
    static size_t n;
    size_t i;
    void *p = NULL;
    for(i = 0; i < self->nplt; i++)
        if(strcmp(self->str + self->sym[ELF64_R_SYM(self->plt[i].r_info)].st_name, name) == 0)
            return *(void **)(__text_start + self->plt[i].r_offset);
    for(i = 0; i < self->nrela; i++) {          /* adresses gardées dans une table */
        unsigned type = ELF64_R_TYPE(self->rela[i].r_info);
        if((type == R_X86_64_GLOB_DAT || (type == R_X86_64_64 && self->rela[i].r_addend == 0))
                && strcmp(self->str + self->sym[ELF64_R_SYM(self->rela[i].r_info)].st_name, name) == 0
                && *(void **)(__text_start + self->rela[i].r_offset) != NULL)
            return *(void **)(__text_start + self->rela[i].r_offset);
    }
    if(n == 0 && sceKernelGetModuleList(mods, 128, &n) != 0) n = 0;
    for(i = 0; i < n; i++) if(sceKernelDlsym(mods[i], name, &p) == 0 && p != NULL) return p;
    return NULL;
}

/* Moteur demandé par lancerAvec() juste avant de se relancer : fichier et options de Java, une seule fois. */
#define SUITE ATELIER "/suite.txt"
int preparerSuite(const char *moteur, const char *options) {
    FILE *f = fopen(SUITE, "w");
    if(f == NULL) return -1;
    fprintf(f, "%s\n%s\n", moteur, options);
    return fclose(f);
}
void chargerSuite(void) {
    static char moteur[256], options[512];
    FILE *f = fopen(SUITE, "r");
    int ok;
    if(f == NULL) return;
    ok = fgets(moteur, sizeof(moteur), f) != NULL && fgets(options, sizeof(options), f) != NULL;
    fclose(f); unlink(SUITE);
    if(!ok) return;
    moteur[strcspn(moteur, "\n")] = 0; options[strcspn(options, "\n")] = 0;
    unlink(TEMOIN);         /* un échec du moteur demandé ne doit pas condamner la mise à jour */
    chargerFichier(moteur, options, NULL);
}

/* Paquet installé depuis la dernière fois : ses fichiers passent avant ceux qu'on avait envoyés à la main (gardés en .avant),
 * et le launcher reçoit ses jars. /app0/paquet.txt : une marque, puis le nom de chaque jar. */
static int copierVers(const char *de, const char *vers) {
    static char b[1 << 16];
    char t[300];
    int a = open(de, O_RDONLY), c, bon;
    ssize_t n;
    if(a < 0) return -1;
    snprintf(t, sizeof(t), "%s.tmp", vers);
    if((c = open(t, O_WRONLY | O_CREAT | O_TRUNC, 0666)) < 0) { close(a); return -1; }
    while((n = read(a, b, sizeof(b))) > 0 && write(c, b, n) == n) ;
    bon = n == 0; close(a);
    if(close(c) != 0 || !bon || rename(t, vers) != 0) { unlink(t); return -1; }
    return 0;
}
static void paquetNeuf(void) {
    static const char *const remplaces[] = { "nouveau.elf", "java17.elf", "java17m.elf", "java21.elf", "java21m.elf", "java25.elf", "java25m.elf" };
    static char neuf[1024], vieux[1024];
    char de[256], vers[256], *l;
    int fd, i, rates = 0;
    ssize_t n;
    if((fd = open("/app0/paquet.txt", O_RDONLY)) < 0) return;
    n = read(fd, neuf, sizeof(neuf) - 1); close(fd);
    if(n <= 0) return;
    if((fd = open(ATELIER "/paquet.txt", O_RDONLY)) >= 0) { read(fd, vieux, sizeof(vieux) - 1); close(fd); }
    if(strcmp(neuf, vieux) == 0) return;
    /* Une mise à jour au moins aussi récente que ce paquet reste en place ; un paquet plus récent l'emporte. */
    {
        char v[32];
        majLireTexte(ATELIER "/maj_version", v, sizeof(v));
        if(v[0] && majComparer(VERSION_LANCEUR, v) <= 0) {
            if((fd = open(ATELIER "/paquet.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666)) >= 0) { write(fd, neuf, n); close(fd); }
            dire("nouveau paquet, mise a jour %s gardee\n", v);
            return;
        }
        if(v[0]) unlink(ATELIER "/maj_version");
        majOublier(ATELIER);
    }
    debugRegler(ATELIER, 0);            /* elle va avec les jars d'avant */
    mkdir(ATELIER, 0777); mkdir(ATELIER "/launcher", 0777); mkdir(ATELIER "/launcher/ps4", 0777);
    for(i = 0; i < (int)(sizeof(remplaces) / sizeof(*remplaces)); i++) {
        snprintf(de, sizeof(de), ATELIER "/%s", remplaces[i]); snprintf(vers, sizeof(vers), "%s.avant", de);
        if(access(de, F_OK) == 0 && rename(de, vers) != 0) rates++;
    }
    snprintf(vieux, sizeof(vieux), "%s", neuf);
    for(l = strtok(vieux, "\n"), l = l ? strtok(NULL, "\n") : NULL; l != NULL; l = strtok(NULL, "\n")) {
        snprintf(de, sizeof(de), "/app0/lanceur/%s", l); snprintf(vers, sizeof(vers), ATELIER "/launcher/ps4/%s", l);
        if(copierVers(de, vers) != 0) { dire("paquet : %s non copie\n", l); rates++; }
    }
    if(rates == 0 && (fd = open(ATELIER "/paquet.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666)) >= 0) { write(fd, neuf, n); close(fd); }
    dire("nouveau paquet, %d fichier(s) en echec\n", rates);
}

void chargerNouveau(void *start_args, void *at_exit) {
    /* un moteur demandé (suite.txt) n'est pas un démarrage : la mise à jour attendra le suivant */
    __asm__ volatile("" :: "r"(debug_lien));
    int essai = access(SUITE, F_OK) != 0 && !debugActif(ATELIER) ? majBasculer(ATELIER, VERSION_LANCEUR) : 0;
    paquetNeuf();
    if(debugActif(ATELIER)) {           /* la mise à jour en attente se fera au retour à la version normale */
        if(access(TEMOIN, F_OK) != 0) chargerFichier(DEBUG_ELF, NULL, at_exit);
        dire("version Debug en echec, retour a la version normale\n");
        debugRegler(ATELIER, 0); unlink(TEMOIN);
    }
    if(stat(TEMOIN, &(struct stat){0}) == 0) { dire("version precedente en echec, ignoree\n"); return; }
    chargerFichier(NOUVEAU, NULL, at_exit);
    if(essai) {         /* la nouvelle version n'a pas pu être chargée : on reprend l'ancienne tout de suite */
        majRetour(ATELIER);
        chargerFichier(NOUVEAU, NULL, at_exit);
    }
}

/* options : fichier d'options de Java à lancer aussitôt, ou NULL */
static void chargerFichier(const char *nom, const char *options, void *at_exit) {
    struct stat st;
    Elf64_Ehdr *eh;
    Elf64_Phdr *ph;
    Tables self, t;
    char *file, *base;
    size_t span = 0, code = 0, tls = 0, got = 0, i;
    ssize_t k;
    int fd, missing = 0, j;

    if(stat(nom, &st) != 0 || (fd = open(nom, O_RDONLY)) < 0) { if(options != NULL) dire("%s absent\n", nom); return; }
    if((file = malloc(st.st_size + 1)) == NULL) { close(fd); return; }
    while(got < (size_t)st.st_size && (k = read(fd, file + got, st.st_size - got)) > 0) got += k;
    close(fd);
    eh = (Elf64_Ehdr *)file;
    if(got != (size_t)st.st_size || got < sizeof(*eh) || memcmp(eh->e_ident, "\177ELF\2", 5) != 0
            || eh->e_machine != EM_X86_64 || eh->e_phoff + eh->e_phnum * sizeof(*ph) > got) {
        dire("fichier incorrect\n"); free(file); return;
    }
    ph = (Elf64_Phdr *)(file + eh->e_phoff);
    for(j = 0; j < eh->e_phnum; j++) {
        if(ph[j].p_type == PT_LOAD) {
            size_t end = ph[j].p_vaddr + ph[j].p_memsz;
            if(ph[j].p_offset + ph[j].p_filesz > got || ph[j].p_filesz > ph[j].p_memsz) { dire("fichier tronque\n"); free(file); return; }
            if(end > span) span = end;
            if(!(ph[j].p_flags & PF_W) && end > code) code = end;
        } else if(ph[j].p_type == PT_TLS) {
            tls = (ph[j].p_memsz + ph[j].p_align - 1) & -ph[j].p_align;
            if(ph[j].p_filesz != 0 || tls > TLS_PLACE) { dire("variables par thread non prises en charge\n"); free(file); return; }
        }
    }
    span = (span + PAGE - 1) & -PAGE; code = (code + PAGE - 1) & -PAGE;
    base = mmap(NULL, span, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if(base == MAP_FAILED) { dire("memoire refusee\n"); free(file); return; }
    for(j = 0; j < eh->e_phnum; j++) if(ph[j].p_type == PT_LOAD) memcpy(base + ph[j].p_vaddr, file + ph[j].p_offset, ph[j].p_filesz);
    for(j = 0; j < eh->e_phnum && ph[j].p_type != PT_DYNAMIC; j++) ;
    if(j == eh->e_phnum) { dire("pas de table dynamique\n"); goto fail; }

    memset(&self, 0, sizeof(self));
    if(_DYNAMIC != NULL) lireTables(&self, __text_start, _DYNAMIC);
    lireTables(&t, base, (Elf64_Dyn *)(base + ph[j].p_vaddr));
    for(i = 0; i < t.nrela + t.nplt; i++) {
        Elf64_Rela *r = i < t.nrela ? &t.rela[i] : &t.plt[i - t.nrela];
        void **where = (void **)(base + r->r_offset);
        unsigned type = ELF64_R_TYPE(r->r_info);
        if(type == R_X86_64_RELATIVE) *where = base + r->r_addend;
        else if(type == R_X86_64_JUMP_SLOT || type == R_X86_64_GLOB_DAT || type == R_X86_64_64) {
            Elf64_Sym *s = &t.sym[ELF64_R_SYM(r->r_info)];
            char *p = s->st_shndx != SHN_UNDEF ? base + s->st_value : trouver(&self, t.str + s->st_name);
            if(p == NULL && ELF64_ST_BIND(s->st_info) != STB_WEAK) { dire("absente : %s\n", t.str + s->st_name); missing++; }
            *where = p != NULL && type == R_X86_64_64 ? p + r->r_addend : p;
        } else { dire("ajustement %u inconnu\n", type); missing++; }
    }
    if(missing) goto fail;
    if((j = sceKernelMprotect(base, code, PROT_READ | PROT_EXEC)) != 0) { dire("execution refusee 0x%x\n", j); goto fail; }
    if(options == NULL && (fd = open(TEMOIN, O_WRONLY | O_CREAT, 0666)) >= 0) close(fd);
    dire("%s chargee en %p, %zu fonctions\n", nom, (void *)base, t.nplt);
    {
        void (*entry)(void *, void *) = (void (*)(void *, void *))(base + eh->e_entry);
        /* argc = 2 : le programme chargé sait ainsi qu'il ne doit pas recharger */
        /* musl lit l'environnement et la suite après argv : des zéros */
        static struct { int argc, pad; const char *argv[40]; } args = { 2, 0, { "eboot.bin", "charge", NULL } };
        char *tp;
        if(options != NULL) { args.argc = 4; args.argv[2] = "java"; args.argv[3] = options; }
        free(file);
        __asm__ volatile("" :: "r"(tls_reserve));     /* garde la réserve */
        __asm__("movq %%fs:0, %0" : "=r"(tp));
        memset(tp - tls, 0, tls);       /* plus aucun appel à notre libc après ceci */
        entry(&args, at_exit);
    }
fail:
    munmap(base, span);
    free(file);
}
