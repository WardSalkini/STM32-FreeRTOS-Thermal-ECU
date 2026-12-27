#ifndef PWM_H
#define PWM_H
#include "Std_Types.h"
/* TIM2 channel 3 on PA2 (default mapping), edge-aligned PWM, 1 us resolution. */
void Pwm_InitTim2Ch3(uint32 FrequencyHz);
void Pwm_SetPercent(uint8 Percent);   /* 0..100, glitch-free (preload) */
#endif
