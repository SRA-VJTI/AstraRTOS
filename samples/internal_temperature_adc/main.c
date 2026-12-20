#include "adc.h"
#include "system_init.h"
#include "task.h"
#include "heap.h"
#include "uart.h"

static adc_config_t cfg = {
    .base = ADC1_BASE, .channel = 18, .gpio_port = GPIOA_BASE, .gpio_pin = 0, .sampling_cycles = 7};

int32_t adc_to_celcius(uint16_t reading) {
    int32_t milli_v = ((reading * 3000) / 4095);
    // celcius = (milli_v - milli_v(at 25 celcius))/avg_slope + 25
    // milli_v at 25 celcius = 760
    // avg slope = 2.5 milli_V/celcius
    int32_t celcius = ((milli_v - 760) * 10) / 25 + 25;
    return celcius;
}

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

void task1(void) {
    char num[12];
    while(1) {
        uint16_t reading = adc_read(&cfg);
        int celcius = adc_to_celcius(reading);
        uint_to_str(celcius, num);
        uart_send_string(USART1_BASE, "temperature = ");
        uart_send_string(USART1_BASE, num);
        uart_send_string(USART1_BASE, "\r\n");
        os_delay(100);
    }
}

int main() {
    uart_config_t config = {.baud_rate = 9600,
                            .data_bits = 8,
                            .parity = UART_PARITY_DISABLE,
                            .stop_bits = UART_STOPBITS_1,
                            .mode = UART_MODE_TX_RX,
                            .irq_flags = UART_IRQ_RXNE};
    adc_init(cfg.base);
    system_init();
    uart_init(USART1_BASE, &config);
    adc_temperature_en();
    os_heap_init();
    adc_config_channel(&cfg);
    os_task_create(task1, 2, 256);
    os_start();
    return 0;
}