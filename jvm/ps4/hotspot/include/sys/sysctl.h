#pragma once
#include <stddef.h>
#define CTL_KERN 1
#define CTL_VM 2
#define CTL_HW 6
#define HW_MACHINE 1
#define HW_MODEL 2
#define HW_NCPU 3
#define HW_PHYSMEM 5
#define HW_PAGESIZE 7
#define HW_REALMEM 12
#define KERN_BOOTTIME 21
/* Réponses de la couche PS4 (ps4/hotspot/systeme.c), sans appel au noyau. */
#ifdef __cplusplus
extern "C" {
#endif
int ps4_sysctl(const int *name, unsigned n, void *old, size_t *oldlen, const void *nw, size_t nwlen);
int ps4_sysctlbyname(const char *name, void *old, size_t *oldlen, const void *nw, size_t nwlen);
int ps4_sysctlnametomib(const char *name, int *mib, size_t *n);
#ifdef __cplusplus
}
#endif
#define sysctl ps4_sysctl
#define sysctlbyname ps4_sysctlbyname
#define sysctlnametomib ps4_sysctlnametomib
#define KERN_PROC 14
#define KERN_PROC_PATHNAME 12
struct xswdev { unsigned xsw_version; int xsw_nblks, xsw_used; };
#define XSWDEV_VERSION 1
