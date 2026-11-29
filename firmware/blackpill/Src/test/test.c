/* src/test/test.c */
#include "tb6612fng.h"
#include "mcu_init.h"
#include "io.h"
#include "uart.h"
#include "adc.h"
#include "ir_remote.h"
#include "vl53l0x.h"
#include "drive.h"
#include "assert_handler.h"

/* 1. Blink PC13 LED (Episode #24 [00:06:56]) */
void test_led(void)
{
    mcu_init();
    while (1) {
        io_set_out(IO_TEST_LED, IO_OUT_LOW); /* ON */
        busy_wait_ms(250);
        io_set_out(IO_TEST_LED, IO_OUT_HIGH); /* OFF */
        busy_wait_ms(250);
    }
}

/* 2. Verify UART Ring Buffer & Trace (Episode #24 [00:08:32]) */
void test_uart(void)
{
    mcu_init();
    uart_init();
    int count = 0;
    while (1) {
        uart_puts("STM32 BlackPill Nsumo UART Alive! Tick: ");
        uart_print_int(count++);
        uart_putchar('\n');
        busy_wait_ms(500);
    }
}

/* 3. Verify TSOP38238 NEC IR Remote Decoding (Episode #24 [00:09:39]) */
void test_ir_remote(void)
{
    mcu_init();
    uart_init();
    ir_remote_init();
    uart_puts("Press keys on your 38kHz NEC IR Remote...\n");
    while (1) {
        ir_cmd_e cmd = ir_remote_get_cmd();
        if (cmd != IR_CMD_NONE) {
            uart_puts("IR Command Hex Decoded: ");
            uart_print_int((int)cmd);
            uart_putchar('\n');
        }
    }
}

/* 4. Verify TB6612FNG + N20 Motors at Safe Duty Cycle (Episode #24 [00:10:44]) */
void test_tb6612fng(void)
{
    mcu_init();
    tb6612fng_init();
    while (1) {
        tb6612fng_set_mode(TB6612FNG_LEFT, TB6612FNG_MODE_FORWARD);
        tb6612fng_set_mode(TB6612FNG_RIGHT, TB6612FNG_MODE_FORWARD);
        tb6612fng_set_pwm(TB6612FNG_LEFT, 35);
        tb6612fng_set_pwm(TB6612FNG_RIGHT, 35);
        busy_wait_ms(2000);
        tb6612fng_stop();
        busy_wait_ms(1000);
        tb6612fng_set_mode(TB6612FNG_LEFT, TB6612FNG_MODE_REVERSE);
        tb6612fng_set_mode(TB6612FNG_RIGHT, TB6612FNG_MODE_REVERSE);
        tb6612fng_set_pwm(TB6612FNG_LEFT, 35);
        tb6612fng_set_pwm(TB6612FNG_RIGHT, 35);
        busy_wait_ms(2000);
        tb6612fng_stop();
        busy_wait_ms(1000);
    }
}

/* 5. Verify 4x TCRT5000 Line Sensors via Circular DMA (Episode #24 [00:13:03]) */
void test_adc_line(void)
{
    mcu_init();
    uart_init();
    adc_init();
    while (1) {
        adc_channel_values_t v;
        adc_get_channel_values(v);
        uart_puts("ADC [FL, FR, BL, BR]: ");
        for (int i = 0; i < 4; i++) {
            uart_print_int(v[i]);
            uart_putchar(' ');
        }
        uart_putchar('\n');
        busy_wait_ms(250);
    }
}

/* 6. Verify 3x VL53L0X ToF Laser Sensors + XSHUT Addressing (Episode #24 [00:16:34]) */
void test_vl53l0x(void)
{
    mcu_init();
    uart_init();
    bool ok = vl53l0x_init();
    ASSERT(ok);
    uart_puts("All 3 VL53L0X sensors initialized (0x30, 0x31, 0x32)!\n");
    while (1) {
        vl53l0x_ranges_t r;
        bool fresh = false;
        vl53l0x_read_range_multiple(r, &fresh);
        if (fresh) {
            uart_puts("ToF [Front, Left, Right] mm: ");
            uart_print_int(r[VL53L0X_IDX_FRONT]);
            uart_putchar(' ');
            uart_print_int(r[VL53L0X_IDX_LEFT]);
            uart_putchar(' ');
            uart_print_int(r[VL53L0X_IDX_RIGHT]);
            uart_putchar('\n');
        }
        busy_wait_ms(100);
    }
}

int main(void)
{
    test_led();
    return 0;
}
