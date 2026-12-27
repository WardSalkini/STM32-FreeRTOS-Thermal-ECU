#include "release_stats.h"
#include "Dwt.h"

ReleaseStats g_relAcq, g_relCtl;

void RelStats_Init(ReleaseStats *s, uint32_t period_ms)
{
    *s = (ReleaseStats){ .period_cycles = period_ms * (SystemCoreClock / 1000U),
                         .gap_min_us = 0xFFFFFFFFUL };
}

void RelStats_Record(ReleaseStats *s, uint32_t now, bool in_sequence)
{
    const uint32_t per_us = Dwt_CyclesPerUs();
    if (s->count == 0U) {
        s->expected_cyc = now;                       /* the first release defines the schedule */
    } else {
        s->expected_cyc += s->period_cycles;
        const int32_t dev = (int32_t)(now - s->expected_cyc) / (int32_t)per_us;
        const uint32_t gap = (uint32_t)(now - s->last_cyc) / per_us;
        if (dev > s->dev_late_max_us)   s->dev_late_max_us = dev;
        if (dev < s->dev_early_max_us)  s->dev_early_max_us = dev;
        if (gap < s->gap_min_us)        s->gap_min_us = gap;
        if (gap > s->gap_max_us)        s->gap_max_us = gap;
        if (in_sequence) {
            ++s->alarm_samples;
            if (dev > s->dev_late_max_alarm_us)  s->dev_late_max_alarm_us = dev;
            if (dev < s->dev_early_max_alarm_us) s->dev_early_max_alarm_us = dev;
            if (gap > s->gap_max_alarm_us)       s->gap_max_alarm_us = gap;
        }
    }
    s->count++;
    s->last_cyc = now;
}
