#ifndef PANDA_BOARD_H
#define PANDA_BOARD_H

#include "Gpio.h"

/* Panda Rev1 manual p. 15 schematic and PCB labels; the p. 16 prose
 * contradicts these. Carrier LEDs are active high. Ports and pin numbers
 * follow the custom Gpio driver API. */
#define PANDA_RED1_PORT GPIO_A
#define PANDA_RED1_PIN  2U
#define PANDA_RED2_PORT GPIO_A
#define PANDA_RED2_PIN  1U
#define PANDA_GREEN_PORT GPIO_C
#define PANDA_GREEN_PIN  15U
#define PANDA_BLUE_PORT GPIO_C
#define PANDA_BLUE_PIN  14U
#define PANDA_YELLOW_PORT GPIO_C
#define PANDA_YELLOW_PIN  13U

#define PANDA_BUZZER_PORT GPIO_B
#define PANDA_BUZZER_PIN  4U
#define PANDA_RELAY1_PORT GPIO_B
#define PANDA_RELAY1_PIN  5U
#define PANDA_RELAY2_PORT GPIO_A
#define PANDA_RELAY2_PIN  3U

/* PA9/PA10 route USART1 to the CH340 through the TX/RX DIP switches. */
#define PANDA_UART_TX_PIN 9U
#define PANDA_UART_RX_PIN 10U

/* ======================= Task 3 (Thermal ECU) additions =====================
 * Pins below were checked against the Panda manual (schematic pp. 6, 15, 20, 23).
 * Only edit here; no other file contains pin numbers.
 *
 * DIP SWITCHES that must be ON for this firmware:
 *   General Outputs: BUZ, REL1, RED1, RED2 (+ GRN, BLU if you watch the timing probes)
 *   Analog Input: A0            UART: TX and RX            LCD: all 6 + Backlight
 *   7-segment COM1/COM2/COM3: OFF (shares PA8, PA11, PB12..PB15 with the LCD)
 *   Keypad (only if SW4 is the urgent button): jumper = DIRECT, DIP 8 (COL4/B0) ON,
 *   DIP 1..4 (rows) OFF */

/* Analog temperature input: 10 kOhm potentiometer 0..3.3 V on PA0 = ADC1_IN0
 * (manual p. 23). The driver is hard-wired to PA0. */

/* PWM LED must be on a timer pin: RED1 = PA2 = TIM2_CH3. */
#define PANDA_PWM_LED_PORT   PANDA_RED1_PORT
#define PANDA_PWM_LED_PIN    PANDA_RED1_PIN
/* Fault LED: RED2 (PA1). */
#define PANDA_FAULT_LED_PORT PANDA_RED2_PORT
#define PANDA_FAULT_LED_PIN  PANDA_RED2_PIN

/* Output polarity: 1 = active high. Relay and buzzer are NPN-driven, LEDs are
 * stated active-high in the manual (p. 16). */
#define PANDA_RELAY1_ACTIVE_HIGH 1U
#define PANDA_BUZZER_ACTIVE_HIGH 1U
#define PANDA_LED_ACTIVE_HIGH    1U

/* Urgent GPIO-header input: falling edge, internal pull-up.
 * PB0 is on the PORTB header AND is keypad SW4 in DIRECT mode (manual p. 11),
 * so a push button or an external generator can drive it. ASK THE TA which
 * header pin is the "approved" one and change it here (EXTI line = pin number). */
#define PANDA_URGENT_PORT    GPIO_B
#define PANDA_URGENT_PIN     0U

/* Optional timing probes for a logic analyser (carrier LEDs: visible flicker). */
#define PANDA_TP_ACQ_PORT    PANDA_GREEN_PORT
#define PANDA_TP_ACQ_PIN     PANDA_GREEN_PIN
#define PANDA_TP_CTL_PORT    PANDA_BLUE_PORT
#define PANDA_TP_CTL_PIN     PANDA_BLUE_PIN

/* HD44780 16x2, 4-bit, RW tied to GND (manual p. 20). */
#define PANDA_LCD_RS_PORT GPIO_A
#define PANDA_LCD_RS_PIN  11U
#define PANDA_LCD_E_PORT  GPIO_A
#define PANDA_LCD_E_PIN   8U
#define PANDA_LCD_D4_PORT GPIO_B
#define PANDA_LCD_D4_PIN  15U
#define PANDA_LCD_D5_PORT GPIO_B
#define PANDA_LCD_D5_PIN  14U
#define PANDA_LCD_D6_PORT GPIO_B
#define PANDA_LCD_D6_PIN  13U
#define PANDA_LCD_D7_PORT GPIO_B
#define PANDA_LCD_D7_PIN  12U

/* Enable the required clocks, release PB4 from NJTRST and hold the buzzer low.
 * SWD remains available on PA13/PA14. Call once during startup. */
void Panda_DisableBuzzer(void);

#endif
