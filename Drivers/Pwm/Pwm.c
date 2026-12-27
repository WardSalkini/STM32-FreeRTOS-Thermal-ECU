#include "Pwm.h"
#include "Gpio.h"
#include "Rcc.h"
#include "stm32f1xx.h"

void Pwm_InitTim2Ch3(uint32 FrequencyHz)
{
    Rcc_Enable(RCC_GPIOA);
    Rcc_Enable(RCC_TIM2);
    Gpio_Init(GPIO_A, 2U, GPIO_AF, GPIO_PUSH_PULL);

    TIM2->CR1 = 0U;
    TIM2->PSC = (uint16_t)(Rcc_GetTimerClk1Hz() / 1000000UL - 1UL);   /* 1 MHz tick */
    TIM2->ARR = (uint16_t)(1000000UL / FrequencyHz - 1UL);
    TIM2->CCR3 = 0U;
    TIM2->CCMR2 = (TIM2->CCMR2 & ~0x00FFU) | (0x6UL << 4U) | TIM_CCMR2_OC3PE; /* PWM1 + preload */
    TIM2->CCER |= TIM_CCER_CC3E;
    TIM2->CR1 |= TIM_CR1_ARPE;
    TIM2->EGR = TIM_EGR_UG;
    TIM2->CR1 |= TIM_CR1_CEN;
}

void Pwm_SetPercent(uint8 Percent)
{
    if (Percent > 100U) Percent = 100U;
    TIM2->CCR3 = ((uint32_t)TIM2->ARR + 1UL) * Percent / 100UL;
}
