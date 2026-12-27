#ifndef RELEASE_STATS_H
#define RELEASE_STATS_H
#include <stdbool.h>
#include <stdint.h>
/* Release-timing evidence from the DWT cycle counter, in microseconds.
 *
 *  expected release n = first release + n * period      (the ideal schedule)
 *  deviation          = actual release - expected release (+ late, - early)
 *  gap                = time between two consecutive actual releases
 *
 * L1-QA2 uses the deviation (must stay within +-2 ms for the control task).
 * The *_alarm fields only collect samples taken while the alarm sequence is
 * running: that is the before/after comparison the lab asks for. */
typedef struct {
    uint32_t period_cycles;
    uint32_t expected_cyc;      /* wraps with CYCCNT; differences are signed */
    uint32_t last_cyc;
    uint32_t count;

    int32_t  dev_late_max_us;   /* worst lateness   (>= 0) */
    int32_t  dev_early_max_us;  /* worst earliness  (<= 0) */
    int32_t  dev_late_max_alarm_us;
    int32_t  dev_early_max_alarm_us;

    uint32_t gap_min_us, gap_max_us, gap_max_alarm_us;
    uint32_t alarm_samples;
} ReleaseStats;

void RelStats_Init(ReleaseStats *s, uint32_t period_ms);
void RelStats_Record(ReleaseStats *s, uint32_t now_cycles, bool in_sequence);
extern ReleaseStats g_relAcq, g_relCtl;
#endif
