/* src/drivers/i2c.c */
#include "i2c.h"
#include "stm32f411_regs.h"

static uint8_t current_addr_8bit = (0x29U << 1U);

static bool wait_flag(__IO uint32_t *reg, uint32_t mask, bool set)
{
    for (uint32_t timeout = 50000U; timeout > 0; timeout--) {
        if (((*reg & mask) != 0U) == set) {
            return true;
        }
    }
    return false;
}

void i2c_init(void)
{
    RCC->APB1ENR |= (1U << 21); /* I2C1 clock enable */
    I2C1->CR1 |= (1U << 15); /* Software reset I2C1 */
    I2C1->CR1 &= ~(1U << 15);
    I2C1->CR2 = 16U; /* 16 MHz APB1 frequency */
    I2C1->CCR = 80U; /* 100 kHz Standard Mode I2C */
    I2C1->TRISE = 17U;
    I2C1->CR1 = (1U << 0); /* PE = 1 */
}

void i2c_set_slave_address(uint8_t addr_7bit)
{
    current_addr_8bit = (uint8_t)(addr_7bit << 1U); /* STM32 expects left-shifted 7-bit address */
}

bool i2c_write_reg8(uint8_t reg, uint8_t val)
{
    if (!wait_flag(&I2C1->SR2, (1U << 1), false)) {
        return false;
    } /* Wait BUSY == 0 */
    I2C1->CR1 |= (1U << 8); /* START */
    if (!wait_flag(&I2C1->SR1, (1U << 0), true)) {
        return false;
    } /* SB */
    I2C1->DR = current_addr_8bit;
    if (!wait_flag(&I2C1->SR1, (1U << 1), true)) {
        I2C1->CR1 |= (1U << 9);
        return false;
    } /* ADDR */
    (void)I2C1->SR2;
    I2C1->DR = reg;
    if (!wait_flag(&I2C1->SR1, (1U << 7), true)) {
        return false;
    } /* TXE */
    I2C1->DR = val;
    if (!wait_flag(&I2C1->SR1, (1U << 2), true)) {
        return false;
    } /* BTF */
    I2C1->CR1 |= (1U << 9); /* STOP */
    return true;
}

bool i2c_read_reg8(uint8_t reg, uint8_t *val)
{
    if (!wait_flag(&I2C1->SR2, (1U << 1), false)) {
        return false;
    }
    I2C1->CR1 |= (1U << 8);
    if (!wait_flag(&I2C1->SR1, (1U << 0), true)) {
        return false;
    }
    I2C1->DR = current_addr_8bit;
    if (!wait_flag(&I2C1->SR1, (1U << 1), true)) {
        I2C1->CR1 |= (1U << 9);
        return false;
    }
    (void)I2C1->SR2;
    I2C1->DR = reg;
    if (!wait_flag(&I2C1->SR1, (1U << 2), true)) {
        return false;
    }
    I2C1->CR1 |= (1U << 8); /* Repeated START */
    if (!wait_flag(&I2C1->SR1, (1U << 0), true)) {
        return false;
    }
    I2C1->DR = current_addr_8bit | 1U;
    I2C1->CR1 &= ~(1U << 10); /* ACK = 0 for single byte */
    if (!wait_flag(&I2C1->SR1, (1U << 1), true)) {
        I2C1->CR1 |= (1U << 9);
        return false;
    }
    (void)I2C1->SR2;
    I2C1->CR1 |= (1U << 9); /* STOP */
    if (!wait_flag(&I2C1->SR1, (1U << 6), true)) {
        return false;
    } /* RXNE */
    *val = (uint8_t)I2C1->DR;
    return true;
}

bool i2c_read_reg16(uint8_t reg, uint16_t *val)
{
    uint8_t hi = 0, lo = 0;
    if (!i2c_read_reg8(reg, &hi)) {
        return false;
    }
    if (!i2c_read_reg8(reg + 1U, &lo)) {
        return false;
    }
    *val = ((uint16_t)hi << 8U) | lo;
    return true;
}
