#include "Rcc.h"
#include "board.h"
#include "FreeRTOS.h"
#include "task.h"

/* Keep the two task handles and counters available in the debug ELF. */
static TaskHandle_t lowTask;
static TaskHandle_t highTask;

static void Red1BlinkTask(void *argument)
{
    TickType_t lastToggle = xTaskGetTickCount();

    for (;;) {
        const TickType_t now = xTaskGetTickCount();
        if ((now - lastToggle) >= pdMS_TO_TICKS(125U)) {
            lastToggle = now;
            Gpio_TogglePin(PANDA_RED1_PORT, PANDA_RED1_PIN);
        }
    }
}

static void Red2BlinkTask(void *argument)
{
    for (;;) {
        Gpio_TogglePin(PANDA_RED2_PORT, PANDA_RED2_PIN);
        vTaskDelay(pdMS_TO_TICKS(500U)); // non-blocking
    }
}

int main(void)
{
    Rcc_Init();
    SystemCoreClockUpdate();
    NVIC_SetPriorityGrouping(0U);
    Panda_DisableBuzzer();

    Rcc_Enable(RCC_GPIOA);
    Gpio_Init(PANDA_RED1_PORT, PANDA_RED1_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(PANDA_RED2_PORT, PANDA_RED2_PIN, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_WritePin(PANDA_RED1_PORT, PANDA_RED1_PIN, LOW);
    Gpio_WritePin(PANDA_RED2_PORT, PANDA_RED2_PIN, LOW);

    const BaseType_t lowCreated = xTaskCreate(Red1BlinkTask, "Red1Blink", 256U,
                                             NULL, tskIDLE_PRIORITY + 1U, &lowTask);
    const BaseType_t highCreated = xTaskCreate(Red2BlinkTask, "Red2Blink", 256U,
                                              NULL, tskIDLE_PRIORITY + 2U, &highTask);
    configASSERT(lowCreated == pdPASS && highCreated == pdPASS);
    vTaskStartScheduler();
    configASSERT(0);
    for (;;) {
    }
}

void vApplicationMallocFailedHook(void)
{
    configASSERT(0);
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    configASSERT(0);
}
