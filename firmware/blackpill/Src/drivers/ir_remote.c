/* src/drivers/ir_remote.c */
#include "ir_remote.h"
#include "stm32f411_regs.h"
#include "ring_buffer.h"
#include "defines.h"

static uint8_t cmd_storage[8];
static struct ring_buffer cmd_rb = { .buffer = cmd_storage, .elem_size = 1, .size = 8 };
static uint32_t rx_bits = 0;
static uint8_t bit_idx = 0;
static uint16_t last_capture = 0;

void TIM3_IRQHandler(void)
{
    if (TIM3->SR & (1U << 3)) { /* CC3IF falling edge capture on PB0 */
        uint16_t now = (uint16_t)TIM3->CCR3;
        uint16_t dt = now - last_capture; /* 1 tick = 10 us */
        last_capture = now;

        if (dt > 1250U && dt < 1450U) { /* 13.5 ms NEC Start pulse */
            rx_bits = 0;
            bit_idx = 0;
        } else if (dt > 90U && dt < 140U) { /* ~1.125 ms = Logic 0 */
            rx_bits <<= 1U;
            bit_idx++;
        } else if (dt > 190U && dt < 250U) { /* ~2.25 ms = Logic 1 */
            rx_bits = (rx_bits << 1U) | 1U;
            bit_idx++;
        }
        if (bit_idx == 32U) {
            uint8_t cmd = (uint8_t)((rx_bits >> 8U) & 0xFFU);
            ring_buffer_put(&cmd_rb, &cmd);
            bit_idx = 0;
        }
    }
    TIM3->SR = 0U;
}

void ir_remote_init(void)
{
    RCC->APB1ENR |= (1U << 1); /* TIM3 clock enable */
    TIM3->PSC = (SYSCLK_HZ / 100000UL) - 1U; /* 100 kHz = 10 us per tick */
    TIM3->ARR = 0xFFFFU;
    TIM3->CCMR2 = (1U << 0) | (3U << 4); /* CC3S=01 (TI3), input filter */
    TIM3->CCER = (1U << 9) | (1U << 8); /* CC3P=1 (Falling Edge), CC3E=1 */
    TIM3->DIER = (1U << 3); /* CC3IE enable */
    TIM3->CR1 = (1U << 0); /* CEN = 1 */
    NVIC_ISER[29 / 32] = (1U << (29 % 32));
}

ir_cmd_e ir_remote_get_cmd(void)
{
    if (ring_buffer_empty(&cmd_rb)) {
        return IR_CMD_NONE;
    }
    uint8_t cmd = IR_CMD_NONE;
    __disable_irq();
    ring_buffer_get(&cmd_rb, &cmd);
    __enable_irq();
    return (ir_cmd_e)cmd;
}
