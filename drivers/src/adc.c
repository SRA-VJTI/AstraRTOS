#include "adc.h"

void adc_init(uint32_t base) {
    // enable clock for adc on apb2
    rcc_enable_adc(base);
    // prescaler for adcclk (freq of apb2/ 4)
    // 00-> 2, 01-> 4, 10-> 6 and 11-> 8
    ADC_CCR &= ~(0b11 << 16);
    ADC_CCR |= (0b01 << 16);
    // enalbe adc
    ADC_CR2(base) |= (1 << 0);
}

void adc_config_channel(const adc_config_t *cnfg) {
    // set the gpio pin in analog mode
    gpio_config_t adc_gpio = {.mode = GPIO_MODE_ANALOG, .pull = GPIO_PULL_NONE};
    gpio_init(cnfg->gpio_port, cnfg->gpio_pin, &adc_gpio);
    // clear scan mode
    ADC_CR1(cnfg->base) &= ~(0b1 << 8);
    // set cont bit
    if(cnfg->continous) {
        ADC_CR2(cnfg->base) |= (0b1 << 1);
    }
    else {
        ADC_CR2(cnfg->base) &= ~(0b1 << 1);
    }
    // set dma
    if(cnfg->enable_dma) {
        ADC_CR2(cnfg->base) |= (0b1 << 8);
        if(cnfg->continous)
            ADC_CR2(cnfg->base) |= (0b1 << 9);
        else
            ADC_CR2(cnfg->base) &= ~(0b1 << 9);
    }
    else {
        ADC_CR2(cnfg->base) &= ~(0b1 << 8);
    }
    // length of sequence 1
    ADC_SQR1(cnfg->base) &= ~(0b1111 << 20);
    // first sequence with channel number
    ADC_SQR3(cnfg->base) &= ~(0b11111 << 0);
    ADC_SQR3(cnfg->base) |= (cnfg->channel << 0);
    if(cnfg->channel < 10) {
        ADC_SMPR2(cnfg->base) &= ~(0b111 << (cnfg->channel * 3));
        ADC_SMPR2(cnfg->base) |= (cnfg->sampling_cycles << (cnfg->channel * 3));
    }
    else {
        ADC_SMPR1(cnfg->base) &= ~(0b111 << ((cnfg->channel) % 10) * 3);
        ADC_SMPR1(cnfg->base) |= (cnfg->sampling_cycles << ((cnfg->channel) % 10) * 3);
    }
}

void adc_swstart(const adc_config_t *cnfg) {
    ADC_CR2(cnfg->base) |= (0b1 << 30);
}

uint16_t adc_read(const adc_config_t *cnfg) {
    // swstart bit set
    adc_swstart(cnfg);
    while(1) {
        // poll untill eoc is set
        if(ADC_SR(cnfg->base) & (0b1 << 1)) {
            break;
        }
    }
    uint16_t result = ADC_DR(cnfg->base) & 0x0FFF;
    return result;
}

void adc_config_scan(const adc_config_t *cnfgs, uint8_t size) {
    if(size > 16)
        return;
    gpio_config_t gpio = {.mode = GPIO_MODE_ANALOG, .pull = GPIO_PULL_NONE};
    // set the scan bit
    ADC_CR1(cnfgs->base) |= (1 << 8);
    // eoc at end of each channels conversion
    ADC_CR2(cnfgs->base) |= (1 << 10);
    // set continous
    if(cnfgs->continous) {
        ADC_CR2(cnfgs->base) |= (0b1 << 1);
    }
    else {
        ADC_CR2(cnfgs->base) &= ~(0b1 << 1);
    }
    // set dma
    if(cnfgs->enable_dma) {
        ADC_CR2(cnfgs->base) |= (0b1 << 8);
        ADC_CR2(cnfgs->base) |= (0b1 << 9);
    }
    else {
        ADC_CR2(cnfgs->base) &= ~(0b1 << 8);
        ADC_CR2(cnfgs->base) &= ~(0b1 << 9);
    }
    // length of sequence
    ADC_SQR1(cnfgs->base) &= ~(0b1111 << 20);
    ADC_SQR1(cnfgs->base) |= (((size - 1) & 0b1111) << 20);
    for(int i = 0; i < size; i++) {
        adc_config_t conf = cnfgs[i];
        gpio_init(conf.gpio_port, conf.gpio_pin, &gpio);
        if(i < 6) {
            ADC_SQR3(conf.base) &= ~(0b11111 << (i * 5));
            ADC_SQR3(conf.base) |= (conf.channel << (i * 5));
        }
        else if(i < 12) {
            ADC_SQR2(conf.base) &= ~(0b11111 << ((i - 6) * 5));
            ADC_SQR2(conf.base) |= (conf.channel << (i - 6) * 5);
        }
        else if(i < 16) {
            ADC_SQR1(conf.base) &= ~(0b11111 << (i - 12) * 5);
            ADC_SQR1(conf.base) |= (conf.channel << ((i - 12) * 5));
        }

        if(conf.channel < 10) {
            ADC_SMPR2(conf.base) &= ~(0b111 << (conf.channel * 3));
            ADC_SMPR2(conf.base) |= (conf.sampling_cycles << (conf.channel * 3));
        }
        else {
            ADC_SMPR1(conf.base) &= ~(0b111 << ((conf.channel) % 10) * 3);
            ADC_SMPR1(conf.base) |= (conf.sampling_cycles << ((conf.channel) % 10) * 3);
        }
    }
}

int adc_read_scan(const adc_config_t *cnfgs, uint8_t size, uint16_t *readings) {
    // clear stale flags
    ADC_SR(cnfgs->base) &= (0x00000000);
    // swstart bit set
    adc_swstart(cnfgs);
    for(int i = 0; i < size; i++) {
        while(1) {
            // overrun detection
            if(ADC_SR(cnfgs->base) & (0b1 << 5)) {
                ADC_SR(cnfgs->base) &= ~(0b1 << 5);
                return -1;
            }
            if(ADC_SR(cnfgs->base) & (0b1 << 1)) {
                readings[i] = ADC_DR(cnfgs->base) & 0x0FFF;
                break;
            }
        }
    }
    return 0;
}

void adc_temperature_en(void) {
    // enabling the temp sensor at adc1 channel 18 but before make sure vbate is cleared
    ADC_CCR &= ~(0b1 << 22);
    ADC_CCR |= (0b1 << 23);
}

void adc_timer_init(const adc_config_t *cnfgs, const adc_timer_config_t *tcnfg) {
    rcc_enable_timer(tcnfg->timer_base);
    TIM_PSC(tcnfg->timer_base) = (tcnfg->prescaler & 0xFFFF);
    TIM_ARR(tcnfg->timer_base) = (tcnfg->arr);
    // buffer the arr bit
    TIM_CR1(tcnfg->timer_base) |= (0b1 << 7);
    TIM_CR1(tcnfg->timer_base) |= (0b1 << 2);
    // trgo when cnt reaches arr and resets (update event)
    TIM_CR2(tcnfg->timer_base) &= ~(0b111 << 4);
    TIM_CR2(tcnfg->timer_base) |= (0b010 << 4);
    TIM_EGR(tcnfg->timer_base) = (1U << 0);
    // enable clock for adc on apb2
    rcc_enable_adc(cnfgs->base);
    // prescaler for adcclk (freq of apb2/ 4)
    // 00-> 2, 01-> 4, 10-> 6 and 11-> 8
    ADC_CCR &= ~(0b11 << 16);
    ADC_CCR |= (0b01 << 16);
    // timer trigger on rising edge
    ADC_CR2(cnfgs->base) &= ~(0b11 << 28);
    ADC_CR2(cnfgs->base) |= (0b01 << 28);
    // extsel to timers trgo event
    ADC_CR2(cnfgs->base) &= ~(0b1111 << 24);
    if(tcnfg->timer_base == TIM2_BASE) {
        ADC_CR2(cnfgs->base) |= (0b0110 << 24);
    }
    else if(tcnfg->timer_base == TIM3_BASE) {
        ADC_CR2(cnfgs->base) |= (0b1000 << 24);
    }
    else if(tcnfg->timer_base == TIM8_BASE) {
        ADC_CR2(cnfgs->base) |= (0b1110 << 24);
    }

    // enalbe adc
    ADC_CR2(cnfgs->base) |= (1 << 0);
}

void adc_timer_start(const adc_timer_config_t *tcnfg) {
    TIM_CR1(tcnfg->timer_base) |= (0b1 << 0);
}