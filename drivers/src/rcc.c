#include "rcc.h"
#include "system_init.h"

void rcc_enable_gpio(uint8_t port) {
    if(port <= 10) {
        RCC_AHB1ENR |= (1 << port); // Enables particular GPIO family
    }
}

void rcc_disable_gpio(uint8_t port) {
    if(port <= 10) {
        RCC_AHB1ENR &= ~(1 << port); // Disables particular GPIO family
    }
}

void rcc_enable_uart(uint8_t uart) {
    switch(uart) {
    case USART1_EN:
        RCC_APB2ENR |= (1 << 4);
        break;
    case USART2_EN:
        RCC_APB1ENR |= (1 << 17);
        break;
    case USART3_EN:
        RCC_APB1ENR |= (1 << 18);
        break;
    }
}

void rcc_disable_uart(uint8_t uart) {
    switch(uart) {
    case USART1_EN:
        RCC_APB2ENR &= ~(1 << 4);
        break;
    case USART2_EN:
        RCC_APB1ENR &= ~(1 << 17);
        break;
    case USART3_EN:
        RCC_APB1ENR &= ~(1 << 18);
        break;
    }
}

uint32_t rcc_get_apb1_freq(void) {
    uint32_t ppre1 = (RCC_CFGR >> 10) & 0x07;
    if(ppre1 < 4) {
        return HCLK_FREQ;
    }
    else {
        return HCLK_FREQ >> (ppre1 - 3);
    }
}

uint32_t rcc_get_apb2_freq(void) {
    uint32_t ppre2 = (RCC_CFGR >> 13) & 0x07;
    if(ppre2 < 4) {
        return HCLK_FREQ;
    }
    else {
        return HCLK_FREQ >> (ppre2 - 3);
    }
}

void rcc_enable_timer(uint32_t timer) {
    switch(timer) {
    case TIM1_BASE:
        RCC_APB2ENR |= (1 << 0);
        break;
    case TIM2_BASE:
        RCC_APB1ENR |= (1 << 0);
        break;
    case TIM3_BASE:
        RCC_APB1ENR |= (1 << 1);
        break;
    case TIM4_BASE:
        RCC_APB1ENR |= (1 << 2);
        break;
    case TIM5_BASE:
        RCC_APB1ENR |= (1 << 3);
        break;
    case TIM8_BASE:
        RCC_APB2ENR |= (1 << 1);
        break;
    case TIM9_BASE:
        RCC_APB2ENR |= (1 << 16);
        break;
    case TIM10_BASE:
        RCC_APB2ENR |= (1 << 17);
        break;
    case TIM11_BASE:
        RCC_APB2ENR |= (1 << 18);
        break;
    case TIM12_BASE:
        RCC_APB1ENR |= (1 << 6);
        break;
    case TIM13_BASE:
        RCC_APB1ENR |= (1 << 7);
        break;
    case TIM14_BASE:
        RCC_APB1ENR |= (1 << 8);
        break;
    default:
        break;
    }
}

void rcc_enable_adc(uint32_t adc) {
    if(adc == ADC1_BASE) {
        RCC_APB2ENR |= (1 << 8);
    }
    else if(adc == ADC2_BASE) {
        RCC_APB2ENR |= (1 << 9);
    }
    else if(adc == ADC3_BASE) {
        RCC_APB2ENR |= (1 << 10);
    }
}

void rcc_disable_adc(uint32_t adc) {
    if(adc == ADC1_BASE) {
        RCC_APB2ENR &= ~(1 << 8);
    }
    else if(adc == ADC2_BASE) {
        RCC_APB2ENR &= ~(1 << 9);
    }
    else if(adc == ADC3_BASE) {
        RCC_APB2ENR &= ~(1 << 10);
    }
}

void rcc_enable_dma(uint32_t dma) {
    if(dma == DMA1_BASE) {
        RCC_AHB1ENR |= (0b1 << 21);
    }
    else if(dma == DMA2_BASE) {
        RCC_AHB1ENR |= (0b1 << 22);
    }
}

void rcc_disable_dma(uint32_t dma) {
    if(dma == DMA1_BASE) {
        RCC_AHB1ENR &= ~(0b1 << 21);
    }
    else if(dma == DMA2_BASE) {
        RCC_AHB1ENR &= ~(0b1 << 22);
    }
}

uint32_t rcc_get_timer_freq(uint32_t timer_base) {
    if(timer_base == TIM1_BASE || timer_base == TIM8_BASE || timer_base == TIM9_BASE ||
       timer_base == TIM10_BASE || timer_base == TIM11_BASE) {
        uint8_t ppre2 = (RCC_CFGR >> 13) & 0b111;
        uint32_t apb2_freq = rcc_get_apb2_freq();
        if(ppre2 < 4) {
            return apb2_freq;
        }
        else {
            return 2 * apb2_freq;
        }
    }
    else {
        uint8_t ppre1 = (RCC_CFGR >> 10) & 0b111;
        uint32_t apb1_freq = rcc_get_apb1_freq();
        if(ppre1 < 4) {
            return apb1_freq;
        }
        else {
            return 2 * apb1_freq;
        }
    }
}

void rcc_enable_dac(void) {
    RCC_APB1ENR |= (1 << 29);
}

void rcc_disable_dac(void) {
    RCC_APB1ENR &= ~(0b1 << 29);
}

void rcc_enable_i2c(uint32_t i2c) {
    if(i2c == I2C1_BASE) {
        RCC_APB1ENR |= (0b1 << 21);
    }
    else if(i2c == I2C2_BASE) {
        RCC_APB1ENR |= (0b1 << 22);
    }
    else if(i2c == I2C3_BASE) {
        RCC_APB1ENR |= (0b1 << 23);
    }
}

void rcc_disable_i2c(uint32_t i2c) {
    if(i2c == I2C1_BASE) {
        RCC_APB1ENR &= ~(0b1 << 21);
    }
    else if(i2c == I2C2_BASE) {
        RCC_APB1ENR &= ~(0b1 << 22);
    }
    else if(i2c == I2C3_BASE) {
        RCC_APB1ENR &= ~(0b1 << 23);
    }
}