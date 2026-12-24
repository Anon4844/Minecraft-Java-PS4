#pragma once
#include <pthread.h>
#ifdef __cplusplus
extern "C" {
#endif
int pthread_getthreadid_np(void);
int pthread_main_np(void);
int pthread_setprio(pthread_t t, int prio);
int pthread_getprio(pthread_t t);
#ifdef __cplusplus
}
#endif
