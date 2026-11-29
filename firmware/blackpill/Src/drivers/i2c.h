/* src/drivers/i2c.h */
#ifndef I2C_H
#define I2C_H
#include <stdbool.h>
#include <stdint.h>

void i2c_init(void);
void i2c_set_slave_address(uint8_t addr_7bit);
bool i2c_write_reg8(uint8_t reg, uint8_t val);
bool i2c_read_reg8(uint8_t reg, uint8_t *val);
bool i2c_read_reg16(uint8_t reg, uint16_t *val);

#endif
