/* Partie de sys/sysctl.h (FreeBSD) utilisée par net_util_md.c. */
#ifndef PS4_SYSCTL_H
#define PS4_SYSCTL_H
#include <stddef.h>
#define CTL_KERN 1
#define KERN_IPC 35
#define KIPC_MAXSOCKBUF 1
int sysctl(const int *name, unsigned int namelen, void *oldp, size_t *oldlenp,
           const void *newp, size_t newlen);
#endif
