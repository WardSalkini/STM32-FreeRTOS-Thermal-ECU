#ifndef CPU_HOOKS_H
#define CPU_HOOKS_H
/* Included from FreeRTOSConfig.h. Accumulates the CPU cycles spent inside the
 * idle task via the kernel's context-switch trace hooks, so CPU load =
 * 100 % - idle share. (Run-time-stats counters would overflow after 59 s.) */
#include <stdint.h>
extern void * volatile g_idleTcb;
extern volatile uint32_t g_idleCycles, g_idleStart;
#define traceTASK_SWITCHED_IN()                                              \
    do { if ((void *)pxCurrentTCB == g_idleTcb) { g_idleStart = DWT->CYCCNT; } } while (0)
#define traceTASK_SWITCHED_OUT()                                             \
    do { if ((void *)pxCurrentTCB == g_idleTcb) {                            \
             g_idleCycles += (uint32_t)(DWT->CYCCNT - g_idleStart); } } while (0)
#endif
