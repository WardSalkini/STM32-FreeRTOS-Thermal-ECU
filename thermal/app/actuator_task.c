/* Task 3 - Actuator / Safety, event driven, highest priority.
 * The only writer of relay, buzzer, fault LED and PWM (single owner).
 * Normal requests come from Control through a mailbox; urgent events come
 * from the GPIO ISR or the UART command task as notification bits. */
#include "tasks.h"
#include "shared.h"
#include "thermal_cfg.h"
#include "alarm_fsm.h"
#include "outputs.h"
#include "board.h"
#include "Exti.h"
#include "Dwt.h"

static void UrgentGpioIsr(void)
{
    g_urgentStampGpio = Dwt_Now();               /* t0 of the QA1 measurement */
    BaseType_t woken = pdFALSE;
    (void)xTaskNotifyFromISR(g_task[TID_ACTUATOR], EVT_URGENT_GPIO, eSetBits, &woken);
    portYIELD_FROM_ISR(woken);
}

static void RecordLatency(uint32_t events)
{
    /* Use the stamp of the source that fired (the older one if both). */
    uint32_t t0 = 0; bool have = false;
    if (events & EVT_URGENT_GPIO) { t0 = g_urgentStampGpio; have = true; }
    if (events & EVT_URGENT_UART) {
        if (!have || (int32_t)(g_urgentStampUart - t0) < 0) t0 = g_urgentStampUart;
        have = true;
    }
    if (!have) return;
    const uint32_t us = (uint32_t)(Dwt_Now() - t0) / Dwt_CyclesPerUs();
    g_diag.urgent_latency_us_last = us;
    if (us > g_diag.urgent_latency_us_max) g_diag.urgent_latency_us_max = us;
}

void ActuatorTask(void *arg)
{
    (void)arg;
    AlarmFsm alarm;
    AlarmFsm_Init(&alarm, pdMS_TO_TICKS(ALARM_ON_MS), pdMS_TO_TICKS(ALARM_OFF_MS), ALARM_MAX_BEEPS);
    ActuatorRequest req = { 0, false, false, 0 };
    SafetyStatus safety = { false, false, false, false, 0 };

    Exti_InitFalling(PANDA_URGENT_PORT, PANDA_URGENT_PIN, UrgentGpioIsr, IRQ_PRIO_URGENT_GPIO);

    for (;;) {
        /* Sleep until an event OR until the alarm pattern must change.
         * `events` is cleared first: on timeout the kernel leaves it untouched,
         * and stale bits would re-trigger the previous event. */
        uint32_t events = 0;
#if ALARM_IMPL_BLOCKING
        const TickType_t timeout = portMAX_DELAY;
#else
        const uint32_t next = AlarmFsm_TicksToNext(&alarm, xTaskGetTickCount());
        const TickType_t timeout = (next == ALARM_NEVER) ? portMAX_DELAY : (TickType_t)next;
#endif
        (void)xTaskNotifyWait(0, UINT32_MAX, &events, timeout);
        const TickType_t now = xTaskGetTickCount();

        /* 0. RESET_FAULT (only accepted by the command task while a fault is
         *    latched). Handled before urgent bits, so a fault that arrives
         *    together with a reset still wins. */
        if (events & EVT_RESET_FAULT) {
            AlarmFsm_Reset(&alarm);
            safety.fault_latched = false;
            Outputs_Buzzer(false);
            Outputs_FaultLed(false);
        }

        /* 1. Urgent first: drive the three outputs before anything else. */
        if (events & EVT_URGENT_MASK) {
            Outputs_Relay(true);
            /* true only on the normal -> fault transition; later events while
             * already in fault do not count again. */
            const bool first = AlarmFsm_Trigger(&alarm, now);
#if ALARM_IMPL_BLOCKING
            Outputs_Buzzer(true);                  /* beeping continues in the control task */
#else
            Outputs_Buzzer(AlarmFsm_Buzzer(&alarm));
#endif
            Outputs_FaultLed(true);
            RecordLatency(events);                 /* after the last commanded output */
            safety.fault_latched = true;
            if (first) ++g_faults.urgent_events;
        }

        /* 2. Normal request from Control (latest value only). */
        if (events & EVT_NEW_REQUEST) {
            Actuator_ReadRequest(&req);
        }

        /* 3. Apply policy. A latched fault always wins over a normal request. */
        safety.relay_on = safety.fault_latched ? true : req.relay_on;
        Outputs_Relay(safety.relay_on);
        Outputs_FaultLed(safety.fault_latched);
        /* In fault the cooling demand is 100 %. After RESET_FAULT it follows
         * the control request again (which is based on the highest valid channel). */
        const uint8_t demand = safety.fault_latched ? 100U : req.demand_pct;
        if (demand != safety.pwm_pct) {
            safety.pwm_pct = demand;
            Outputs_PwmPercent(demand);
        }

        /* 4. One bounded step of the non-blocking alarm pattern. */
#if !ALARM_IMPL_BLOCKING
        safety.buzzer_on = AlarmFsm_Step(&alarm, now);
        Outputs_Buzzer(safety.buzzer_on);
        g_alarmSequenceActive = AlarmFsm_SequenceActive(&alarm);
#else
        safety.buzzer_on = safety.fault_latched;
#endif
        safety.fault_led = safety.fault_latched;
        Status_PublishSafety(&safety);
    }
}