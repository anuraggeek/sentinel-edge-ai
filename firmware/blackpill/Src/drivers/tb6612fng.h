/* src/drivers/tb6612fng.h */
#ifndef TB6612FNG_H
#define TB6612FNG_H
#include <stdint.h>

typedef enum {
    TB6612FNG_LEFT,
    TB6612FNG_RIGHT
} tb6612fng_e;
typedef enum {
    TB6612FNG_MODE_STOP,
    TB6612FNG_MODE_FORWARD,
    TB6612FNG_MODE_REVERSE,
} tb6612fng_mode_e;

void tb6612fng_init(void);
void tb6612fng_set_mode(tb6612fng_e side, tb6612fng_mode_e mode);
void tb6612fng_set_pwm(tb6612fng_e side, uint8_t duty_cycle);
void tb6612fng_stop(void);

#endif
