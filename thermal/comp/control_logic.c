#include "control_logic.h"

uint8_t ControlLogic_Demand(deci_t t, deci_t low, deci_t high)
{
    if (t <= low)  return 0;
    if (t >= high) return 100;
    return (uint8_t)(((int64_t)(t - low) * 100) / (high - low));
}

ControlOutput ControlLogic_Step(const TempSnapshot *snap, bool data_fresh, const ThermalConfig *cfg)
{
    ControlOutput out;
    if (!data_fresh || snap->max_channel == TH_NO_CHANNEL) {
        /* Policy: when the temperature cannot be seen, cool at 100 %. */
        out.demand_pct = 100;
        out.relay_on = true;
        out.failsafe = true;
        return out;
    }
    const deci_t t = snap->max_temp;          /* highest VALID channel */
    out.relay_on = (t >= cfg->low);           /* at or above the cooling-enable threshold */
    out.demand_pct = ControlLogic_Demand(t, cfg->low, cfg->high);
    out.failsafe = false;
    return out;
}
