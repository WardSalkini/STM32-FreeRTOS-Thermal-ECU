#include "Rcc.h"
#include "Rcc_Private.h"
#include "Bit_Math.h"

static uint32 hclkHz = RCC_HSI_FREQUENCY;
static uint32 pclk1Hz = RCC_HSI_FREQUENCY;
static uint32 pclk2Hz = RCC_HSI_FREQUENCY;
static uint32 timer1Hz = RCC_HSI_FREQUENCY;

void Rcc_Init(void)
{
    SET_BIT(RCC_CR, 0); /* HSION */
    while (READ_BIT(RCC_CR, 1) == 0U) { } /* HSIRDY */

    RCC_CFGR &= ~0x3UL; /* SW=00: select HSI */
    while ((RCC_CFGR & 0xCUL) != 0U) { } /* SWS=00: HSI selected */
    /* HPRE=0000, PPRE1=000, PPRE2=000: core and both APB buses = 8 MHz. */
    RCC_CFGR &= ~((0xFUL << 4U) | (0x7UL << 8U) | (0x7UL << 11U));
    hclkHz = pclk1Hz = pclk2Hz = timer1Hz = RCC_HSI_FREQUENCY;
}

#define RCC_TIMEOUT_LOOPS 200000UL

static uint8 WaitFor(volatile uint32 *reg, uint32 mask, uint32 value)
{
    uint32 n = RCC_TIMEOUT_LOOPS;
    while ((*reg & mask) != value) {
        if (--n == 0UL) {
            return FALSE;
        }
    }
    return TRUE;
}

uint8 Rcc_InitPll72(void)
{
    Rcc_Init(); /* known state: HSI, no dividers */

    RCC_CR |= (1UL << 16U); /* HSEON */
    if (!WaitFor(&RCC_CR, 1UL << 17U, 1UL << 17U)) { /* HSERDY */
        RCC_CR &= ~(1UL << 16U);
        return FALSE;
    }

    FLASH_ACR = (FLASH_ACR & ~0x7UL) | (1UL << 4U) | 0x2UL; /* PRFTBE + 2 wait states */

    uint32 cfgr = RCC_CFGR;
    cfgr &= ~((0x7UL << 8U) | (0x7UL << 11U) | (0x3UL << 14U) | (1UL << 16U)
              | (1UL << 17U) | (0xFUL << 18U));
    cfgr |= (0x4UL << 8U)    /* PPRE1 = HCLK/2 (36 MHz max) */
          | (0x2UL << 14U)   /* ADCPRE = PCLK2/6 = 12 MHz */
          | (1UL << 16U)     /* PLLSRC = HSE */
          | (0x7UL << 18U);  /* PLLMUL = x9 */
    RCC_CFGR = cfgr;

    RCC_CR |= (1UL << 24U); /* PLLON */
    if (!WaitFor(&RCC_CR, 1UL << 25U, 1UL << 25U)) { /* PLLRDY */
        RCC_CR &= ~((1UL << 24U) | (1UL << 16U));
        Rcc_Init();
        return FALSE;
    }

    RCC_CFGR = (RCC_CFGR & ~0x3UL) | 0x2UL; /* SW = PLL */
    if (!WaitFor(&RCC_CFGR, 0xCUL, 0x8UL)) { /* SWS = PLL */
        RCC_CFGR &= ~0x3UL;
        RCC_CR &= ~((1UL << 24U) | (1UL << 16U));
        Rcc_Init();
        return FALSE;
    }

    hclkHz = 72000000UL;
    pclk1Hz = 36000000UL;
    pclk2Hz = 72000000UL;
    timer1Hz = 72000000UL; /* APB1 prescaler != 1 doubles the timer clock */
    return TRUE;
}

uint32 Rcc_GetHclkHz(void)      { return hclkHz; }
uint32 Rcc_GetPclk1Hz(void)     { return pclk1Hz; }
uint32 Rcc_GetPclk2Hz(void)     { return pclk2Hz; }
uint32 Rcc_GetTimerClk1Hz(void) { return timer1Hz; }

void Rcc_Enable(uint8 PeripheralId)
{
    uint8 BusId = PeripheralId / 32U;
    uint8 PeripheralBitPosition = PeripheralId % 32U;

    switch (BusId) {
        case RCC_AHB:
            SET_BIT(RCC_AHBENR, PeripheralBitPosition);
            (void)RCC_AHBENR;
            break;
        case RCC_APB1:
            SET_BIT(RCC_APB1ENR, PeripheralBitPosition);
            (void)RCC_APB1ENR;
            break;
        case RCC_APB2:
            SET_BIT(RCC_APB2ENR, PeripheralBitPosition);
            (void)RCC_APB2ENR;
            break;
        default:
            break;
    }
}

void Rcc_Disable(uint8 PeripheralId)
{
    uint8 BusId = PeripheralId / 32U;
    uint8 PeripheralBitPosition = PeripheralId % 32U;

    switch (BusId) {
        case RCC_AHB:
            CLEAR_BIT(RCC_AHBENR, PeripheralBitPosition);
            break;
        case RCC_APB1:
            CLEAR_BIT(RCC_APB1ENR, PeripheralBitPosition);
            break;
        case RCC_APB2:
            CLEAR_BIT(RCC_APB2ENR, PeripheralBitPosition);
            break;
        default:
            break;
    }
}
