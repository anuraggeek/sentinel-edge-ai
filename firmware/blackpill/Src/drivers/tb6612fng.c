/* src/drivers/tb6612fng.c */
#include "tb6612fng.h"
#include "io.h"
#include "pwm.h"

void tb6612fng_init(void)
{
    pwm_init();
    tb6612fng_stop();
}

void tb6612fng_set_mode(tb6612fng_e side, tb6612fng_mode_e mode)
{
    io_e in1 = (side == TB6612FNG_LEFT) ? IO_MOTORS_LEFT_IN1 : IO_MOTORS_RIGHT_IN1;
    io_e in2 = (side == TB6612FNG_LEFT) ? IO_MOTORS_LEFT_IN2 : IO_MOTORS_RIGHT_IN2;
    switch (mode) {
    case TB6612FNG_MODE_STOP:
        io_set_out(in1, IO_OUT_LOW);
        io_set_out(in2, IO_OUT_LOW);
        break;
    case TB6612FNG_MODE_FORWARD:
        io_set_out(in1, IO_OUT_HIGH);
        io_set_out(in2, IO_OUT_LOW);
        break;
    case TB6612FNG_MODE_REVERSE:
        io_set_out(in1, IO_OUT_LOW);
        io_set_out(in2, IO_OUT_HIGH);
        break;
    }
}

void tb6612fng_set_pwm(tb6612fng_e side, uint8_t duty_cycle)
{
    pwm_set_duty_cycle((side == TB6612FNG_LEFT) ? PWM_TB6612FNG_LEFT : PWM_TB6612FNG_RIGHT,
                       duty_cycle);
}

void tb6612fng_stop(void)
{
    tb6612fng_set_pwm(TB6612FNG_LEFT, 0);
    tb6612fng_set_pwm(TB6612FNG_RIGHT, 0);
    tb6612fng_set_mode(TB6612FNG_LEFT, TB6612FNG_MODE_STOP);
    tb6612fng_set_mode(TB6612FNG_RIGHT, TB6612FNG_MODE_STOP);
}
