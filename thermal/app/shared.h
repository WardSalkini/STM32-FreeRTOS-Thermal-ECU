#ifndef SHARED_H
#define SHARED_H
/* Shared application state, with ONE owner (writer) per item - see
 * docs/STATE_OWNERSHIP.md. Everything here is either a counter with a single
 * writer, or a small struct copied under a critical section. */
#include <stdbool.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "th_types.h"

/* Task notification bits for the Actuator task. */
#define EVT_URGENT_UART  (1UL << 0)
#define EVT_URGENT_GPIO  (1UL << 1)
#define EVT_NEW_REQUEST  (1UL << 2)
#define EVT_RESET_FAULT  (1UL << 3)   /* RESET_FAULT command accepted */
#define EVT_URGENT_MASK  (EVT_URGENT_UART | EVT_URGENT_GPIO)

typedef enum { MODE_AUTO = 0, MODE_DEGRADED, MODE_FAULT } SysMode;

/* Control -> Actuator mailbox payload (latest value wins). */
typedef struct { uint8_t demand_pct; bool relay_on; bool failsafe; uint32_t seq; } ActuatorRequest;
/* Written by Control. */
typedef struct { uint8_t demand_pct; bool relay_cmd; bool failsafe; } ControlStatus;
/* Written by Actuator: what the outputs really are. */
typedef struct { bool fault_latched; bool relay_on; bool buzzer_on; bool fault_led; uint8_t pwm_pct; } SafetyStatus;

/* Fault counters: each field has exactly one writer. */
typedef struct {
    volatile uint32_t urgent_events;   /* Actuator  */
    volatile uint32_t sensor_invalid;  /* Acquisition */
    volatile uint32_t stale_data;      /* Control   */
    volatile uint32_t missed_acq;      /* Acquisition */
    volatile uint32_t missed_ctl;      /* Control   */
    volatile uint32_t rx_errors;       /* USART RX ISR */
    volatile uint32_t nack_sent;       /* UART command task */
    volatile uint32_t tx_dropped;      /* UART TX task */
} FaultCounters;
extern FaultCounters g_faults;

/* Task identities (also used by the stack monitor). */
typedef enum { TID_ACTUATOR, TID_UART_CMD, TID_ACQ, TID_CTL, TID_UART_TX, TID_LCD,
               TID_IDLE, TID_STRESS, TID_COUNT } TaskId;
extern TaskHandle_t g_task[TID_COUNT];

/* DWT cycle stamps taken when an urgent event happens (written by the source). */
extern volatile uint32_t g_urgentStampUart, g_urgentStampGpio, g_lastLfStamp;
extern volatile bool g_alarmSequenceActive;   /* written by the alarm owner */

void Status_PublishControl(const ControlStatus *s);
void Status_ReadControl(ControlStatus *out);
void Status_PublishSafety(const SafetyStatus *s);
void Status_ReadSafety(SafetyStatus *out);
SysMode Status_ComputeMode(const SafetyStatus *safety, const ControlStatus *ctl);
const char *Mode_Name(SysMode m);        /* "AUTO" / "DEGRADED" / "FAULT" */
const char *Mode_ShortName(SysMode m);   /* 5 chars max, for the LCD */

void Actuator_PostRequest(const ActuatorRequest *req);   /* Control -> Actuator */
void Actuator_ReadRequest(ActuatorRequest *out);

/* UART reply path: any task may post; only the TX task touches USART TX. */
void Reply_Post(const char *text);                       /* adds CRLF */

/* Debugger-visible measurement results (QA1, QA3, QA4). */
typedef struct {
    uint32_t urgent_latency_us_last, urgent_latency_us_max;
    uint32_t stack_total_words[TID_COUNT];
    uint32_t stack_free_words[TID_COUNT];
    uint8_t  stack_free_pct[TID_COUNT];
    uint8_t  cpu_pct, cpu_pct_max;
    uint32_t heap_free_bytes;
    uint8_t  pll_72mhz_ok;
} Diag;
extern volatile Diag g_diag;
void Diag_UpdateStacks(void);

#endif
