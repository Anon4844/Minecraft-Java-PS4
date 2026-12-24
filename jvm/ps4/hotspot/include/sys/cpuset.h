#pragma once
/* Un jeu dispose de 6 coeurs. */
typedef struct { long bits[2]; } cpuset_t;
#define CPU_LEVEL_WHICH 3
#define CPU_WHICH_PID 2
static inline int cpuset_getaffinity(int, int, long, size_t, cpuset_t *m) { m->bits[0] = 0x3f; m->bits[1] = 0; return 0; }
