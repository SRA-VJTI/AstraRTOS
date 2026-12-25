#ifndef DAC_H
#define DAC_H

#include "rcc.h"

#define DAC_CR (*(volatile uint32_t *)((DAC_BASE) + 0x00))
#define DAC_SWTRIGR (*(volatile uint32_t *)((DAC_BASE) + 0X04))
#define DAC_DHR12R1 (*(volatile uint32_t *)((DAC_BASE) + 0x08))
#define DAC_DHR12R2 (*(volatile uint32_t *)((DAC_BASE) + 0x14))
#define DAC_DHR12RD (*(volatile uint32_t *)((DAC_BASE) + 0x020))
#define DAC_SR (*(volatile uint32_t *)((DAC_BASE) + 0x34))

typedef enum {
    WAVE_DIABLED,
    WAVE_NOISE,
    WAVE_TRIANGULAR
} dac_wave_t;

typedef struct {
    uint8_t channel;
    uint32_t gpio_port;
    uint8_t gpio_pin;
    uint8_t enable_dma;
    uint8_t ten;
    uint8_t tsel;
    uint8_t wave;
    uint8_t mamps; // ranges from 1 - 11
} dac_config_t;

typedef struct {
    uint32_t timer;
    uint16_t prescaler;
    uint32_t arr;
} dac_timer_config_t;

void dac_init(const dac_config_t *dac);
void dac_write(const dac_config_t *dac, uint16_t val);
void dac_write_dual(uint16_t val1, uint16_t val2);
void dac_timer_init(const dac_config_t *dac, const dac_timer_config_t *tcnfg, uint8_t size);
void dac_start_timer(const dac_timer_config_t *tcnfg);

#endif