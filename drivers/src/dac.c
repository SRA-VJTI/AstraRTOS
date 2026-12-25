#include "dac.h"
#include "gpio.h"
#include "pwm.h"

void dac_init(const dac_config_t *dac) {
    rcc_enable_dac();
    gpio_config_t gpio = {.mode = GPIO_MODE_ANALOG, .pull = GPIO_PULL_NONE};
    gpio_init(dac->gpio_port, dac->gpio_pin, &gpio);
    if(dac->channel == 1) {
        DAC_CR &= ~(0x3FFF << 0);
        if(dac->enable_dma) {
            DAC_CR |= (0b1 << 12);
        }
        // wave select
        DAC_CR |= (dac->wave << 6);
        if(dac->wave != 0) {
            DAC_CR |= ((dac->mamps & 0xF) << 8);
        }
        DAC_CR |= (dac->ten << 2);
        DAC_CR |= (dac->tsel << 3);
        // dac enable
        DAC_CR |= (0b1 << 0);
    }
    else if(dac->channel == 2) {
        DAC_CR &= ~(0x3FFF << 0);
        if(dac->enable_dma) {
            DAC_CR |= (0b1 << 28);
        }
        // wave select
        DAC_CR |= (dac->wave << 22);
        if(dac->wave != 0) {
            DAC_CR |= ((dac->mamps & 0xF) << 24);
        }
        DAC_CR |= (dac->ten << 18);
        DAC_CR |= (dac->tsel << 19);
        // dac enable
        DAC_CR |= (0b1 << 16);
    }
}

void dac_write(const dac_config_t *dac, uint16_t val) {
    if(dac->channel == 1) {
        DAC_DHR12R1 = ((val & 0x0FFF));
        DAC_SWTRIGR = 0x01;
    }
    else if(dac->channel == 2) {
        DAC_DHR12R2 = ((val & 0x0FFF));
        DAC_SWTRIGR = 0x02;
    }
}

void dac_write_dual(uint16_t val1, uint16_t val2) {
    DAC_DHR12RD = ((val2 & 0x0FFF) << 16) | (val1 & 0x0FFF);
    DAC_SWTRIGR = 0x03;
}

void dac_timer_init(const dac_config_t *dac, const dac_timer_config_t *tcnfg, uint8_t size) {
    rcc_enable_timer(tcnfg->timer);
    TIM_PSC(tcnfg->timer) = (tcnfg->prescaler & 0xFFFF);
    TIM_ARR(tcnfg->timer) = (tcnfg->arr);
    // buffer the arr bit
    TIM_CR1(tcnfg->timer) |= (0b1 << 7);
    TIM_CR1(tcnfg->timer) |= (0b1 << 2);
    // trgo when cnt reaches arr and resets (update event)
    TIM_CR2(tcnfg->timer) &= ~(0b111 << 4);
    TIM_CR2(tcnfg->timer) |= (0b010 << 4);
    TIM_EGR(tcnfg->timer) = (1U << 0);
    for(int i = 0; i < size; i++) {
        dac_config_t conf = dac[i];
        dac_init(&conf);
    }
}

void dac_start_timer(const dac_timer_config_t *tcnfg) {
    TIM_CR1(tcnfg->timer) |= (0b1 << 0);
}