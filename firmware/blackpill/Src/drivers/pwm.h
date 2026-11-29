/* src/drivers/pwm.h */
#ifndef PWM_H
#define PWM_H
#include <stdint.h>

typedef enum {
    PWM_TB6612FNG_LEFT,
    PWM_TB6612FNG_RIGHT
} pwm_e;

void pwm_init(void);
void pwm_set_duty_cycle(pwm_e ch, uint8_t duty_cycle_percent);

#endif
