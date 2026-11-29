/* src/drivers/mcu_init.h */
#ifndef MCU_INIT_H
#define MCU_INIT_H
#include <stdint.h>

void mcu_init(void);
uint32_t millis(void);
void busy_wait_ms(uint32_t ms);

#endif
