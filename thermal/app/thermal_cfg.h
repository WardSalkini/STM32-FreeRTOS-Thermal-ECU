#ifndef THERMAL_CFG_H
#define THERMAL_CFG_H
/* Every tunable of the Thermal ECU application in one place. */
#include "FreeRTOS.h"
#include "task.h"

/* ---- Periods (ms) ----------------------------------------------------- */
#define ACQ_PERIOD_MS   10U
#define CTL_PERIOD_MS   50U
#define TEL_PERIOD_MS   100U
#define LCD_PERIOD_MS   250U

/* ---- Priorities: higher number = more urgent -------------------------- */
#define PRIO_ACTUATOR   (tskIDLE_PRIORITY + 6U)  /* safety: preempts everything   */
#define PRIO_UART_CMD   (tskIDLE_PRIORITY + 5U)  /* INJECT_FAULT must reach it fast */
#define PRIO_ACQ        (tskIDLE_PRIORITY + 4U)
#define PRIO_CTL        (tskIDLE_PRIORITY + 3U)  /* below ACQ: sees the fresh snapshot */
#define PRIO_UART_TX    (tskIDLE_PRIORITY + 2U)
#define PRIO_LCD        (tskIDLE_PRIORITY + 1U)
#define PRIO_STRESS     (tskIDLE_PRIORITY + 1U)

/* ---- Stack depth in WORDS (4 bytes). QA4 needs >= 25 % unused ---------- */
#define STACK_ACTUATOR  160U
#define STACK_UART_CMD  224U
#define STACK_ACQ       192U
#define STACK_CTL       160U
#define STACK_UART_TX   224U
#define STACK_LCD       192U
#define STACK_STRESS    96U

/* ---- ISR priorities (>= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY) -- */
#define IRQ_PRIO_URGENT_GPIO  5U   /* most urgent allowed to call FromISR APIs */
#define IRQ_PRIO_USART        6U

/* ---- Alarm pattern ---------------------------------------------------- */
#define ALARM_ON_MS        200U
#define ALARM_OFF_MS       300U
#define ALARM_MAX_BEEPS    0U     /* FSM: 0 = beep for as long as fault is latched */
/* Select the OLD (blocking) implementation to measure the "before" release gaps:
 *   cmake -DALARM_IMPL_BLOCKING=ON                                           */
#ifndef ALARM_IMPL_BLOCKING
#define ALARM_IMPL_BLOCKING 0
#endif
#define BLOCKING_SEQ_BEEPS 10U    /* blocking baseline: 10 beeps = 5 s */

/* ---- Sensor conversion (ASSUMPTION: linear 0..4095 -> 0.0..100.0 C) ----
 * Replace with the real LM35 / NTC formula once the board sensor is known. */
#define SENSOR_ADC_TO_DECI(raw)   ((deci_t)(((uint32_t)(raw) * 1000UL) / 4095UL))

/* ---- Optional CPU stress task (build with -DTHERMAL_STRESS_TASK=1) ----- */
#ifndef THERMAL_STRESS_TASK
#define THERMAL_STRESS_TASK 0
#endif
#ifndef THERMAL_STRESS_PCT
#define THERMAL_STRESS_PCT 0U
#endif

#endif
