#ifndef OUTPUTS_H
#define OUTPUTS_H
#include <stdbool.h>
#include <stdint.h>
/* The ONLY place that touches the actuator pins and the PWM timer.
 * Called by the Actuator task (and, for the "before" measurement, by the
 * blocking alarm baseline). Polarity comes from board.h. */
void Outputs_Init(void);
void Outputs_Relay(bool on);
void Outputs_Buzzer(bool on);
void Outputs_FaultLed(bool on);
void Outputs_PwmPercent(uint8_t pct);
#endif
