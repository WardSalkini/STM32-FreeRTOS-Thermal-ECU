/* The ORIGINAL blocking output sequence, kept only so the "before" release
 * gaps can be measured (build with -DALARM_IMPL_BLOCKING=ON). It is wrong on
 * purpose: it holds the calling task inside vTaskDelay for seconds. */
#include "tasks.h"
#include "thermal_cfg.h"
#include "outputs.h"
#include "shared.h"

#if ALARM_IMPL_BLOCKING
void AlarmBlocking_Run(void)
{
    g_alarmSequenceActive = true;
    for (unsigned i = 0; i < BLOCKING_SEQ_BEEPS; ++i) {
        Outputs_Buzzer(true);
        vTaskDelay(pdMS_TO_TICKS(ALARM_ON_MS));     /* blocks the caller */
        Outputs_Buzzer(false);
        vTaskDelay(pdMS_TO_TICKS(ALARM_OFF_MS));    /* blocks the caller */
    }
    g_alarmSequenceActive = false;
}
#else
void AlarmBlocking_Run(void) { }
#endif
