#ifndef TICK_MATH_H
#define TICK_MATH_H
#include <stdbool.h>
#include <stdint.h>
/* Tick-wrap-safe time arithmetic for a 32-bit unsigned tick counter.
 * Never compare absolute deadlines (now >= start + dur): the sum can wrap.
 * Compare the unsigned difference instead; valid while dur < 2^31. */
static inline uint32_t Tick_Elapsed(uint32_t now, uint32_t start)
{
    return (uint32_t)(now - start);
}
static inline bool Tick_Reached(uint32_t now, uint32_t start, uint32_t dur)
{
    return Tick_Elapsed(now, start) >= dur;
}
#endif
