/* Task 6 - LCD, every 250 ms, lowest priority. Reads the latest stored state;
* its slow bus access can delay nobody important. Also refreshes the stack
 * high-water diagnostics (cheap, low priority). */
#include "tasks.h"
#include "shared.h"
#include "thermal_cfg.h"
#include "snapshot_store.h"
#include "fmt.h"
#include "Lcd.h"

void LcdTask(void *arg)
{
    (void)arg;
    /* Start-up in bounded steps; waiting between them lets other tasks run. */
    for (uint8_t step = 0, wait; (wait = Lcd_InitStep(step)) != 0U; ++step) {
        vTaskDelay(pdMS_TO_TICKS(wait));
    }
    TickType_t lastWake = xTaskGetTickCount();
    for (;;) {
        (void)xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(LCD_PERIOD_MS));

        TempSnapshot s; ControlStatus c; SafetyStatus f;
        const bool have = Snapshot_Read(&s);
        Status_ReadControl(&c);
        Status_ReadSafety(&f);

        char l0[17], l1[17]; size_t n = 0;
        n = Fmt_Str(l0, 16, n, Mode_ShortName(Status_ComputeMode(&f, &c)));
        /* "AUTO CH3 45.0C": the channel that currently holds the maximum, then its value. */
        n = Fmt_Str(l0, 16, n, " CH");
        n = (have && s.max_channel != TH_NO_CHANNEL) ? Fmt_U32(l0, 16, n, s.max_channel)
                                                      : Fmt_Char(l0, 16, n, '-');
        n = Fmt_Char(l0, 16, n, ' ');
        n = (have && s.max_channel != TH_NO_CHANNEL) ? Fmt_Deci(l0, 16, n, s.max_temp)
                                                      : Fmt_Str(l0, 16, n, "--.-");
        n = Fmt_Char(l0, 16, n, 'C'); l0[n] = '\0';

        /* Line 2: demand actually applied (100 % in FAULT) and relay state. */
        n = 0;
        n = Fmt_Str(l1, 16, n, "Demand:");
        n = Fmt_U32(l1, 16, n, f.pwm_pct);
        n = Fmt_Str(l1, 16, n, "% R:");
        n = Fmt_Str(l1, 16, n, f.relay_on ? "ON" : "OFF"); l1[n] = '\0';

        Lcd_WriteLine(0, l0);
        Lcd_WriteLine(1, l1);
        Diag_UpdateStacks();
    }
}