#include "system_init.h"
#include "uart.h"
#include "gpio.h"
#include "dma.h"
#include "task.h"
#include "heap.h"
#include "sem.h"
#include "mutex.h"

#define M2M_COUNT 1024U

static uint32_t src_buf[M2M_COUNT];
static uint32_t dst_buf[M2M_COUNT];

static os_mutex_t uart_mutex;
static os_sem_t dma_sem;

static void uint_to_str(uint32_t value, char *buf) {
    char tmp[12];
    int i = 0;
    if(value == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    while(value > 0) {
        tmp[i++] = (char)('0' + (value % 10U));
        value /= 10U;
    }
    int j = 0;
    while(i > 0) {
        buf[j++] = tmp[--i];
    }
    buf[j] = '\0';
}

static void on_dma_complete(uint32_t base, uint8_t stream) {
    if(base == DMA2_BASE && stream == 0)
        os_sem_give(&dma_sem);
    else
        return;
}

void uart_task(void) {
    while(1) {
        os_mutex_take(&uart_mutex);
        uart_send_string(USART1_BASE, "cpu is running a uart task now\r\n");
        os_mutex_give(&uart_mutex);
        os_delay(100);
    }
}

void led_task(void) {
    while(1) {
        // this is another task cpu keeps switching to
        gpio_toggle(GPIOG_BASE, 13);
        os_delay(200);
    }
}

void dma_task(void) {
    char num_str[12];

    for(uint32_t i = 0; i < M2M_COUNT; i++) {
        src_buf[i] = 1000U + i;
        dst_buf[i] = 0U;
    }

    os_delay(5000);

    dma_config_t m2m_cfg = {.dma_base = DMA2_BASE,
                            .stream = 0,
                            .channel = 0,
                            .peri_addr = (uint32_t)src_buf,
                            .mem_addr = (uint32_t)dst_buf,
                            .count = M2M_COUNT,
                            .dir = DMA_MEM_TO_MEM,
                            .peri_width = DMA_WIDTH_32B,
                            .mem_width = DMA_WIDTH_32B,
                            .peri_inc = 1,
                            .mem_inc = 1,
                            .circular = 0,
                            .priority = DMA_HIGH,
                            .complete_transfer_interrupt = 1,
                            .dma_callback = on_dma_complete};

    dma_init(m2m_cfg.dma_base);
    dma_config_stream(&m2m_cfg);
    // dma stream started
    dma_start_stream(&m2m_cfg);
    os_mutex_take(&uart_mutex);
    uart_send_string(USART1_BASE, "\r\n DMA start !!\r\n");
    os_mutex_give(&uart_mutex);
    // waiting state untill the interrupt callback gives sem
    os_sem_take(&dma_sem);
    os_mutex_take(&uart_mutex);
    uart_send_string(USART1_BASE, "\r\nDMA complete !!\r\n");
    for(uint32_t i = 0; i < 8U; i++) {
        uint_to_str(i, num_str);
        uart_send_string(USART1_BASE, "idx = ");
        uart_send_string(USART1_BASE, num_str);
        uart_send_string(USART1_BASE, "   | ");
        uint_to_str(src_buf[i], num_str);
        uart_send_string(USART1_BASE, "src = ");
        uart_send_string(USART1_BASE, num_str);
        uart_send_string(USART1_BASE, " | ");
        uint_to_str(dst_buf[i], num_str);
        uart_send_string(USART1_BASE, "dest = ");
        uart_send_string(USART1_BASE, num_str);
        uart_send_string(USART1_BASE, "\r\n");
    }
    uart_send_string(USART1_BASE, "\r\n\r\n");
    os_mutex_give(&uart_mutex);
    while(1) {
        os_delay(1000);
    }
}

int main(void) {
    uart_config_t uart_cfg = {.baud_rate = 9600,
                              .data_bits = 8,
                              .parity = UART_PARITY_DISABLE,
                              .stop_bits = UART_STOPBITS_1,
                              .mode = UART_MODE_TX_RX,
                              .irq_flags = UART_IRQ_RXNE};

    gpio_config_t led_cfg = {.mode = GPIO_MODE_OUTPUT, .pull = GPIO_PULL_NONE};

    system_init();
    gpio_init(GPIOG_BASE, 13, &led_cfg);
    uart_init(USART1_BASE, &uart_cfg);
    os_mutex_init(&uart_mutex);
    os_sem_init(&dma_sem, 0, 1);
    os_heap_init();
    os_task_create(uart_task, 2, 128);
    os_task_create(led_task, 2, 128);
    os_task_create(dma_task, 3, 256);
    os_start();
    return 0;
}