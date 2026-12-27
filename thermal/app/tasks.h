#ifndef TASKS_H
#define TASKS_H
#include "FreeRTOS.h"
#include "queue.h"
void AcquisitionTask(void *arg);
void ControlTask(void *arg);
void ActuatorTask(void *arg);
void UartCommandTask(void *arg);
void UartTxTask(void *arg);
void LcdTask(void *arg);
void StressTask(void *arg);

/* Called from main() before the scheduler starts: create queues and hook ISRs. */
void UartCommand_PrepareRx(void);
void UartTx_PrepareQueue(void);
void AlarmBlocking_Run(void);   /* ONLY for the ALARM_IMPL_BLOCKING baseline */
#endif
