#ifndef TH_TYPES_H
#define TH_TYPES_H
/* Pure types shared by the host-testable components. No RTOS, no HAL. */
#include <stdbool.h>
#include <stdint.h>

/* All temperatures are fixed-point tenths of a degree C (261 == 26.1 C).
 * Cortex-M3 has no FPU: integers keep the per-cycle cost and the stack small
 * and avoid linking printf/scanf float support. */
typedef int32_t deci_t;

#define TH_CHANNELS        4U
#define TH_SIM_CHANNELS    3U
#define TH_NO_CHANNEL      0xFFU

#define TH_TEMP_MIN_DECI   0      /* accepted configuration range: 0.0 .. 150.0 C */
#define TH_TEMP_MAX_DECI   1500

/* Sample validity rules (one place to change them):
 *  - a new reading must be inside TH_TEMP_MIN_DECI .. TH_TEMP_MAX_DECI (0..150 C)
 *  - it must not differ from the last VALID reading by more than 70 C
 *  - if that jump rule rejects TH_RESYNC_AFTER readings in a row, the new level
 *    is accepted. 0 = never (default): a channel that jumped by more than 70 C stays
 *    INV until a value within 70 C of the last valid one arrives again. */
#define TH_MAX_STEP_DECI   700
#define TH_RESYNC_AFTER    0U

typedef struct {
    deci_t   temp[TH_CHANNELS];
    bool     valid[TH_CHANNELS];
    uint32_t timestamp_ms;
    uint8_t  max_channel;     /* TH_NO_CHANNEL when no channel is valid */
    deci_t   max_temp;
    uint32_t sequence;        /* +1 per published snapshot */
} TempSnapshot;

typedef struct {
    deci_t low;               /* cooling-enable threshold, demand 0 %   */
    deci_t high;              /* demand reaches 100 %                   */
    deci_t sim_target[TH_SIM_CHANNELS];
} ThermalConfig;

#endif