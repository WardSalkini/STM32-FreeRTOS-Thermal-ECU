#ifndef USART_H
#define USART_H

#include "Std_Types.h"

#define Tx_OK  0U
#define Tx_NOK 1U

/* Call Rcc_Init first. USART1 uses PA9 TX / PA10 RX, 9600 baud, 8N1.
 * Reception starts in polling mode; interrupt reception is optional. */
void Usart1_Init(void);

/* Called in USART1_IRQHandler. Error is TRUE if this byte/stream is damaged.
 * Use only ISR-safe operations in the callback. Create its buffer/queue first.
 * A callback using FreeRTOS FromISR APIs needs a permitted NVIC priority. */
typedef void (*Usart1_RxCallback)(uint8 Byte, boolean Error);
void Usart1_EnableRxInterrupt(Usart1_RxCallback Callback, uint8 Priority);

/* Returns Tx_NOK if TXE is not ready; Tx_OK after the byte has left the pin. */
uint8 Usart1_TransmitByte(uint8 Byte);
void Usart1_TransmitString(const char *Str);

/* Polling only: do not use together with interrupt reception.
 * Keep the section-8 spelling for compatibility. */
uint8 Usart1_RecieveByte(void);

/* ---- Task 3 addition: interrupt-driven transmit ------------------------
 * Usart1_TransmitByte() busy-waits ~1 ms per byte at 9600 baud, which would
 * burn about half a CPU on a 50-byte telemetry line. These calls only copy
 * into a 128-byte ring buffer and return; the TXE interrupt drains it.
 * Single producer task only. The callback runs in the ISR when the ring
 * becomes empty (use it with a FromISR notification). */
typedef void (*Usart1_TxEmptyCallback)(void);
void   Usart1_EnableTxInterrupt(Usart1_TxEmptyCallback Callback, uint8 Priority);
uint16 Usart1_TxWrite(const uint8 *Data, uint16 Length); /* returns bytes accepted */
uint16 Usart1_TxFree(void);

#endif
