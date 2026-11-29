/* src/drivers/mcu_init.c */
#include "mcu_init.h"
#include "stm32f411_regs.h"
#include "io.h"
#include "defines.h"

static volatile uint32_t g_ms_ticks = 0;

void SysTick_Handler(void)
{
    g_ms_ticks++;
}

uint32_t millis(void)
{
    return g_ms_ticks;
}

void busy_wait_ms(uint32_t ms)
{
    uint32_t start = millis();
    while ((millis() - start) < ms) { }
}

void mcu_init(void)
{
    /* Enable GPIOA, GPIOB, GPIOC clocks on AHB1 */
    RCC->AHB1ENR |= (1U << 0) | (1U << 1) | (1U << 2);
    /* Configure SysTick for 1ms interrupts at 16 MHz HSI */
    SYSTICK->LOAD = (SYSCLK_HZ / 1000U) - 1U;
    SYSTICK->VAL = 0U;
    SYSTICK->CTRL = (1U << 2) | (1U << 1) | (1U << 0); /* CLKSOURCE=CPU, TICKINT, ENABLE */
    io_init();
    __enable_irq();
}
