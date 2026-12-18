#include "system_init.h"
#include "console.h"
#include "task.h"
#include "heap.h"
#include "mutex.h"

static os_mutex_t counter_mutex;
static volatile int shared_counter = 0;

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
    char num_str[12];

    while(1) {
        os_mutex_take(&counter_mutex);

        shared_counter++;
        uart_send_string(OS_CONSOLE_UART, "Task1: counter = ");
        uint_to_str((uint32_t)shared_counter, num_str);
        uart_send_string(OS_CONSOLE_UART, num_str);
        uart_send_string(OS_CONSOLE_UART, "\r\n");

        os_mutex_give(&counter_mutex);
        os_delay(500);
    }
}

void task2(void) {
    char num_str[12];

    while(1) {
        os_mutex_take(&counter_mutex);

        shared_counter++;
        uart_send_string(OS_CONSOLE_UART, "Task2: counter = ");
        uint_to_str((uint32_t)shared_counter, num_str);
        uart_send_string(OS_CONSOLE_UART, num_str);
        uart_send_string(OS_CONSOLE_UART, "\r\n");

        os_mutex_give(&counter_mutex);
        os_delay(700);
    }
}

int main(void) {
    uart_config_t config = {.baud_rate = 9600,
                            .data_bits = 8,
                            .parity = UART_PARITY_DISABLE,
                            .stop_bits = UART_STOPBITS_1,
                            .mode = UART_MODE_TX_RX,
                            .irq_flags = UART_IRQ_RXNE};

    system_init();
    uart_init(OS_CONSOLE_UART, &config);
    os_heap_init();

    os_mutex_init(&counter_mutex);

    os_task_create(task1, 2, 128);
    os_task_create(task2, 2, 128);

    os_start();
    return 0;
}
