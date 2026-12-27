#include "Exti.h"
#include "Gpio.h"
#include "Rcc.h"
#include "stm32f1xx.h"

static Exti_Callback callbacks[16];

static IRQn_Type LineIrq(uint8 pin)
{
    if (pin <= 4U) return (IRQn_Type)(EXTI0_IRQn + pin);
    return pin <= 9U ? EXTI9_5_IRQn : EXTI15_10_IRQn;
}

void Exti_InitFalling(uint8 Port, uint8 Pin, Exti_Callback Callback, uint8 Priority)
{
    if (Pin > 15U || Callback == NULL) return;
    Rcc_Enable(RCC_AFIO);
    Gpio_Init(Port, Pin, GPIO_INPUT, GPIO_PULL_UP);
    callbacks[Pin] = Callback;

    const uint32_t shift = (Pin % 4U) * 4U;
    AFIO->EXTICR[Pin / 4U] = (AFIO->EXTICR[Pin / 4U] & ~(0xFUL << shift))
                           | ((uint32_t)(Port - GPIO_A) << shift);
    EXTI->RTSR &= ~(1UL << Pin);
    EXTI->FTSR |= (1UL << Pin);
    EXTI->PR = (1UL << Pin);               /* clear anything pending */
    EXTI->IMR |= (1UL << Pin);
    NVIC_SetPriority(LineIrq(Pin), Priority);
    NVIC_EnableIRQ(LineIrq(Pin));
}

static void Dispatch(uint32_t first, uint32_t last)
{
    for (uint32_t p = first; p <= last; ++p) {
        if ((EXTI->PR & (1UL << p)) != 0U) {
            EXTI->PR = (1UL << p);
            if (callbacks[p] != NULL) callbacks[p]();
        }
    }
}

void EXTI0_IRQHandler(void)     { Dispatch(0, 0); }
void EXTI1_IRQHandler(void)     { Dispatch(1, 1); }
void EXTI2_IRQHandler(void)     { Dispatch(2, 2); }
void EXTI3_IRQHandler(void)     { Dispatch(3, 3); }
void EXTI4_IRQHandler(void)     { Dispatch(4, 4); }
void EXTI9_5_IRQHandler(void)   { Dispatch(5, 9); }
void EXTI15_10_IRQHandler(void) { Dispatch(10, 15); }
