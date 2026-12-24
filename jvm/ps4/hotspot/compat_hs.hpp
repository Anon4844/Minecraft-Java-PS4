/* Ce que HotSpot BSD attend du système, adapté à la PS4. Inclus avant chaque
 * fichier. Les constantes du noyau viennent de ps4/compat.h. */
#ifndef COMPAT_HS_HPP
#define COMPAT_HS_HPP
#ifndef __ASSEMBLER__
/* Pour le noyau ce sont des pointeurs ; ceux de musl font 4 octets et leur voisin en
 * mémoire serait écrasé. À définir avant tout autre en-tête. */
typedef void *pthread_condattr_t, *pthread_mutexattr_t;
#define __DEFINED_pthread_condattr_t
#define __DEFINED_pthread_mutexattr_t
#include "../compat.h"
#include <stdint.h>
#include <elf.h>

/* siginfo : la macro de l'en-tête OpenOrbis vise un champ qui n'existe pas. */
#undef sa_sigaction
#define sa_sigaction __sa_handler.__sa_sigaction
#undef NSIG
#define NSIG 32
#undef siglongjmp
#define siglongjmp(e, v) longjmp(e, v)
/* Adresse fautive : seul le contexte la donne partout (l'émulateur met rip dans
 * si_addr). Elle vaut 0 pour une adresse impossible (SIGBUS) : prendre alors si_addr. */
#define ADRESSE_FAUTE(uc, info) ((uc)->uc_mcontext.mc_addr != 0 || (info)->si_signo != SIGBUS ? (void *)(uc)->uc_mcontext.mc_addr : (info)->si_addr)
#define si_band _reason._poll._band
#define si_trapno _reason._fault._trapno

/* Contexte d'un thread interrompu : celui du noyau, vérifié sur la console
 * (ps4/ssh/commandes.c, « contexte »), et non celui de musl. */
typedef struct {
    long mc_onstack, mc_rdi, mc_rsi, mc_rdx, mc_rcx, mc_r8, mc_r9, mc_rax, mc_rbx, mc_rbp;
    long mc_r10, mc_r11, mc_r12, mc_r13, mc_r14, mc_r15;
    uint32_t mc_trapno; uint16_t mc_fs, mc_gs;
    long mc_addr;
    uint32_t mc_flags; uint16_t mc_es, mc_ds;
    long mc_err, mc_rip, mc_cs, mc_rflags, mc_rsp, mc_ss;
} ps4_mcontext_t;
typedef struct { char uc_sigmask[64]; ps4_mcontext_t uc_mcontext; } ps4_ucontext_t;
_Static_assert(offsetof(ps4_ucontext_t, uc_mcontext.mc_rip) == 64 + 160 && offsetof(ps4_ucontext_t, uc_mcontext.mc_rsp) == 64 + 184
               && offsetof(ps4_ucontext_t, uc_mcontext.mc_addr) == 64 + 136, "contexte");
#include <ucontext.h>
#define ucontext_t ps4_ucontext_t

#include <dlfcn.h>
#define __FreeBSD__ 9
#define __FreeBSD_version 900044
#define MAP_ALIGNED(n) 0
#define ELF_ST_TYPE(i) ((i) & 0xf)
#undef PAGE_SIZE
#ifdef __cplusplus
extern "C" {
#endif
extern const char *const sys_signame[];
int ps4_dladdr(const void *addr, Dl_info *info);
static inline int getpagesizes(size_t *p, int n) { if(n > 0) p[0] = 16384; return 1; }
int ps4_cle_creer(pthread_key_t *k, void (*fin)(void *));
void *ps4_cle_lire(pthread_key_t k);
int ps4_cle_ecrire(pthread_key_t k, const void *v);
int ps4_sem_trywait(void **sem);
int ps4_sem_timedwait(void **sem, const struct timespec *abs);
int ps4_sem_destroy(void **sem);
#ifdef __cplusplus
}
#endif
#define dladdr ps4_dladdr
/* Thread courant : une variable par thread au lieu des clés du système, plus lentes, et
 * dont pthread_setspecific plante sur la console. HotSpot n'en crée qu'une. */
#define pthread_key_create ps4_cle_creer
#define pthread_key_delete(k) 0
#define pthread_getspecific ps4_cle_lire
#define pthread_setspecific ps4_cle_ecrire
#define sem_trywait(s) ps4_sem_trywait((void **)(s))
#define sem_timedwait(s, t) ps4_sem_timedwait((void **)(s), t)
#define sem_destroy(s) ps4_sem_destroy((void **)(s))
#endif
#endif
