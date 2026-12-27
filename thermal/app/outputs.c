#include "outputs.h"
#include "board.h"
#include "Gpio.h"
#include "Pwm.h"
#include "Rcc.h"

static void put(uint8_t port, uint8_t pin, bool on, uint8_t active_high)
{
    (void)Gpio_WritePin(port, pin, (on == (active_high != 0U)) ? HIGH : LOW);
}

void Outputs_Init(void)
{
    Rcc_Enable(RCC_GPIOA); Rcc_Enable(RCC_GPIOB); Rcc_Enable(RCC_GPIOC);
    Gpio_Init(PANDA_RELAY1_PORT, PANDA_RELAY1_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(PANDA_FAULT_LED_PORT, PANDA_FAULT_LED_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(PANDA_TP_ACQ_PORT, PANDA_TP_ACQ_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(PANDA_TP_CTL_PORT, PANDA_TP_CTL_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Outputs_Relay(false);
    Outputs_Buzzer(false);            /* buzzer pin already configured by Panda_DisableBuzzer() */
    Outputs_FaultLed(false);
    Pwm_InitTim2Ch3(1000U);
    Pwm_SetPercent(0U);
}

void Outputs_Relay(bool on)    { put(PANDA_RELAY1_PORT, PANDA_RELAY1_PIN, on, PANDA_RELAY1_ACTIVE_HIGH); }
void Outputs_Buzzer(bool on)   { put(PANDA_BUZZER_PORT, PANDA_BUZZER_PIN, on, PANDA_BUZZER_ACTIVE_HIGH); }
void Outputs_FaultLed(bool on) { put(PANDA_FAULT_LED_PORT, PANDA_FAULT_LED_PIN, on, PANDA_LED_ACTIVE_HIGH); }
void Outputs_PwmPercent(uint8_t pct)
{
    /* PWM LED is active high; invert here if the board sinks current. */
    Pwm_SetPercent(pct);
}
