#include "i2c.h"

#define APB1_FREQ rcc_get_apb1_freq()

void i2c_init(const i2c_config_t *i2c) {
    rcc_enable_i2c(i2c->base);
    gpio_config_t gpio = {
        .mode = GPIO_MODE_AF, .af = 4, .otype = GPIO_OTYPE_OD, .pull = GPIO_PULL_UP};
    gpio_init(i2c->sda_port, i2c->sda_pin, &gpio);
    gpio_init(i2c->scl_port, i2c->scl_pin, &gpio);
    // reset
    I2C_CR1(i2c->base) |= (1U << 15);
    I2C_CR1(i2c->base) &= ~(1U << 15);
    // peripheral disable
    I2C_CR1(i2c->base) &= ~(0b1 << 0);
    uint8_t freq = (APB1_FREQ) / 1000000;
    I2C_CR2(i2c->base) |= ((freq & 0x3F) << 0);
    if(i2c->mode == 0) {
        uint16_t ccr = ((APB1_FREQ) / (2 * 100000));
        I2C_CCR(i2c->base) |= ((ccr & 0xFFF) << 0);
        // trise
        uint8_t trise = ((freq) + 1);
        I2C_TRISE(i2c->base) |= ((trise & 0x3F) << 0);
    }
    else if(i2c->mode == 1) {
        // fast mode, duty bit = 0
        I2C_CCR(i2c->base) |= (0b1 << 15);
        uint16_t ccr = ((APB1_FREQ) / (3 * 400000)) + 1;
        I2C_CCR(i2c->base) |= ((ccr & 0xFFF) << 0);
        // trise
        uint8_t trise = ((freq * 300) / 1000) + 1;
        I2C_TRISE(i2c->base) |= ((trise & 0x3F) << 0);
    }
    // peri enable in cr1
    I2C_CR1(i2c->base) |= (0b1 << 0);
}

void i2c_read(const i2c_config_t *i2c, uint8_t *data, uint8_t addr, uint8_t size) {
    // set start bit
    I2C_CR1(i2c->base) |= (0b1 << 8);
    // read status to check if hw set sb bit
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 0)) {
            break;
        }
    }
    // set ack bit
    if(size > 1) {
        I2C_CR1(i2c->base) |= (0b1 << 10);
    }
    // write to dr register
    uint8_t addr_write = ((addr & 0x7F) << 1) | (0b1);
    I2C_DR(i2c->base) = (addr_write & 0xFF);
    // check addr bit
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 1)) {
            break;
        }
    }
    // read sr2
    (void)I2C_SR2(i2c->base);
    if(size == 0)
        I2C_CR1(i2c->base) |= (0b1 << 9);
    if(size < 2) {
        I2C_CR1(i2c->base) |= (0b1 << 9);
    }
    // check rxne bit, if set dr holds the data
    for(int i = 0; i < size; i++) {
        while(1) {
            if(I2C_SR1(i2c->base) & (0b1 << 6)) {
                break;
            }
        }
        data[i] = I2C_DR(i2c->base) & 0xFF;
        if(i == size - 2) {
            I2C_CR1(i2c->base) &= ~(0b1 << 10);
            I2C_CR1(i2c->base) |= (0b1 << 9);
        }
    }
}

void i2c_write(const i2c_config_t *i2c, uint8_t *val, uint8_t addr, uint8_t size) {
    // set start bit
    I2C_CR1(i2c->base) |= (0b1 << 8);
    // read status to check if hw set sb bit
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 0)) {
            break;
        }
    }
    // write to dr register
    uint8_t addr_write = ((addr & 0x7F) << 1) | (0b0);
    I2C_DR(i2c->base) = (addr_write & 0xFF);
    // check addr bit
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 1)) {
            break;
        }
    }
    // read sr2
    (void)I2C_SR2(i2c->base);
    if(size == 0)
        I2C_CR1(i2c->base) |= (0b1 << 9);
    // fill dr with next byte
    uint8_t data;
    for(int i = 0; i < size; i++) {
        while(1) {
            if(I2C_SR1(i2c->base) & (0b1 << 7)) {
                break;
            }
        }
        data = val[i];
        I2C_DR(i2c->base) = (data & 0xFF);
    }
    // txe wait
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 7)) {
            break;
        }
    }
    // btf wait
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 2)) {
            break;
        }
    }
    // send stop bit
    I2C_CR1(i2c->base) |= (0b1 << 9);
}

void i2c_write_reg(const i2c_config_t *i2c, uint8_t addr, uint8_t reg, const uint8_t *val,
                   uint8_t size) {
    uint8_t buf[size + 1];
    buf[0] = reg;
    for(uint8_t i = 0; i < size; i++) {
        buf[i + 1] = val[i];
    }
    i2c_write(i2c, buf, addr, (uint8_t)(size + 1));
}

void i2c_read_reg(const i2c_config_t *i2c, uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t size) {
    // set start
    I2C_CR1(i2c->base) |= (0b1 << 8);
    // read status to check if hw set sb bit
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 0)) {
            break;
        }
    }
    // write to dr register
    uint8_t addr_write = ((addr & 0x7F) << 1) | (0b0);
    I2C_DR(i2c->base) = (addr_write & 0xFF);
    // check addr bit
    while(1) {
        if(I2C_SR1(i2c->base) & (0b1 << 1)) {
            break;
        }
    }
    // read sr2
    (void)I2C_SR2(i2c->base);
    // send register address
    while(1) {
        if((I2C_SR1(i2c->base) & (0b1 << 7))) {
            break;
        }
    }
    I2C_DR(i2c->base) = (reg & 0xFF);
    while(1) {
        if((I2C_SR1(i2c->base) & (0b1 << 2))) {
            break;
        }
    }
    // repeated start
    i2c_read(i2c, buf, addr, size);
}
