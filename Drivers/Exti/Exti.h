#ifndef EXTI_H
#define EXTI_H
#include "Std_Types.h"
typedef void (*Exti_Callback)(void);
/* Falling-edge external interrupt on Px[Pin] with internal pull-up.
 * The callback runs in the ISR. If it uses FreeRTOS FromISR APIs, Priority
 * must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY (numerically). */
void Exti_InitFalling(uint8 Port, uint8 Pin, Exti_Callback Callback, uint8 Priority);
#endif
