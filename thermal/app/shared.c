#include "shared.h"
#include "thermal_cfg.h"
#include "th_port.h"
#include "queue.h"

FaultCounters g_faults;
TaskHandle_t  g_task[TID_COUNT];
volatile uint32_t g_urgentStampUart, g_urgentStampGpio, g_lastLfStamp;
volatile bool g_alarmSequenceActive;
volatile Diag g_diag;

static ControlStatus    ctlStatus;
static SafetyStatus     safetyStatus;
static ActuatorRequest  mailbox;

void Status_PublishControl(const ControlStatus *s) { TH_ENTER_CRITICAL(); ctlStatus = *s; TH_EXIT_CRITICAL(); }
void Status_ReadControl(ControlStatus *o)          { TH_ENTER_CRITICAL(); *o = ctlStatus; TH_EXIT_CRITICAL(); }
void Status_PublishSafety(const SafetyStatus *s)   { TH_ENTER_CRITICAL(); safetyStatus = *s; TH_EXIT_CRITICAL(); }
void Status_ReadSafety(SafetyStatus *o)            { TH_ENTER_CRITICAL(); *o = safetyStatus; TH_EXIT_CRITICAL(); }

SysMode Status_ComputeMode(const SafetyStatus *safety, const ControlStatus *ctl)
{
    if (safety->fault_latched) return MODE_FAULT;
    return ctl->failsafe ? MODE_DEGRADED : MODE_AUTO;
}

const char *Mode_Name(SysMode m)
{
    switch (m) {
    case MODE_FAULT:    return "FAULT";
    case MODE_DEGRADED: return "DEGRADED";
    default:            return "AUTO";
    }
}

const char *Mode_ShortName(SysMode m)
{
    return m == MODE_DEGRADED ? "DEGR" : Mode_Name(m);
}

/* Data goes through the mailbox (latest wins, nothing queues up); the
 * notification only wakes the Actuator task. */
void Actuator_PostRequest(const ActuatorRequest *req)
{
    TH_ENTER_CRITICAL();
    mailbox = *req;
    TH_EXIT_CRITICAL();
    (void)xTaskNotify(g_task[TID_ACTUATOR], EVT_NEW_REQUEST, eSetBits);
}

void Actuator_ReadRequest(ActuatorRequest *out)
{
    TH_ENTER_CRITICAL();
    *out = mailbox;
    TH_EXIT_CRITICAL();
}

static const uint16_t stackWords[TID_COUNT] = {
    STACK_ACTUATOR, STACK_UART_CMD, STACK_ACQ, STACK_CTL, STACK_UART_TX, STACK_LCD,
    configMINIMAL_STACK_SIZE, STACK_STRESS,
};

void Diag_UpdateStacks(void)
{
    for (unsigned i = 0; i < TID_COUNT; ++i) {
        if (g_task[i] == NULL) continue;
        const uint32_t freeWords = uxTaskGetStackHighWaterMark(g_task[i]);
        g_diag.stack_total_words[i] = stackWords[i];
        g_diag.stack_free_words[i]  = freeWords;
        g_diag.stack_free_pct[i]    = (uint8_t)((freeWords * 100UL) / stackWords[i]);
    }
    g_diag.heap_free_bytes = (uint32_t)xPortGetFreeHeapSize();
}
