#include "temp_filter.h"
#include <stddef.h>

/* Exponential moving average: y += (x - y) / TEMP_FILTER_DIV, kept with 8
 * fractional bits so small steps are not lost. With DIV = 16 and a 10 ms
 * sample period the output reaches ~48 % of a step after 100 ms, ~73 % after
 * 200 ms and ~96 % after 500 ms: a visible, gradual ramp on the 100 ms
 * telemetry. Increase DIV for a slower ramp. The first sample seeds the
 * filter, so there is no start-up ramp from 0. */
#ifndef TEMP_FILTER_DIV
#define TEMP_FILTER_DIV 16
#endif
#define FILTER_SCALE 256
struct TempFilter {
    int32_t  acc;            /* filtered value * FILTER_SCALE */
    bool     primed;
    deci_t   last_valid;     /* last raw sample that passed validation */
    bool     have_valid;
    uint8_t  rejected_in_row;
};

static TempFilter pool[TH_CHANNELS];     /* static: no heap, no fragmentation */

TempFilter *TempFilter_Create(uint8_t channel)
{
    if (channel >= TH_CHANNELS) {
        return NULL;
    }
    TempFilter_Reset(&pool[channel]);
    return &pool[channel];
}

void TempFilter_Reset(TempFilter *self)
{
    self->acc = 0;
    self->primed = false;
    self->last_valid = 0;
    self->have_valid = false;
    self->rejected_in_row = 0;
}

static bool sample_is_valid(TempFilter *self, deci_t raw)
{
    if (raw < TH_TEMP_MIN_DECI || raw > TH_TEMP_MAX_DECI) {
        return false;                                   /* outside 0..150 C */
    }
    if (!self->have_valid) {
        return true;                                    /* nothing to compare with */
    }
    const deci_t step = raw > self->last_valid ? raw - self->last_valid : self->last_valid - raw;
    if (step <= TH_MAX_STEP_DECI) {
        return true;
    }
    /* Jump larger than 70 C: reject. Optionally give up after TH_RESYNC_AFTER in a row. */
#if TH_RESYNC_AFTER == 0
    return false;
#else
    return (unsigned)self->rejected_in_row + 1U >= TH_RESYNC_AFTER;
#endif
}

static deci_t filtered_output(const TempFilter *self)
{
    if (!self->primed) {
        return 0;
    }
    return (self->acc + (self->acc >= 0 ? FILTER_SCALE / 2 : -FILTER_SCALE / 2)) / FILTER_SCALE;
}

FilterResult TempFilter_Update(TempFilter *self, deci_t raw, bool raw_available)
{
    FilterResult r;
    r.valid = raw_available && sample_is_valid(self, raw);

    if (!r.valid) {
        /* An invalid sample never enters the filter. Its state and the last
         * valid sample stay exactly as they were; the caller shows the raw
         * value (with INV) and the output below is the last filtered value. */
        if (self->rejected_in_row < 255U) {
            ++self->rejected_in_row;
        }
        r.value = filtered_output(self);
        return r;
    }

    self->last_valid = raw;
    self->have_valid = true;
    self->rejected_in_row = 0;

    const int32_t x = raw * FILTER_SCALE;
    if (!self->primed) {
        self->acc = x;
        self->primed = true;
    } else {
        self->acc += (x - self->acc) / TEMP_FILTER_DIV;
    }
    r.value = filtered_output(self);
    return r;
}

bool TempFilter_LastValid(const TempFilter *self, deci_t *out)
{
    if (self->have_valid) {
        *out = self->last_valid;
    }
    return self->have_valid;
}