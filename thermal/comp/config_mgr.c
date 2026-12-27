#include "config_mgr.h"
#include "th_port.h"

static ThermalConfig active;

static const ThermalConfig defaults = {
    .low = CFG_DEFAULT_LOW, .high = CFG_DEFAULT_HIGH,
    .sim_target = { 350, 400, 450 },
};

void Config_Init(void)
{
    TH_ENTER_CRITICAL();
    active = defaults;
    TH_EXIT_CRITICAL();
}

void Config_Get(ThermalConfig *out)
{
    TH_ENTER_CRITICAL();
    *out = active;
    TH_EXIT_CRITICAL();
}

static bool in_range(deci_t v)
{
    return v >= TH_TEMP_MIN_DECI && v <= TH_TEMP_MAX_DECI;
}

/* Build a candidate, validate it as a whole, then commit it as a whole. */
static CfgStatus commit(const ThermalConfig *candidate)
{
    if (!in_range(candidate->low) || !in_range(candidate->high)) {
        return CFG_ERR_RANGE;
    }
    if (candidate->low >= candidate->high) {
        return CFG_ERR_ORDER;
    }
    /* sim_target[] is deliberately NOT range checked: out-of-range simulated
     * inputs are accepted so the INV handling can be tested. */
    TH_ENTER_CRITICAL();
    active = *candidate;
    TH_EXIT_CRITICAL();
    return CFG_OK;
}

CfgStatus Config_SetLow(deci_t value)
{
    ThermalConfig c; Config_Get(&c);
    c.low = value;
    return commit(&c);
}

CfgStatus Config_SetHigh(deci_t value)
{
    ThermalConfig c; Config_Get(&c);
    c.high = value;
    return commit(&c);
}

CfgStatus Config_SetSimChannel(uint8_t channel, deci_t value)
{
    if (channel < 1U || channel > TH_SIM_CHANNELS) {
        return CFG_ERR_CHANNEL;
    }
    ThermalConfig c; Config_Get(&c);
    c.sim_target[channel - 1U] = value;
    return commit(&c);
}