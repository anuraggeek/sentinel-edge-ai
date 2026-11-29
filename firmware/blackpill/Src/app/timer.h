/* src/app/timer.h */
#ifndef TIMER_H
#define TIMER_H
#include <stdbool.h>
#include <stdint.h>
#include "drivers/mcu_init.h"

typedef uint32_t timer_t;

static inline void timer_start(timer_t *t, uint32_t timeout_ms)
{
    *t = millis() + timeout_ms;
    if (*t == 0U) {
        *t = 1U;
    }
}
static inline void timer_clear(timer_t *t)
{
    *t = 0U;
}
static inline bool timer_timed_out(const timer_t *t)
{
    return (*t != 0U) && ((int32_t)(millis() - *t) >= 0);
}

#endif
