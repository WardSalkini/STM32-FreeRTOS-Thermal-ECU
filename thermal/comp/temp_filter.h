#ifndef TEMP_FILTER_H
#define TEMP_FILTER_H
#include "th_types.h"
/* Opaque per-channel filter + validity checker. The struct body lives only in
 * temp_filter.c, so no other file can touch the history. Each channel owns one
 * instance.
 *
 * Design choices requested for this project:
 *  - an INVALID sample is NOT passed to the filter: the filter state is left
 *    untouched, and the caller displays the raw invalid value with "INV";
 *  - the last VALID raw sample is stored (TempFilter_LastValid); the next valid
 *    sample is filtered on top of the state the filter had before the invalid
 *    one(s), so the output continues smoothly. */
typedef struct TempFilter TempFilter;

typedef struct {
    deci_t value;    /* filtered output (for an invalid sample: the last filtered value) */
    bool   valid;    /* did the raw sample pass the validity rules? */
} FilterResult;

/* Static instance for a channel (0..TH_CHANNELS-1), freshly reset; NULL if out of range. */
TempFilter  *TempFilter_Create(uint8_t channel);
void         TempFilter_Reset(TempFilter *self);

/* raw_available == false means the hardware gave no sample (e.g. ADC timeout):
 * the sample is then invalid and the filter is not touched. */
FilterResult TempFilter_Update(TempFilter *self, deci_t raw, bool raw_available);

/* Last raw sample that passed validation; returns false if there was none yet. */
bool         TempFilter_LastValid(const TempFilter *self, deci_t *out);
#endif