#include "system_init.h"
#include "task.h"
#include "heap.h"
#include "adc.h"
#include "uart.h"
#include "dma.h"

static volatile uint16_t readings[2];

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

static void on_dma_complete(uint32_t base, uint8_t stream) {
    gpio_toggle(GPIOG_BASE, 13);
}

void task1() {
    char num_str[12];
    while(1) {
        uint_to_str(readings[0], num_str);
        uart_send_string(USART1_BASE,
                         "this is dma updating the adc readings taken when timer fires it\r\n");
        uart_send_string(USART1_BASE, "adc1 reading = ");
        uart_send_string(USART1_BASE, num_str);
        uart_send_string(USART1_BASE, "\r\nadc2 reading = ");
        uint_to_str(readings[1], num_str);
        uart_send_string(USART1_BASE, num_str);
        uart_send_string(USART1_BASE, "\r\n\r\n");
        os_delay(1000);
    }
}

int main() {
    uart_config_t config = {.baud_rate = 9600,
                            .data_bits = 8,
                            .parity = UART_PARITY_DISABLE,
                            .stop_bits = UART_STOPBITS_1,
                            .mode = UART_MODE_TX_RX,
                            .irq_flags = UART_IRQ_RXNE};
    static adc_config_t adc[2] = {
        {
            .base = ADC1_BASE,
            .channel = 13,
            .gpio_port = GPIOC_BASE,
            .gpio_pin = 3,
            .sampling_cycles = ADC_SMP_84_CYCLES,
            .continous = 0,
            .enable_dma = 1,
        },
        {
            .base = ADC1_BASE,
            .channel = 11,
            .gpio_port = GPIOC_BASE,
            .gpio_pin = 1,
            .sampling_cycles = ADC_SMP_84_CYCLES,
            .continous = 0,
            .enable_dma = 1,
        },
    };
    static adc_timer_config_t tim_cfg = {
        .timer_base = TIM2_BASE,
        .prescaler = 8999, // 10khz
        .arr = 9999        // 1hz
    };
    static dma_config_t adc_dma = {.dma_base = DMA2_BASE,
                                   .stream = 0,
                                   .channel = 0,
                                   .dir = DMA_PERI_TO_MEM,
                                   .peri_width = DMA_WIDTH_16B,
                                   .mem_width = DMA_WIDTH_16B,
                                   .count = 2,
                                   .peri_inc = 0,
                                   .mem_inc = 1,
                                   .circular = 1,
                                   .complete_transfer_interrupt = 1,
                                   .dma_callback = on_dma_complete,
                                   .priority = DMA_HIGH};
    static gpio_config_t led = {.mode = GPIO_MODE_OUTPUT, .pull = GPIO_PULL_NONE};
    adc_dma.peri_addr = (uint32_t)&ADC_DR(adc->base);
    adc_dma.mem_addr = (uint32_t)readings;
    system_init();
    uart_init(USART1_BASE, &config);
    gpio_init(GPIOG_BASE, 13, &led);
    os_heap_init();
    dma_init(adc_dma.dma_base);
    dma_config_stream(&adc_dma);
    dma_start_stream(&adc_dma);
    adc_timer_init(adc, &tim_cfg);
    adc_config_scan(adc, 2);
    adc_timer_start(&tim_cfg);
    os_task_create(task1, 2, 256);
    os_start();
    return 0;
}