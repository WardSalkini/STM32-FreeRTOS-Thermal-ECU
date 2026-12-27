#ifndef LCD_H
#define LCD_H
#include "Std_Types.h"
/* HD44780 16x2, 4-bit write-only interface (RW tied low). Pins come from board.h.
 *
 * No long busy waits: initialisation is a list of steps. Call Lcd_InitStep(i)
 * for i = 0,1,2,... and wait the returned number of milliseconds (with
 * vTaskDelay, so other tasks run) before the next step. It returns 0 when the
 * display is ready. Each step itself only does 1..2 bus writes (< 100 us).
 * Lcd_WriteLine() needs ~1 ms per line of short (<= 50 us) hardware settle waits. */
uint8 Lcd_InitStep(uint8 Step);                       /* returns ms to wait; 0 = done */
void  Lcd_WriteLine(uint8 Row, const char *Text16);   /* pads/truncates to 16 */
#endif
