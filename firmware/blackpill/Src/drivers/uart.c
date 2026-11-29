/* src/drivers/uart.c */
#include "uart.h"
#include "stm32f411_regs.h"
#include "ring_buffer.h"
#include "defines.h"

#define UART_BUF_SIZE (128U)
static uint8_t tx_storage[UART_BUF_SIZE];
static struct ring_buffer tx_rb = { .buffer = tx_storage, .elem_size = 1, .size = UART_BUF_SIZE };

void USART1_IRQHandler(void)
{
    if ((USART1->SR & (1U << 7)) && (USART1->CR1 & (1U << 7))) { /* TXE */
        if (!ring_buffer_empty(&tx_rb)) {
            uint8_t c;
            ring_buffer_get(&tx_rb, &c);
            USART1->DR = c;
        } else {
            USART1->CR1 &= ~(1U << 7); /* Disable TXEIE when buffer empty */
        }
    }
}

void uart_init(void)
{
    RCC->APB2ENR |= (1U << 4); /* Enable USART1 clock */
    /* 16 MHz / 115200 baud = 138.88 -> Mantissa=8, Frac=11 -> 0x08B */
    USART1->BRR = (SYSCLK_HZ + (115200U / 2U)) / 115200U;
    USART1->CR1 = (1U << 13) | (1U << 3); /* UE=1, TE=1 */
    NVIC_ISER[37 / 32] = (1U << (37 % 32));
}

void uart_putchar(char c)
{
    if (c == '\n') {
        uart_putchar('\r');
    }
    __disable_irq();
    bool tx_ongoing = (USART1->CR1 & (1U << 7)) != 0U;
    ring_buffer_put(&tx_rb, &c);
    if (!tx_ongoing) {
        USART1->CR1 |= (1U << 7);
    }
    __enable_irq();
}

void uart_puts(const char *s)
{
    while (*s) {
        uart_putchar(*s++);
    }
}

void uart_print_int(int val)
{
    char buf[12];
    int i = 0;
    if (val < 0) {
        uart_putchar('-');
        val = -val;
    }
    if (val == 0) {
        uart_putchar('0');
        return;
    }
    while (val > 0) {
        buf[i++] = (char)('0' + (val % 10));
        val /= 10;
    }
    while (i > 0) {
        uart_putchar(buf[--i]);
    }
}

void uart_trace_assert(const char *file, int line)
{
    const char *msg = "\r\n[ASSERT] ";
    while (*msg) {
        while (!(USART1->SR & (1U << 7))) { }
        USART1->DR = *msg++;
    }
    while (*file) {
        while (!(USART1->SR & (1U << 7))) { }
        USART1->DR = *file++;
    }
    while (!(USART1->SR & (1U << 7))) { }
    USART1->DR = ':';
    char lbuf[8];
    int idx = 0;
    while (line > 0 && idx < 7) {
        lbuf[idx++] = (char)('0' + (line % 10));
        line /= 10;
    }
    while (idx > 0) {
        while (!(USART1->SR & (1U << 7))) { }
        USART1->DR = lbuf[--idx];
    }
    while (!(USART1->SR & (1U << 7))) { }
    USART1->DR = '\r';
    while (!(USART1->SR & (1U << 7))) { }
    USART1->DR = '\n';
}
