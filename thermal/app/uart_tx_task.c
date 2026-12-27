/* Task 5 - UART TX / telemetry. Sole owner of USART transmit.
 * Replies arrive through a queue; telemetry is built from the latest stored
 * state every 100 ms. Bytes go into the driver's interrupt-driven ring, so
 * this task never busy-waits on the wire. */
#include <string.h>
#include "tasks.h"
#include "shared.h"
#include "thermal_cfg.h"
#include "snapshot_store.h"
#include "tick_math.h"
#include "cpu_monitor.h"
#include "fmt.h"
#include "Usart.h"

#define TX_MSG_MAX   40U
#define TX_QUEUE_LEN 8U
#define TEL_MAX      112U

typedef struct { uint8_t len; char text[TX_MSG_MAX]; } TxMsg;
static QueueHandle_t txQueue;

void UartTx_PrepareQueue(void)
{
    txQueue = xQueueCreate(TX_QUEUE_LEN, sizeof(TxMsg));
    configASSERT(txQueue != NULL);
}

void Reply_Post(const char *text)
{
    TxMsg m; size_t n = 0;
    n = Fmt_Str(m.text, TX_MSG_MAX - 2U, n, text);
    m.text[n++] = '\r';
    m.text[n++] = '\n';
    m.len = (uint8_t)n;
    if (xQueueSend(txQueue, &m, 0) != pdPASS) {
        ++g_faults.tx_dropped;
    }
}

static void TxEmptyIsr(void)       /* ring drained: wake the task if it waits for room */
{
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(g_task[TID_UART_TX], &woken);
    portYIELD_FROM_ISR(woken);
}

static void SendBytes(const char *p, uint16_t n)
{
    unsigned guard = 0;
    while (n != 0U) {
        const uint16_t w = Usart1_TxWrite((const uint8 *)p, n);
        p += w;
        n = (uint16_t)(n - w);
        if (n != 0U) {
            if (++guard > 10U) { ++g_faults.tx_dropped; return; }
            (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(30U));
        }
    }
}

/* Telemetry line, one per 100 ms (~80 characters = ~83 ms of the 100 ms that
 * 9600 baud offers):
 *   TEL AUTO t=0.0,20.0,800.0(INV),80.0 max=80.0@CH3 d=100 cpu=3% urg=2 inv=0 miss=0
 *   TEL      line tag
 *   AUTO     mode: AUTO / DEGRADED (no usable sensor) / FAULT (latched)
 *   t=       temperatures CH0..CH3 in C; (INV) = this channel failed validation
 *   max=     highest VALID temperature and the channel that holds it
 *   d=       cooling demand % actually applied (100 while in FAULT)
 *   cpu=     CPU load %, averaged over the last second (0 during the first second)
 *   urg=     urgent events: times the system ENTERED fault mode
 *   inv=     times a channel turned invalid + control cycles with stale data
 *   miss=    missed acquisition / control deadlines */
static size_t BuildTelemetry(char *b)
{
    TempSnapshot s; ControlStatus c; SafetyStatus f;
    const bool have = Snapshot_Read(&s);
    Status_ReadControl(&c);
    Status_ReadSafety(&f);

    size_t n = 0;
    n = Fmt_Str(b, TEL_MAX, n, "TEL ");
    n = Fmt_Str(b, TEL_MAX, n, Mode_Name(Status_ComputeMode(&f, &c)));
    n = Fmt_Str(b, TEL_MAX, n, " t=");
    for (unsigned i = 0; i < TH_CHANNELS; ++i) {
        if (i != 0U) n = Fmt_Char(b, TEL_MAX, n, ',');
        if (!have) { n = Fmt_Str(b, TEL_MAX, n, "NA"); continue; }
        n = Fmt_Deci(b, TEL_MAX, n, s.temp[i]);
        if (!s.valid[i]) n = Fmt_Str(b, TEL_MAX, n, "(INV)");
    }
    n = Fmt_Str(b, TEL_MAX, n, " max=");
    if (have && s.max_channel != TH_NO_CHANNEL) {
        n = Fmt_Deci(b, TEL_MAX, n, s.max_temp);
        n = Fmt_Str(b, TEL_MAX, n, "@CH");
        n = Fmt_U32(b, TEL_MAX, n, s.max_channel);
    } else {
        n = Fmt_Str(b, TEL_MAX, n, "NA");
    }
    n = Fmt_Str(b, TEL_MAX, n, " d=");    n = Fmt_U32(b, TEL_MAX, n, f.pwm_pct);
    n = Fmt_Str(b, TEL_MAX, n, " cpu=");  n = Fmt_U32(b, TEL_MAX, n, CpuMon_Percent());
    n = Fmt_Str(b, TEL_MAX, n, "% urg="); n = Fmt_U32(b, TEL_MAX, n, g_faults.urgent_events);
    n = Fmt_Str(b, TEL_MAX, n, " inv=");  n = Fmt_U32(b, TEL_MAX, n, g_faults.sensor_invalid + g_faults.stale_data);
    n = Fmt_Str(b, TEL_MAX, n, " miss="); n = Fmt_U32(b, TEL_MAX, n, g_faults.missed_acq + g_faults.missed_ctl);
    n = Fmt_Str(b, TEL_MAX, n, "\r\n");
    return n;
}

void UartTxTask(void *arg)
{
    (void)arg;
    Usart1_EnableTxInterrupt(TxEmptyIsr, IRQ_PRIO_USART);
    CpuMon_Init();

    const uint32_t period = pdMS_TO_TICKS(TEL_PERIOD_MS);
    uint32_t lastRelease = (uint32_t)xTaskGetTickCount();   /* all tick math by difference: wrap safe */

    for (;;) {
        const uint32_t elapsed = Tick_Elapsed((uint32_t)xTaskGetTickCount(), lastRelease);
        const uint32_t until = elapsed >= period ? 0U : period - elapsed;

        TxMsg m;
        if (xQueueReceive(txQueue, &m, (TickType_t)until) == pdPASS) {
            SendBytes(m.text, m.len);                     /* replies first */
        }

        if (Tick_Reached((uint32_t)xTaskGetTickCount(), lastRelease, period)) {
            lastRelease += period;                        /* keep the original phase */
            CpuMon_Sample();
            char buf[TEL_MAX];
            const size_t n = BuildTelemetry(buf);
            if (Usart1_TxFree() >= n) SendBytes(buf, (uint16_t)n);
            else ++g_faults.tx_dropped;                   /* newest state replaces the old one */
        }
    }
}