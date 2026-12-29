#ifndef I2C_H
#define I2C_H

#include "rcc.h"
#include "gpio.h"

#define I2C_CR1(base) (*(volatile uint32_t *)((base) + 0x00))
#define I2C_CR2(base) (*(volatile uint32_t *)((base) + 0x04))
#define I2C_DR(base) (*(volatile uint32_t *)((base) + 0x10))
#define I2C_SR1(base) (*(volatile uint32_t *)((base) + 0x14))
#define I2C_SR2(base) (*(volatile uint32_t *)((base) + 0x18))
#define I2C_CCR(base) (*(volatile uint32_t *)((base) + 0x1C))
#define I2C_TRISE(base) (*(volatile uint32_t *)((base) + 0x20))

typedef struct {
    uint32_t base;
    uint32_t scl_port;
    uint8_t scl_pin;
    uint32_t sda_port;
    uint8_t sda_pin;
    uint8_t mode; // 0 : slowmode, 1 : fastmode
} i2c_config_t;

void i2c_init(const i2c_config_t *i2c);
void i2c_read(const i2c_config_t *i2c, uint8_t *data, uint8_t addr, uint8_t size);
void i2c_write(const i2c_config_t *i2c, uint8_t *val, uint8_t addr, uint8_t size);
void i2c_write_reg(const i2c_config_t *i2c, uint8_t addr, uint8_t reg, const uint8_t *val,
                   uint8_t size);
void i2c_read_reg(const i2c_config_t *i2c, uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t size);

#endif