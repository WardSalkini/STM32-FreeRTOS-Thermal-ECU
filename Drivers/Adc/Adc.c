#include "Adc.h"
#include "Gpio.h"
#include "Rcc.h"
#include "stm32f1xx.h"

#define ADC_LOOPS 20000UL

static AdcStatus WaitClear(volatile uint32_t *reg, uint32_t mask)
{
    uint32_t n = ADC_LOOPS;
    while ((*reg & mask) != 0U) { if (--n == 0UL) return ADC_TIMEOUT; }
    return ADC_OK;
}

void Adc1_Init(void)
{
    Rcc_Enable(RCC_GPIOA);
    Rcc_Enable(RCC_ADC1);
    Gpio_Init(GPIO_A, 0U, GPIO_ANALOG, 0U);

    ADC1->CR1 = 0U;
    ADC1->CR2 = ADC_CR2_ADON;                      /* wake up from power-down */
    for (volatile uint32_t i = 0; i < 400U; ++i) { } /* tSTAB */

    ADC1->CR2 |= ADC_CR2_RSTCAL;
    (void)WaitClear(&ADC1->CR2, ADC_CR2_RSTCAL);
    ADC1->CR2 |= ADC_CR2_CAL;
    (void)WaitClear(&ADC1->CR2, ADC_CR2_CAL);

    ADC1->SMPR2 = (ADC1->SMPR2 & ~ADC_SMPR2_SMP0) | (0x6UL << 0U); /* 71.5 cycles */
    ADC1->SQR1 = 0U;                               /* one conversion */
    ADC1->SQR3 = 0U;                               /* channel 0 */
    ADC1->CR2 = ADC_CR2_ADON | ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG; /* SWSTART trigger */
}

AdcStatus Adc1_ReadCh0(uint16 *Raw)
{
    ADC1->CR2 |= ADC_CR2_SWSTART;
    uint32_t n = ADC_LOOPS;
    while ((ADC1->SR & ADC_SR_EOC) == 0U) {
        if (--n == 0UL) return ADC_TIMEOUT;
    }
    *Raw = (uint16)(ADC1->DR & 0x0FFFU);           /* reading DR clears EOC */
    return ADC_OK;
}
