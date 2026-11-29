/* Src/drivers/link_uart.c - interrupt-driven USART6 with RX and TX ring buffers */
#include "link_uart.h"
#include "stm32f411_regs.h"
#include "ring_buffer.h"
#include "defines.h"

#define LINK_BAUD (115200U)
#define LINK_BUF_SIZE (128U)
#define USART_SR_RXNE (1U << 5)
#define USART_SR_TXE (1U << 7)
#define USART_CR1_RXNEIE (1U << 5)
#define USART_CR1_TXEIE (1U << 7)
#define USART6_IRQN (71U)

static uint8_t rx_storage[LINK_BUF_SIZE];
static uint8_t tx_storage[LINK_BUF_SIZE];
static struct ring_buffer rx_rb = { .buffer = rx_storage, .elem_size = 1, .size = LINK_BUF_SIZE };
static struct ring_buffer tx_rb = { .buffer = tx_storage, .elem_size = 1, .size = LINK_BUF_SIZE };

void USART6_IRQHandler(void)
{
    if (USART6->SR & USART_SR_RXNE) {
        const uint8_t c = (uint8_t)USART6->DR;
        if (!ring_buffer_full(&rx_rb)) {
            ring_buffer_put(&rx_rb, &c);
        }
    }
    if ((USART6->SR & USART_SR_TXE) && (USART6->CR1 & USART_CR1_TXEIE)) {
        if (!ring_buffer_empty(&tx_rb)) {
            uint8_t c;
            ring_buffer_get(&tx_rb, &c);
            USART6->DR = c;
        } else {
            USART6->CR1 &= ~USART_CR1_TXEIE;
        }
    }
}

void link_uart_init(void)
{
    RCC->APB2ENR |= (1U << 5); /* USART6 clock */
    USART6->BRR = (SYSCLK_HZ + (LINK_BAUD / 2U)) / LINK_BAUD;
    USART6->CR1 = (1U << 13) | (1U << 3) | (1U << 2) | USART_CR1_RXNEIE; /* UE, TE, RE, RXNEIE */
    NVIC_ISER[USART6_IRQN / 32U] = (1U << (USART6_IRQN % 32U));
}

void link_uart_puts(const char *s)
{
    while (*s) {
        const uint8_t c = (uint8_t)*s++;
        while (ring_buffer_full(&tx_rb)) { }
        __disable_irq();
        ring_buffer_put(&tx_rb, &c);
        USART6->CR1 |= USART_CR1_TXEIE;
        __enable_irq();
    }
}

bool link_uart_getc(char *c)
{
    bool got = false;
    __disable_irq();
    if (!ring_buffer_empty(&rx_rb)) {
        uint8_t b;
        ring_buffer_get(&rx_rb, &b);
        *c = (char)b;
        got = true;
    }
    __enable_irq();
    return got;
}
