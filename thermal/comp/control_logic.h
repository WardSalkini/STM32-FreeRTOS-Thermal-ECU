#ifndef CONTROL_LOGIC_H
#define CONTROL_LOGIC_H
#include "th_types.h"

typedef struct {
    uint8_t demand_pct;       /* 0..100, linear from LOW (0 %) to HIGH (100 %) */
    bool    relay_on;         /* T >= LOW, nothing else (no hysteresis)        */
    bool    failsafe;         /* no valid sensor or stale data                 */
} ControlOutput;

uint8_t       ControlLogic_Demand(deci_t t, deci_t low, deci_t high);
ControlOutput ControlLogic_Step(const TempSnapshot *snap, bool data_fresh, const ThermalConfig *cfg);
#endif
