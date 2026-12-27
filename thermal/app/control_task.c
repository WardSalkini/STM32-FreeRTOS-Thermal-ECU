/* Task 2 - Control, every 50 ms (L1-FR3). Decides; never touches a pin. */
#include "tasks.h"
#include "shared.h"
#include "thermal_cfg.h"
#include "control_logic.h"
#include "config_mgr.h"
#include "snapshot_store.h"
#include "release_stats.h"
#include "board.h"
#include "Dwt.h"
#include "Gpio.h"

void ControlTask(void *arg)
{
    (void)arg;
    RelStats_Init(&g_relCtl, CTL_PERIOD_MS);

    uint32_t lastSeq = 0;
    uint32_t reqSeq = 0;
#if ALARM_IMPL_BLOCKING
    bool blockingDone = false;
#endif
    TickType_t lastWake = 0;
    for (;;) {
        const BaseType_t waited = xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(CTL_PERIOD_MS));
        const uint32_t cyc = Dwt_Now();
        RelStats_Record(&g_relCtl, cyc, g_alarmSequenceActive);
        if (waited == pdFALSE && g_relCtl.count > 1U) ++g_faults.missed_ctl;
        Gpio_TogglePin(PANDA_TP_CTL_PORT, PANDA_TP_CTL_PIN);

        TempSnapshot snap;
        ThermalConfig cfg;
        const bool have = Snapshot_Read(&snap);
        const bool fresh = have && snap.sequence != lastSeq;   /* acquisition still alive? */
        if (have) lastSeq = snap.sequence;
        if (!fresh) ++g_faults.stale_data;
        Config_Get(&cfg);

        const ControlOutput out = ControlLogic_Step(&snap, fresh, &cfg);

        const ControlStatus status = { out.demand_pct, out.relay_on, out.failsafe };
        Status_PublishControl(&status);
        const ActuatorRequest req = { out.demand_pct, out.relay_on, out.failsafe, ++reqSeq };
        Actuator_PostRequest(&req);

#if ALARM_IMPL_BLOCKING
        /* "BEFORE": the alarm sequence runs inside this periodic task and
         * stalls every control release for its whole duration. */
        SafetyStatus safety;
        Status_ReadSafety(&safety);
        if (!safety.fault_latched) {
            blockingDone = false;                 /* re-arm after RESET_FAULT */
        } else if (!blockingDone) {
            blockingDone = true;
            AlarmBlocking_Run();
        }
#endif
    }
}
