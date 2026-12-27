#ifndef CPU_MONITOR_H
#define CPU_MONITOR_H
#include <stdint.h>
void    CpuMon_Init(void);     /* call from a running task */
void    CpuMon_Sample(void);   /* cheap; refreshes the value once per second */
uint8_t CpuMon_Percent(void);
#endif
