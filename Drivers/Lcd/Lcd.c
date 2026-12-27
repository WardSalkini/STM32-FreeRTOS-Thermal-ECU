#include "Lcd.h"
#include "Gpio.h"
#include "Rcc.h"
#include "board.h"
#include "Dwt.h"

static void Pulse(void)
{
    Gpio_WritePin(PANDA_LCD_E_PORT, PANDA_LCD_E_PIN, HIGH);
    Dwt_DelayUs(2);
    Gpio_WritePin(PANDA_LCD_E_PORT, PANDA_LCD_E_PIN, LOW);
    Dwt_DelayUs(2);
}

static void WriteNibble(uint8 n)
{
    Gpio_WritePin(PANDA_LCD_D4_PORT, PANDA_LCD_D4_PIN, (n >> 0) & 1U);
    Gpio_WritePin(PANDA_LCD_D5_PORT, PANDA_LCD_D5_PIN, (n >> 1) & 1U);
    Gpio_WritePin(PANDA_LCD_D6_PORT, PANDA_LCD_D6_PIN, (n >> 2) & 1U);
    Gpio_WritePin(PANDA_LCD_D7_PORT, PANDA_LCD_D7_PIN, (n >> 3) & 1U);
    Pulse();
}

static void WriteByte(uint8 rs, uint8 b, uint32_t settle_us)
{
    Gpio_WritePin(PANDA_LCD_RS_PORT, PANDA_LCD_RS_PIN, rs);
    WriteNibble(b >> 4);
    WriteNibble(b & 0x0FU);
    Dwt_DelayUs(settle_us);
}

static void InitPins(void)
{
    Rcc_Enable(RCC_GPIOA); Rcc_Enable(RCC_GPIOB); Rcc_Enable(RCC_GPIOC);
    const struct { uint8 port, pin; } pins[] = {
        { PANDA_LCD_RS_PORT, PANDA_LCD_RS_PIN }, { PANDA_LCD_E_PORT, PANDA_LCD_E_PIN },
        { PANDA_LCD_D4_PORT, PANDA_LCD_D4_PIN }, { PANDA_LCD_D5_PORT, PANDA_LCD_D5_PIN },
        { PANDA_LCD_D6_PORT, PANDA_LCD_D6_PIN }, { PANDA_LCD_D7_PORT, PANDA_LCD_D7_PIN },
    };
    for (unsigned i = 0; i < sizeof pins / sizeof pins[0]; ++i) {
        Gpio_Init(pins[i].port, pins[i].pin, GPIO_OUTPUT, GPIO_PUSH_PULL);
        Gpio_WritePin(pins[i].port, pins[i].pin, LOW);
    }
}

/* Standard HD44780 4-bit start-up, one bounded action per step.
 * Return value = how long the caller must wait before the next step. */
uint8 Lcd_InitStep(uint8 Step)
{
    switch (Step) {
    case 0:  InitPins();                           return 20;  /* power-up time */
    case 1:  Gpio_WritePin(PANDA_LCD_RS_PORT, PANDA_LCD_RS_PIN, LOW);
             WriteNibble(0x3);                     return 5;
    case 2:  WriteNibble(0x3);                     return 1;
    case 3:  WriteNibble(0x3);                     return 1;
    case 4:  WriteNibble(0x2);                     return 1;   /* switch to 4-bit */
    case 5:  WriteByte(LOW, 0x28, 50);             return 1;   /* 2 lines, 5x8 */
    case 6:  WriteByte(LOW, 0x0C, 50);             return 1;   /* display on, cursor off */
    case 7:  WriteByte(LOW, 0x06, 50);             return 1;   /* increment */
    case 8:  WriteByte(LOW, 0x01, 50);             return 3;   /* clear (needs ~2 ms) */
    default:                                       return 0;
    }
}

void Lcd_WriteLine(uint8 Row, const char *Text16)
{
    WriteByte(LOW, (uint8)(0x80U | (Row == 0U ? 0x00U : 0x40U)), 50);
    uint8 i = 0;
    for (; i < 16U && Text16[i] != '\0'; ++i) WriteByte(HIGH, (uint8)Text16[i], 50);
    for (; i < 16U; ++i) WriteByte(HIGH, ' ', 50);
}
