/* src/drivers/io.c */
#include "io.h"
#include "stm32f411_regs.h"

struct io_pin_map
{
    GPIO_TypeDef *port;
    uint8_t pin;
    uint8_t mode; /* 0:In, 1:Out, 2:AF, 3:Analog */
    uint8_t otype; /* 0:Push-Pull, 1:Open-Drain */
    uint8_t pupd; /* 0:None, 1:Pull-Up, 2:Pull-Down */
    uint8_t af; /* Alternate Function 0..15 */
};

static const struct io_pin_map pin_map[] = {
    [IO_LINE_FRONT_LEFT] = { GPIOA, 0, 3, 0, 0, 0 },
    [IO_LINE_FRONT_RIGHT] = { GPIOA, 1, 3, 0, 0, 0 },
    [IO_LINE_BACK_LEFT] = { GPIOA, 2, 3, 0, 0, 0 },
    [IO_LINE_BACK_RIGHT] = { GPIOA, 3, 3, 0, 0, 0 },
    [IO_XSHUT_LEFT] = { GPIOA, 4, 1, 0, 0, 0 },
    [IO_XSHUT_FRONT] = { GPIOA, 5, 1, 0, 0, 0 },
    [IO_XSHUT_RIGHT] = { GPIOA, 6, 1, 0, 0, 0 },
    [IO_TOF_INT_FRONT] = { GPIOA, 7, 0, 0, 1, 0 },
    [IO_UART_TX] = { GPIOA, 9, 2, 0, 1, 7 },
    [IO_UART_RX] = { GPIOA, 10, 2, 0, 1, 7 },
    [IO_IR_REMOTE] = { GPIOB, 0, 2, 0, 1, 2 },
    [IO_I2C_SCL] = { GPIOB, 6, 2, 1, 1, 4 },
    [IO_I2C_SDA] = { GPIOB, 7, 2, 1, 1, 4 },
    [IO_PWM_MOTORS_LEFT] = { GPIOB, 8, 2, 0, 0, 2 },
    [IO_PWM_MOTORS_RIGHT] = { GPIOB, 9, 2, 0, 0, 2 },
    [IO_MOTORS_LEFT_IN1] = { GPIOB, 12, 1, 0, 0, 0 },
    [IO_MOTORS_LEFT_IN2] = { GPIOB, 13, 1, 0, 0, 0 },
    [IO_MOTORS_RIGHT_IN1] = { GPIOB, 14, 1, 0, 0, 0 },
    [IO_MOTORS_RIGHT_IN2] = { GPIOB, 15, 1, 0, 0, 0 },
    [IO_LINK_TX] = { GPIOA, 11, 2, 0, 1, 8 },
    [IO_LINK_RX] = { GPIOA, 12, 2, 0, 1, 8 },
    [IO_TEST_LED] = { GPIOC, 13, 1, 0, 0, 0 },
};

void io_init(void)
{
    for (unsigned i = 0; i < sizeof(pin_map) / sizeof(pin_map[0]); i++) {
        GPIO_TypeDef *p = pin_map[i].port;
        uint8_t pin = pin_map[i].pin;
        p->MODER = (p->MODER & ~(3U << (pin * 2U))) | ((uint32_t)pin_map[i].mode << (pin * 2U));
        p->OTYPER = (p->OTYPER & ~(1U << pin)) | ((uint32_t)pin_map[i].otype << pin);
        p->OSPEEDR |= (2U << (pin * 2U)); /* Fast speed */
        p->PUPDR = (p->PUPDR & ~(3U << (pin * 2U))) | ((uint32_t)pin_map[i].pupd << (pin * 2U));
        uint8_t af_idx = pin >> 3U;
        uint8_t af_shf = (pin & 7U) * 4U;
        p->AFR[af_idx] = (p->AFR[af_idx] & ~(0xFU << af_shf)) | ((uint32_t)pin_map[i].af << af_shf);
    }
    io_set_out(IO_TEST_LED, IO_OUT_HIGH); /* PC13 is active-low: start OFF */
}

void io_set_out(io_e io, io_out_e out)
{
    GPIO_TypeDef *p = pin_map[io].port;
    uint8_t pin = pin_map[io].pin;
    if (out == IO_OUT_HIGH) {
        p->BSRR = (1U << pin);
    } else {
        p->BSRR = (1U << (pin + 16U));
    }
}

bool io_get_in(io_e io)
{
    return (pin_map[io].port->IDR & (1U << pin_map[io].pin)) != 0U;
}
