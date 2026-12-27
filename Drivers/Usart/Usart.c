/* Adapted from stm32f4-sec8/Usart/Usart.c for STM32F1 USART1. */
#include "Usart.h"
#include "Usart_Private.h"
#include "Gpio.h"
#include "Rcc.h"

static Usart1_RxCallback RxCallback;

#define TX_RING_SIZE 128U /* power of two */
static volatile uint8  txRing[TX_RING_SIZE];
static volatile uint16 txHead; /* written by the producer task only */
static volatile uint16 txTail; /* written by the ISR only           */
static Usart1_TxEmptyCallback TxEmptyCallback;

void Usart1_Init(void)
{
    Rcc_Enable(RCC_GPIOA);
    Rcc_Enable(RCC_USART1);

    /* F1 default USART1 mapping: TX is AF output; RX is an input, no AF7. */
    Gpio_Init(GPIO_A, USART1_TX_PIN, GPIO_AF, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_A, USART1_RX_PIN, GPIO_INPUT, GPIO_PULL_UP);

    USART1->CR1 = 0U; /* Disable USART; 8 data bits, no parity or interrupts. */
    USART1->CR2 = 0U; /* Asynchronous mode, one stop bit. */
    USART1->CR3 = 0U; /* No hardware flow control or DMA. */

    /* Rcc_Init selects PCLK2 = 8 MHz. F103 oversampling is fixed at 16.
     * BRR encodes 16 * USARTDIV: round PCLK2 / baud to the nearest integer.
     * At 9600 baud this is 833 (0x341) at 8 MHz and 7500 (0x1D4C) at 72 MHz;
     * Rcc_GetPclk2Hz() reports whichever clock Rcc_Init* selected. */
    USART1->BRR = (Rcc_GetPclk2Hz() + USART1_BAUD_RATE / 2UL) / USART1_BAUD_RATE;

    /* Clear any old receive data/errors by reading SR followed by DR. */
    (void)USART1->SR;
    (void)USART1->DR;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void Usart1_EnableRxInterrupt(Usart1_RxCallback Callback, uint8 Priority)
{
    if (Callback == NULL) {
        return;
    }
    RxCallback = Callback;
    NVIC_SetPriority(USART1_IRQn, Priority);
    USART1->CR3 |= USART_CR3_EIE;
    USART1->CR1 |= USART_CR1_RXNEIE | USART_CR1_PEIE;
    NVIC_EnableIRQ(USART1_IRQn);
}

void USART1_IRQHandler(void)
{
    uint32 status = USART1->SR;
    uint32 errors = status & (USART1_RECEIVE_ERROR_FLAGS | USART_SR_ORE);
    if ((status & USART_SR_RXNE) != 0U || errors != 0U) {
        /* Reading SR then DR also clears receive and overrun error flags. */
        uint8 byte = (uint8)USART1->DR;
        if (RxCallback != NULL) {
            RxCallback(byte, errors != 0U ? TRUE : FALSE);
        }
    }

    if ((USART1->CR1 & USART_CR1_TXEIE) != 0U && (status & USART_SR_TXE) != 0U) {
        if (txHead != txTail) {
            USART1->DR = txRing[txTail];
            txTail = (uint16)((txTail + 1U) & (TX_RING_SIZE - 1U));
        } else {
            USART1->CR1 &= ~USART_CR1_TXEIE;
            if (TxEmptyCallback != NULL) {
                TxEmptyCallback();
            }
        }
    }
}

void Usart1_EnableTxInterrupt(Usart1_TxEmptyCallback Callback, uint8 Priority)
{
    TxEmptyCallback = Callback;
    NVIC_SetPriority(USART1_IRQn, Priority);
    NVIC_EnableIRQ(USART1_IRQn);
}

uint16 Usart1_TxFree(void)
{
    return (uint16)((txTail - txHead - 1U) & (TX_RING_SIZE - 1U));
}

uint16 Usart1_TxWrite(const uint8 *Data, uint16 Length)
{
    uint16 free = Usart1_TxFree();
    uint16 count = Length < free ? Length : free;
    uint16 head = txHead;
    for (uint16 i = 0U; i < count; ++i) {
        txRing[head] = Data[i];
        head = (uint16)((head + 1U) & (TX_RING_SIZE - 1U));
    }
    if (count != 0U) {
        /* Publish the new head and arm TXEIE without letting the ISR
         * interleave: otherwise it could see "empty", disable TXEIE after we
         * enabled it, and leave bytes stranded in the ring. */
        const uint32 primask = __get_PRIMASK();
        __disable_irq();
        txHead = head;
        USART1->CR1 |= USART_CR1_TXEIE;
        __set_PRIMASK(primask);
    }
    return count;
}

uint8 Usart1_TransmitByte(uint8 Byte)
{
    if ((USART1->SR & USART_SR_TXE) == 0U) {
        return Tx_NOK;
    }

    /* The SR read above followed by this DR write clears TC. */
    USART1->DR = Byte;
    while ((USART1->SR & USART_SR_TC) == 0U) { }
    return Tx_OK;
}

void Usart1_TransmitString(const char *Str)
{
    if (Str == NULL) {
        return;
    }

    while (*Str != '\0') {
        if (Usart1_TransmitByte((uint8)*Str) == Tx_OK) {
            ++Str;
        }
    }
}

uint8 Usart1_RecieveByte(void)
{
    while (1) {
        uint32 status = USART1->SR;
        if ((status & (USART_SR_RXNE | USART1_RECEIVE_ERROR_FLAGS | USART_SR_ORE)) != 0U) {
            /* SR then DR clears RXNE and error flags, including an overrun.
             * An overrun loses newer bytes; the pending byte can still be valid. */
            uint8 Byte = (uint8)USART1->DR;
            if ((status & USART_SR_RXNE) != 0U
                    && (status & USART1_RECEIVE_ERROR_FLAGS) == 0U) {
                return Byte;
            }
        }
    }
}
