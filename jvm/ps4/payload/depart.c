/* Début du payload : BinLoader copie le fichier en mémoire et appelle son premier octet.
 * On charge alors l'image ELF qui suit (chargement repris de ps4/ssh/chargeur.c), ses
 * fonctions étant toutes dans libkernel. Aucune donnée modifiable ici, aucun décalage noyau.
 * Numéros d'appels système : 4 write, 73 munmap, 74 mprotect, 477 mmap, 591 dlsym, 594 load_prx. */
#include <elf.h>
#include <stddef.h>
#include <stdint.h>

#ifndef ESSAI_PC
__asm__(".section .text.start,\"ax\"\n"
        ".globl _start\n_start:\n"
        "  push %rbp\n  mov %rsp, %rbp\n  and $-16, %rsp\n  cld\n  call charger\n  mov %rbp, %rsp\n  pop %rbp\n  ret\n"
        ".previous\n");
#define INTERNE __attribute__((used)) static
#else
#define INTERNE
#endif

extern const unsigned char image_debut[], image_fin[];
#define PAGE 0x4000UL

#ifdef ESSAI_PC     /* essai sur PC : le programme d'essai fournit le « noyau » */
extern long (*essai_noyau)(long n, long a, long b, long c, long d, long e, long f);
#define noyau(n, a, b, c, d, e, f) essai_noyau(n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f))
#else
static long appel(long n, long a, long b, long c, long d, long e, long f) {
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e, r9 __asm__("r9") = f;
    long rax = n;
    unsigned char err;
    __asm__ volatile("syscall; setc %1" : "+a"(rax), "=q"(err), "+d"(c), "+r"(r10), "+r"(r8), "+r"(r9)
                     : "D"(a), "S"(b) : "rcx", "r11", "memory", "cc");
    return err ? -rax : rax;        /* négatif : -errno */
}
#define noyau(n, a, b, c, d, e, f) appel(n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f))
#endif

static void *chercher(int module, const char *nom) {
    void *p = 0;
    return noyau(591, module, nom, &p, 0, 0, 0) == 0 ? p : 0;
}

/* libkernel : identifiant 0x2001, sinon selon le processus l'un de ses trois noms */
static int libkernel(void) {
    static const char noms[3][20] = { "libkernel.sprx", "libkernel_web.sprx", "libkernel_sys.sprx" };
    int i, id = 0;
    if(chercher(0x2001, "getpid")) return 0x2001;
    for(i = 0; i < 3; i++) if(noyau(594, noms[i], 0, &id, 0, 0, 0) == 0 && chercher(id, "getpid")) return id;
    return -1;
}

static void dire(int lib, const char *quoi, const char *nom) {
    struct { int type, req, prio, msg, target, user, u1, u2, app, err, u3; unsigned char icon; char message[1024], uri[1024], unk[1024]; } r;
    int (*envoyer)(int, void *, size_t, int) = (int (*)(int, void *, size_t, int))chercher(lib, "sceKernelSendNotificationRequest");
    volatile char *z = (volatile char *)&r;
    size_t i, n = 0;
    if(!envoyer) return;
    for(i = 0; i < sizeof(r); i++) z[i] = 0;
    r.target = -1;
    while(*quoi && n < 900) r.message[n++] = *quoi++;
    while(nom && *nom && n < 1000) r.message[n++] = *nom++;
    envoyer(0, &r, sizeof(r), 0);
}

INTERNE int charger(void) {
    const unsigned char *f = image_debut;
    size_t taille = image_fin - image_debut, span = 0, i, nrela = 0, nplt = 0;
    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)f;
    const Elf64_Phdr *ph;
    const Elf64_Dyn *d = 0;
    const Elf64_Rela *rela = 0, *plt = 0;
    const Elf64_Sym *sym = 0;
    const char *str = 0;
    char *base;
    int j, k, lib = libkernel();

    if(lib < 0) return -1;
    if(taille < sizeof(*eh) || eh->e_ident[0] != 0x7f || eh->e_ident[1] != 'E' || eh->e_machine != EM_X86_64) { dire(lib, "payload SSH : image incorrecte", 0); return -2; }
    ph = (const Elf64_Phdr *)(f + eh->e_phoff);
    for(j = 0; j < eh->e_phnum; j++) if(ph[j].p_type == PT_LOAD) {
        size_t fin = ph[j].p_vaddr + ph[j].p_memsz;
        if(ph[j].p_offset + ph[j].p_filesz > taille) { dire(lib, "payload SSH : fichier incomplet", 0); return -2; }
        if(fin > span) span = fin;
    }
    span = (span + PAGE - 1) & -PAGE;
    base = (char *)noyau(477, 0, span, 3, 0x1002, -1, 0);        /* RW, PRIVATE|ANON */
    if((long)base <= 0) { dire(lib, "payload SSH : memoire refusee", 0); return -3; }
    for(j = 0; j < eh->e_phnum; j++) {
        if(ph[j].p_type == PT_LOAD) {
            volatile unsigned char *q = (volatile unsigned char *)base + ph[j].p_vaddr;
            for(i = 0; i < ph[j].p_filesz; i++) q[i] = f[ph[j].p_offset + i];       /* le reste est déjà à zéro */
        } else if(ph[j].p_type == PT_DYNAMIC) d = (const Elf64_Dyn *)(base + ph[j].p_vaddr);
    }
    for(; d && d->d_tag != DT_NULL; d++) {
        if(d->d_tag == DT_RELA) rela = (const Elf64_Rela *)(base + d->d_un.d_ptr);
        else if(d->d_tag == DT_RELASZ) nrela = d->d_un.d_val / sizeof(Elf64_Rela);
        else if(d->d_tag == DT_JMPREL) plt = (const Elf64_Rela *)(base + d->d_un.d_ptr);
        else if(d->d_tag == DT_PLTRELSZ) nplt = d->d_un.d_val / sizeof(Elf64_Rela);
        else if(d->d_tag == DT_SYMTAB) sym = (const Elf64_Sym *)(base + d->d_un.d_ptr);
        else if(d->d_tag == DT_STRTAB) str = base + d->d_un.d_ptr;
    }
    for(i = 0; i < nrela + nplt; i++) {
        const Elf64_Rela *r = i < nrela ? &rela[i] : &plt[i - nrela];
        void **ou = (void **)(base + r->r_offset);
        unsigned type = ELF64_R_TYPE(r->r_info);
        if(type == R_X86_64_RELATIVE) *ou = base + r->r_addend;
        else if(type == R_X86_64_JUMP_SLOT || type == R_X86_64_GLOB_DAT || type == R_X86_64_64) {
            const Elf64_Sym *s = &sym[ELF64_R_SYM(r->r_info)];
            char *p = s->st_shndx != SHN_UNDEF ? base + s->st_value : (char *)chercher(lib, str + s->st_name);
            if(!p && ELF64_ST_BIND(s->st_info) != STB_WEAK) { dire(lib, "payload SSH : fonction absente ", str + s->st_name); goto echec; }
            *ou = p && type == R_X86_64_64 ? p + r->r_addend : p;
        } else { dire(lib, "payload SSH : ajustement inconnu", 0); goto echec; }
    }
    for(j = 0; j < eh->e_phnum; j++) if(ph[j].p_type == PT_LOAD && (ph[j].p_flags & PF_X)) {
        size_t debut = ph[j].p_vaddr & -PAGE, fin = (ph[j].p_vaddr + ph[j].p_memsz + PAGE - 1) & -PAGE;
        if(noyau(74, base + debut, fin - debut, 5, 0, 0, 0) != 0) { dire(lib, "payload SSH : execution refusee", 0); goto echec; }
    }
    k = ((int (*)(void))(base + eh->e_entry))();
    return k;       /* l'image reste en place : le serveur y tourne */
echec:
    noyau(73, base, span, 0, 0, 0, 0);
    return -4;
}
