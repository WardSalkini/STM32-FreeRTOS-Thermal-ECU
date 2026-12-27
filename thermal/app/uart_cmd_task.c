/* Task 4 - UART command task, event driven (L1-FR6, L1-FR4 via INJECT_FAULT).
 * ISR (producer) -> byte queue -> this task (consumer) assembles CRLF lines,
 * parses them with the pure parser, validates through the config manager and
 * answers ACK/NACK. Nothing here touches hardware pins. */
#include <string.h>
#include "tasks.h"
#include "shared.h"
#include "thermal_cfg.h"
#include "cmd_parser.h"
#include "config_mgr.h"
#include "fmt.h"
#include "Usart.h"
#include "Dwt.h"

#define RX_QUEUE_LENGTH 64U
#define LINE_MAX        48U                 /* longest accepted command + 1 */

/* A generation number marks bytes received after a gap (overrun, framing
 * error, full queue): the task drops everything up to the next LF instead of
 * executing a command with a damaged number in it. */
typedef struct { uint8_t byte; uint8_t gen; } RxByte;

static QueueHandle_t rxQueue;
static volatile uint8_t rxGen;

static void RxIsr(uint8 byte, boolean error)
{
    if (error) {
        ++rxGen;
        ++g_faults.rx_errors;
        return;
    }
    const RxByte b = { .byte = byte, .gen = rxGen };
    if (byte == '\n') {
        g_lastLfStamp = Dwt_Now();          /* t0 for the UART urgent latency */
    }
    BaseType_t woken = pdFALSE;
    if (xQueueSendFromISR(rxQueue, &b, &woken) != pdPASS) {
        ++rxGen;
        ++g_faults.rx_errors;
    }
    portYIELD_FROM_ISR(woken);
}

void UartCommand_PrepareRx(void)
{
    rxQueue = xQueueCreate(RX_QUEUE_LENGTH, sizeof(RxByte));
    configASSERT(rxQueue != NULL);
}

static void Nack(const char *reason)
{
    char msg[40]; size_t n = 0;
    n = Fmt_Str(msg, sizeof msg - 1U, n, "NACK ");
    n = Fmt_Str(msg, sizeof msg - 1U, n, reason);
    msg[n] = '\0';
    ++g_faults.nack_sent;
    Reply_Post(msg);
}

static void Ack(CmdId id)
{
    char msg[32]; size_t n = 0;
    n = Fmt_Str(msg, sizeof msg - 1U, n, "ACK ");
    n = Fmt_Str(msg, sizeof msg - 1U, n, Cmd_Name(id));
    msg[n] = '\0';
    Reply_Post(msg);
}

static void CfgReply(CmdId id, CfgStatus st)
{
    switch (st) {
    case CFG_OK:          Ack(id); break;
    case CFG_ERR_ORDER:   Nack("LOW_MUST_BE_BELOW_HIGH"); break;
    case CFG_ERR_CHANNEL: Nack("BAD_CHANNEL_USE_1_2_3"); break;
    default:              Nack("OUT_OF_RANGE_0_150"); break;
    }
}

static void Execute(const Command *c)
{
    switch (c->id) {
    case CMD_SET_LOW:    CfgReply(c->id, Config_SetLow(c->value)); break;
    case CMD_SET_HIGH:   CfgReply(c->id, Config_SetHigh(c->value)); break;
    case CMD_SET_SIM_CH: CfgReply(c->id, Config_SetSimChannel(c->channel, c->value)); break;
    case CMD_INJECT_FAULT:
        /* Wake the actuator FIRST; the reply can wait. */
        g_urgentStampUart = g_lastLfStamp;
        (void)xTaskNotify(g_task[TID_ACTUATOR], EVT_URGENT_UART, eSetBits);
        Ack(c->id);
        break;
    case CMD_RESET_FAULT: {
        SafetyStatus safety;
        Status_ReadSafety(&safety);
        if (!safety.fault_latched) {          /* only meaningful while the alarm is on */
            Nack("NO_ACTIVE_FAULT");
        } else {
            (void)xTaskNotify(g_task[TID_ACTUATOR], EVT_RESET_FAULT, eSetBits);
            Ack(c->id);
        }
        break;
    }
    default: Nack("UNKNOWN_COMMAND"); break;
    }
}

void UartCommandTask(void *arg)
{
    (void)arg;
    char line[LINE_MAX];
    size_t len = 0;
    uint8_t gen = 0;
    bool discard = false;
    const char *discardReason = "RX_ERROR_LINE_DISCARDED";

    Usart1_EnableRxInterrupt(RxIsr, IRQ_PRIO_USART);

    for (;;) {
        RxByte rb;
        if (xQueueReceive(rxQueue, &rb, portMAX_DELAY) != pdPASS) continue;

        if (rb.gen != gen) {                 /* a byte was lost before this one */
            gen = rb.gen;
            discard = true;
            discardReason = "RX_ERROR_LINE_DISCARDED";
        }
        if (rb.byte == '\n') {
            if (discard) {
                Nack(discardReason);
            } else {
                if (len > 0U && line[len - 1U] == '\r') --len;
                line[len] = '\0';
                if (len != 0U) {             /* ignore empty lines */
                    Command cmd;
                    const ParseStatus ps = Cmd_Parse(line, &cmd);
                    if (ps == PARSE_OK) Execute(&cmd);
                    else                Nack(Cmd_ParseReason(ps));
                }
            }
            len = 0;
            discard = false;
        } else if (!discard) {
            if (rb.byte == '\0' || len >= LINE_MAX - 1U) {
                discard = true;
                discardReason = "LINE_TOO_LONG";
            } else {
                line[len++] = (char)rb.byte;
            }
        }
    }
}
