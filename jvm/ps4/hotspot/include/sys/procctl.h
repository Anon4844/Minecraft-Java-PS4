#pragma once
/* Pas de pages de garde ajoutées par le noyau : répondre « désactivé ». */
#define P_PID 0
#define PROC_STACKGAP_STATUS 18
#define PROC_STACKGAP_DISABLE 2
static inline int procctl(int, int, int, int *status) { *status = PROC_STACKGAP_DISABLE; return 0; }
