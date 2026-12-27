/* Thermal ECU - system start-up. Creates the 6 tasks (+ optional stress task),
 * the two queues, and starts the scheduler. All logic lives in the tasks. */
#include "Rcc.h"
#include "board.h"
#include "Adc.h"
#include "Usart.h"
#include "Dwt.h"
#include "FreeRTOS.h"
#include "task.h"
#include "tasks.h"
#include "shared.h"
#include "thermal_cfg.h"
#include "config_mgr.h"
#include "outputs.h"

static void Create(TaskFunction_t fn, const char *name, uint16_t stack, UBaseType_t prio, TaskId id)
{
    const BaseType_t ok = xTaskCreate(fn, name, stack, NULL, prio, &g_task[id]);
    configASSERT(ok == pdPASS);
}

int main(void)
{
    g_diag.pll_72mhz_ok = Rcc_InitPll72();   /* falls back to 8 MHz HSI if no HSE */
    SystemCoreClockUpdate();
    NVIC_SetPriorityGrouping(0U);
    Dwt_Init();

    Panda_DisableBuzzer();
    Outputs_Init();
    Adc1_Init();
    Usart1_Init();
    Config_Init();

    UartCommand_PrepareRx();
    UartTx_PrepareQueue();

    Create(ActuatorTask,   "Actuator", STACK_ACTUATOR, PRIO_ACTUATOR, TID_ACTUATOR);
    Create(UartCommandTask,"UartCmd",  STACK_UART_CMD, PRIO_UART_CMD, TID_UART_CMD);
    Create(AcquisitionTask,"Acquire",  STACK_ACQ,      PRIO_ACQ,      TID_ACQ);
    Create(ControlTask,    "Control",  STACK_CTL,      PRIO_CTL,      TID_CTL);
    Create(UartTxTask,     "UartTx",   STACK_UART_TX,  PRIO_UART_TX,  TID_UART_TX);
    Create(LcdTask,        "Lcd",      STACK_LCD,      PRIO_LCD,      TID_LCD);
#if THERMAL_STRESS_TASK
    Create(StressTask,     "Stress",   STACK_STRESS,   PRIO_STRESS,   TID_STRESS);
#endif

    vTaskStartScheduler();
    configASSERT(0);
    for (;;) { }
}

void vApplicationMallocFailedHook(void) { configASSERT(0); }
void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    (void)task; (void)taskName;
    configASSERT(0);
}
