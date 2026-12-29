#ifndef ADC_H
#define ADC_H

#include "rcc.h"
#include "gpio.h"
#include "pwm.h"

#define ADC_COMMON_BASE (ADC1_BASE + 0x300)

#define ADC_SR(base) (*(volatile uint32_t *)(base + 0x00))
#define ADC_CR1(base) (*(volatile uint32_t *)(base + 0x04))
#define ADC_CR2(base) (*(volatile uint32_t *)(base + 0x08))
#define ADC_SMPR1(base) (*(volatile uint32_t *)(base + 0x0C))
#define ADC_SMPR2(base) (*(volatile uint32_t *)(base + 0x10))
#define ADC_SQR1(base) (*(volatile uint32_t *)(base + 0x2C))
#define ADC_SQR2(base) (*(volatile uint32_t *)(base + 0x30))
#define ADC_SQR3(base) (*(volatile uint32_t *)(base + 0x34))
#define ADC_DR(base) (*(volatile uint32_t *)(base + 0x04C))

// common registers
#define ADC_CCR (*(volatile uint32_t *)(ADC_COMMON_BASE + 0x04))

typedef enum {
    ADC_SMP_3_CYCLES,
    ADC_SMP_15_CYCLES,
    ADC_SMP_28_CYCLES,
    ADC_SMP_56_CYCLES,
    ADC_SMP_84_CYCLES,
    ADC_SMP_112_CYCLES,
    ADC_SMP_144_CYCLES,
    ADC_SMP_480_CYCLES
} adc_smp_t;

typedef struct {
    uint32_t base;
    uint8_t channel;
    uint32_t gpio_port;
    uint8_t gpio_pin;
    adc_smp_t sampling_cycles;
    uint8_t enable_dma;
    uint8_t continous;
} adc_config_t;

typedef struct {
    uint32_t timer_base;
    uint16_t prescaler;
    uint32_t arr;

} adc_timer_config_t;

void adc_init(uint32_t base);
void adc_config_channel(const adc_config_t *cnfg);
void adc_swstart(const adc_config_t *cnfg);
uint16_t adc_read(const adc_config_t *cnfg);
void adc_config_scan(const adc_config_t *cnfgs, uint8_t size);
int adc_read_scan(const adc_config_t *cnfgs, uint8_t size, uint16_t *readings);
void adc_temperature_en(void);
void adc_timer_init(const adc_config_t *cnfgs, const adc_timer_config_t *tcnfg);
void adc_timer_start(const adc_timer_config_t *tcnfg);

#endif
