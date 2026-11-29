/* src/common/assert_handler.c */
#include "common/assert_handler.h"
#include "common/defines.h"
#include "drivers/stm32f411_regs.h"
#include "drivers/tb6612fng.h"
#include "drivers/uart.h"

// Debug Halting Control and Status Register, bit 0 is set when a debugger is attached
#define DEBUG_DHCSR (*(volatile uint32_t *)0xE000EDF0UL)

/* Set up UART TX (PA9) from scratch, because the assert may fire before uart_init()
 * has been called. Without this the trace below would wait forever. */
static void assert_uart_init(void)
{
    RCC->AHB1ENR |= (1U << 0); /* GPIOA clock */
    RCC->APB2ENR |= (1U << 4); /* USART1 clock */
    GPIOA->MODER = (GPIOA->MODER & ~(3U << 18)) | (2U << 18); /* PA9 alternate function */
    GPIOA->AFR[1] = (GPIOA->AFR[1] & ~(0xFU << 4)) | (7U << 4); /* AF7 = USART1_TX */
    USART1->BRR = (SYSCLK_HZ + (115200U / 2U)) / 115200U;
    USART1->CR1 = (1U << 13) | (1U << 3); /* UE=1, TE=1, interrupts off */
}

void assert_handler(const char *file, int line)
{
    __disable_irq();
    tb6612fng_stop(); /* Immediately stop motors on fault! */
    if (DEBUG_DHCSR & 1U) {
        __asm volatile("bkpt #0"); /* Stop here when the ST-Link debugger is attached */
    }
    assert_uart_init();
    uart_trace_assert(file, line);
    RCC->AHB1ENR |= (1U << 2); /* Ensure GPIOC clock is enabled */
    GPIOC->MODER = (GPIOC->MODER & ~(3U << 26)) | (1U << 26);
    while (1) {
        GPIOC->ODR ^= (1U << 13); /* Rapidly blink PC13 LED on fault */
        for (volatile uint32_t i = 0; i < 250000; i++) { }
    }
}
