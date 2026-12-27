/* Optional load injector for QA3/QA1 ("injected stress workloads"). Build with
 * -DTHERMAL_STRESS_TASK=1. Burns g_stressPct % of every 10 ms at the lowest
 * priority; change g_stressPct from the debugger while running. */
#include "tasks.h"
#include "thermal_cfg.h"
#include "Dwt.h"

volatile uint8_t g_stressPct = THERMAL_STRESS_PCT;

void StressTask(void *arg)
{
    (void)arg;
    TickType_t lastWake = xTaskGetTickCount();
    for (;;) {
        (void)xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(10U));
        if (g_stressPct != 0U) {
            Dwt_DelayUs((uint32_t)g_stressPct * 100U);   /* wall-clock burn; preemptible */
        }
    }
}
