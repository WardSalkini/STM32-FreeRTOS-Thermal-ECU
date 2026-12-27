#ifndef RCC_H
#define RCC_H

#include "Std_Types.h"

#define RCC_AHB  0UL
#define RCC_APB1 1UL
#define RCC_APB2 2UL

#define RCC_AFIO   (RCC_APB2 * 32UL + 0UL)
#define RCC_GPIOA  (RCC_APB2 * 32UL + 2UL)
#define RCC_GPIOB  (RCC_APB2 * 32UL + 3UL)
#define RCC_GPIOC  (RCC_APB2 * 32UL + 4UL)
#define RCC_GPIOD  (RCC_APB2 * 32UL + 5UL)
#define RCC_USART1 (RCC_APB2 * 32UL + 14UL)
#define RCC_ADC1   (RCC_APB2 * 32UL + 9UL)
#define RCC_TIM2   (RCC_APB1 * 32UL + 0UL)

#define RCC_HSI_FREQUENCY 8000000UL

/* Select the internal 8 MHz HSI and undivided core/APB1/APB2 clocks. */
void Rcc_Init(void);
void Rcc_Enable(uint8 PeripheralId);
void Rcc_Disable(uint8 PeripheralId);

/* Task 3 addition: HSE 8 MHz x PLL9 = 72 MHz SYSCLK/HCLK, APB1 = 36 MHz,
 * APB2 = 72 MHz, ADCCLK = 12 MHz, flash 2 wait states. Returns TRUE on
 * success. If the HSE does not start (or the PLL does not lock) it restores
 * the 8 MHz HSI configuration and returns FALSE, so the firmware still runs.
 * Call SystemCoreClockUpdate() afterwards. */
uint8  Rcc_InitPll72(void);
uint32 Rcc_GetHclkHz(void);
uint32 Rcc_GetPclk1Hz(void);
uint32 Rcc_GetPclk2Hz(void);
uint32 Rcc_GetTimerClk1Hz(void); /* TIM2..TIM4 input clock */

#endif
