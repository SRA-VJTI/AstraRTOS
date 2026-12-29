#ifndef STMPE811_H
#define STMPE811_H

#include "i2c.h"

#define STMPE811_ADDR 0x41
#define STMPE811_CHIP_ID 0x00
#define STMPE811_SYS_CTRL1 0x03
#define STMPE811_SYS_CTRL2 0x04
#define STMPE811_TSC_CTRL 0x40
#define STMPE811_TSC_CFG 0x41
#define STMPE811_FIFO_TH 0x4A
#define STMPE811_FIFO_STA 0x4B
#define STMPE811_FIFO_SIZE 0x4C
#define STMPE811_TSC_DATA 0xD7

void stmpe811_init(const i2c_config_t *i2c);
uint16_t stmpe811_read_chip_id(const i2c_config_t *i2c);
int stmpe811_read(const i2c_config_t *i2c, uint16_t *data_x, uint16_t *data_y);
void stmpe811_reset_fifo(const i2c_config_t *i2c);

#endif