/* Task 1 - Acquisition, every 10 ms (L1-FR1, L1-FR2).
 * Owns: ADC read, the three software models, the four filter instances.
 * Produces: one coherent TempSnapshot per cycle. */
#include "tasks.h"
#include "shared.h"
#include "thermal_cfg.h"
#include "temp_filter.h"
#include "sim_model.h"
#include "config_mgr.h"
#include "snapshot_store.h"
#include "release_stats.h"
#include "board.h"
#include "Adc.h"
#include "Dwt.h"
#include "Gpio.h"

void AcquisitionTask(void *arg)
{
    (void)arg;
    TempFilter *filter[TH_CHANNELS];
    SimModel *model[TH_SIM_CHANNELS];
    ThermalConfig cfg;
    uint32_t sequence = 0;
    bool prevValid[TH_CHANNELS] = { true, true, true, true };
    deci_t lastTarget[TH_SIM_CHANNELS];

    Config_Get(&cfg);
    for (uint8_t i = 0; i < TH_CHANNELS; ++i) {
        filter[i] = TempFilter_Create(i);        /* one private instance per channel */
    }
    for (uint8_t i = 0; i < TH_SIM_CHANNELS; ++i) {
        model[i] = SimModel_Create(i);
        SimModel_Reset(model[i], cfg.sim_target[i]);
        lastTarget[i] = cfg.sim_target[i];
    }
    RelStats_Init(&g_relAcq, ACQ_PERIOD_MS);

    TickType_t lastWake = 0;       /* common epoch with the control task */
    for (;;) {
        /* pdFALSE: the release time had already passed -> deadline missed. */
        const BaseType_t waited = xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(ACQ_PERIOD_MS));
        const uint32_t cyc = Dwt_Now();
        RelStats_Record(&g_relAcq, cyc, g_alarmSequenceActive);
        if (waited == pdFALSE && g_relAcq.count > 1U) ++g_faults.missed_acq;
        Gpio_TogglePin(PANDA_TP_ACQ_PORT, PANDA_TP_ACQ_PIN);

        Config_Get(&cfg);
        TempSnapshot snap;

        /* CH0: the real ADC. An ADC timeout means "no sample". */
        uint16_t raw = 0;
        const bool adcOk = (Adc1_ReadCh0(&raw) == ADC_OK);
        FilterResult r = TempFilter_Update(filter[0], adcOk ? SENSOR_ADC_TO_DECI(raw) : 0, adcOk);
        /* Valid: the filtered value. Invalid: the raw value itself, flagged
         * INV; the filter never saw it (see temp_filter.h). An ADC timeout has
         * no raw value, so the last filtered value is shown. */
        snap.temp[0] = (r.valid || !adcOk) ? r.value : SENSOR_ADC_TO_DECI(raw);
        snap.valid[0] = r.valid;
        if (prevValid[0] && !r.valid) ++g_faults.sensor_invalid;   /* count events, not samples */
        prevValid[0] = r.valid;

        /* CH1..CH3: deterministic models, each fed by its own target and
         * checked by the same validity rules as the real channel. */
        for (uint8_t i = 0; i < TH_SIM_CHANNELS; ++i) {
            /* SET_SIM_CH applies as an immediate step of the simulated input. */
            if (cfg.sim_target[i] != lastTarget[i]) {
                lastTarget[i] = cfg.sim_target[i];
                SimModel_Reset(model[i], lastTarget[i]);
            }
            const deci_t sample = SimModel_Step(model[i], cfg.sim_target[i]);
            r = TempFilter_Update(filter[i + 1U], sample, true);
            snap.temp[i + 1U] = r.valid ? r.value : sample;
            snap.valid[i + 1U] = r.valid;
            if (prevValid[i + 1U] && !r.valid) ++g_faults.sensor_invalid;
            prevValid[i + 1U] = r.valid;
        }

        /* Maximum over VALID channels only. */
        snap.max_channel = TH_NO_CHANNEL;
        snap.max_temp = 0;
        for (uint8_t i = 0; i < TH_CHANNELS; ++i) {
            if (snap.valid[i] && (snap.max_channel == TH_NO_CHANNEL || snap.temp[i] > snap.max_temp)) {
                snap.max_channel = i;
                snap.max_temp = snap.temp[i];
            }
        }
        snap.timestamp_ms = (uint32_t)(xTaskGetTickCount() * (1000UL / configTICK_RATE_HZ));
        snap.sequence = ++sequence;
        Snapshot_Publish(&snap);
    }
}