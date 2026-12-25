#include "stmpe811.h"

uint16_t stmpe811_read_chip_id(const i2c_config_t *i2c) {
    uint8_t buf[2];
    i2c_read_reg(i2c, STMPE811_ADDR, STMPE811_CHIP_ID, buf, 2);
    return (uint16_t)(((uint16_t)buf[0] << 8) | buf[1]);
}

void stmpe811_init(const i2c_config_t *i2c) {
    uint8_t val = 0b00001100;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_SYS_CTRL2, &val, 1);
    val = 0b00000000;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_TSC_CTRL, &val, 1);
    val = 0b00100010;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_TSC_CTRL, &val, 1);
    val = 0b10011010;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_TSC_CFG, &val, 1);
    val = 0x01;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_FIFO_TH, &val, 1);
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_FIFO_STA, &val, 1);
    val = 0x00;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_FIFO_STA, &val, 1);
    val = 0b00100011;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_TSC_CTRL, &val, 1);
}

int stmpe811_read(const i2c_config_t *i2c, uint16_t *data_x, uint16_t *data_y) {
    uint8_t size;
    i2c_read_reg(i2c, STMPE811_ADDR, STMPE811_FIFO_SIZE, &size, 1);
    if(size == 0)
        return -1;
    uint8_t buf[3];
    i2c_read_reg(i2c, STMPE811_ADDR, STMPE811_TSC_DATA, buf, 3);
    data_x[0] = ((uint16_t)buf[0] << 4) | ((buf[1] >> 4) & 0xF);
    data_y[0] = (((uint16_t)buf[1] & 0xF) << 8) | (buf[2]);
    return 0;
};

void stmpe811_reset_fifo(const i2c_config_t *i2c) {
    uint8_t val = 0x01;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_FIFO_STA, &val, 1);
    val = 0x00;
    i2c_write_reg(i2c, STMPE811_ADDR, STMPE811_FIFO_STA, &val, 1);
}
