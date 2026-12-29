#include "system_init.h"
#include "dac.h"
#include "adc.h"
#include "task.h"
#include "heap.h"
#include "uart.h"

static void uint_to_str(uint32_t value, char *buf) {
    char tmp[12];
    int i = 0;

    if(value == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }

    while(value > 0) {
        tmp[i++] = (char)('0' + (value % 10));
        value /= 10;
    }

    int j = 0;
    while(i > 0) {
        buf[j++] = tmp[--i];
    }
    buf[j] = '\0';
}

void task1() {
    static adc_config_t adc = {.base = ADC1_BASE,
                               .gpio_pin = 3,
                               .gpio_port = GPIOC_BASE,
                               .channel = 13,
                               .continous = 1,
                               .sampling_cycles = ADC_SMP_84_CYCLES};
    static dac_config_t dac = {.channel = 1,
                               .gpio_pin = 4,
                               .gpio_port = GPIOA_BASE,
                               .enable_dma = 0,
                               .wave = WAVE_DIABLED};
    adc_init(adc.base);
    dac_init(&dac);
    adc_config_channel(&adc);
    uint16_t val = 0;
    char num_str[12];
    while(1) {
        dac_write(&dac, val);
        uart_send_string(USART1_BASE, "\r\ndac wrote : ");
        uint_to_str(val, num_str);
        uart_send_string(USART1_BASE, num_str);
        uint_to_str(adc_read(&adc), num_str);
        uart_send_string(USART1_BASE, "\r\nadc read : ");
        uart_send_string(USART1_BASE, num_str);
        if(val < 4000)
            val = val + 100;
        else
            val = 0;
    }
}

int main() {
    uart_config_t config = {.baud_rate = 9600,
                            .data_bits = 8,
                            .parity = UART_PARITY_DISABLE,
                            .stop_bits = UART_STOPBITS_1,
                            .mode = UART_MODE_TX_RX,
                            .irq_flags = UART_IRQ_RXNE};
    system_init();
    uart_init(USART1_BASE, &config);
    os_heap_init();
    os_task_create(task1, 2, 128);
    os_start();
}