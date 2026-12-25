#include "system_init.h"
#include "task.h"
#include "heap.h"
#include "dac.h"
#include "adc.h"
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
    static dac_config_t dac = {.channel = 1,
                               .gpio_pin = 4,
                               .gpio_port = GPIOA_BASE,
                               .enable_dma = 0,
                               .ten = 1,
                               .tsel = 0b100, // timer 2 trgo
                               .wave = WAVE_TRIANGULAR,
                               .mamps = 10};
    static dac_timer_config_t tim = {.timer = TIM2_BASE, .prescaler = 8999, .arr = 4999};
    static adc_config_t adc = {.base = ADC1_BASE,
                               .gpio_pin = 3,
                               .gpio_port = GPIOC_BASE,
                               .channel = 13,
                               .continous = 1,
                               .sampling_cycles = ADC_SMP_84_CYCLES};
    adc_init(adc.base);
    adc_config_channel(&adc);
    dac_timer_init(&dac, &tim, 1);
    dac_write(&dac, 250);
    dac_start_timer(&tim);
    char num_str[12];
    while(1) {
        uart_send_string(USART1_BASE, "adc value read : ");
        uint_to_str(adc_read(&adc), num_str);
        uart_send_string(USART1_BASE, num_str);
        uart_send_string(USART1_BASE, "\r\n");
        os_delay(500);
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
    os_heap_init();
    uart_init(USART1_BASE, &config);
    os_task_create(task1, 2, 512);
    os_start();
    return 0;
}