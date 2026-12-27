#ifndef DWT_H
#define DWT_H
#include <stdint.h>
#include "stm32f1xx.h"

/* Free-running CPU cycle counter (DWT->CYCCNT) used for timing evidence and
 * short busy delays. 32-bit: wraps every ~59.6 s at 72 MHz, so always use
 * differences (uint32_t)(now - start). */
static inline void Dwt_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}
static inline uint32_t Dwt_Now(void) { return DWT->CYCCNT; }
static inline uint32_t Dwt_CyclesPerUs(void) { return SystemCoreClock / 1000000UL; }
static inline void Dwt_DelayUs(uint32_t us)
{
    const uint32_t start = DWT->CYCCNT;
    const uint32_t cycles = us * (SystemCoreClock / 1000000UL);
    while ((uint32_t)(DWT->CYCCNT - start) < cycles) { }
}
#endif
