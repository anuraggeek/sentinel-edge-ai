/* src/drivers/io.h */
#ifndef IO_H
#define IO_H
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    IO_LINE_FRONT_LEFT, /* PA0 - ADC1_IN0 */
    IO_LINE_FRONT_RIGHT, /* PA1 - ADC1_IN1 */
    IO_LINE_BACK_LEFT, /* PA2 - ADC1_IN2 */
    IO_LINE_BACK_RIGHT, /* PA3 - ADC1_IN3 */
    IO_XSHUT_LEFT, /* PA4 - GPIO Out */
    IO_XSHUT_FRONT, /* PA5 - GPIO Out */
    IO_XSHUT_RIGHT, /* PA6 - GPIO Out */
    IO_TOF_INT_FRONT, /* PA7 - GPIO In  */
    IO_UART_TX, /* PA9 - USART1_TX */
    IO_UART_RX, /* PA10 - USART1_RX */
    IO_IR_REMOTE, /* PB0 - TIM3_CH3 */
    IO_I2C_SCL, /* PB6 - I2C1_SCL */
    IO_I2C_SDA, /* PB7 - I2C1_SDA */
    IO_PWM_MOTORS_LEFT, /* PB8 - TIM4_CH3 */
    IO_PWM_MOTORS_RIGHT, /* PB9 - TIM4_CH4 */
    IO_MOTORS_LEFT_IN1, /* PB12 - GPIO Out */
    IO_MOTORS_LEFT_IN2, /* PB13 - GPIO Out */
    IO_MOTORS_RIGHT_IN1, /* PB14 - GPIO Out */
    IO_MOTORS_RIGHT_IN2, /* PB15 - GPIO Out */
    IO_LINK_TX, /* PA11 - USART6_TX to ESP32 hub */
    IO_LINK_RX, /* PA12 - USART6_RX from ESP32 hub */
    IO_TEST_LED, /* PC13 - Onboard LED */
} io_e;

typedef enum {
    IO_OUT_LOW = 0,
    IO_OUT_HIGH = 1
} io_out_e;

void io_init(void);
void io_set_out(io_e io, io_out_e out);
bool io_get_in(io_e io);

#endif
