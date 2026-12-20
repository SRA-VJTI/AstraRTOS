#include "system_init.h"
#include "task.h"
#include "heap.h"
#include "i2c.h"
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

int main() {
    uart_config_t config = {.baud_rate = 9600,
                            .data_bits = 8,
                            .parity = UART_PARITY_DISABLE,
                            .stop_bits = UART_STOPBITS_1,
                            .mode = UART_MODE_TX_RX,
                            .irq_flags = UART_IRQ_RXNE};
    system_init();
    uart_init(USART1_BASE, &config);
    uart_send_string(USART1_BASE, "testing");
    static i2c_config_t i2c3 = {.base = I2C3_BASE,
                                .scl_port = GPIOA_BASE,
                                .scl_pin = 8,
                                .sda_port = GPIOC_BASE,
                                .sda_pin = 9,
                                .mode = 0};

    uint8_t chip_id[2] = {0};
    i2c_init(&i2c3);
    i2c_read_reg(&i2c3, 0x41, 0x00, chip_id, 2); // chip id = 0x0811
    char num_str[12];
    uart_send_string(USART1_BASE, "\r\nchip id 0 : "); // chip id = 0x08
    uint_to_str(chip_id[0], num_str);
    uart_send_string(USART1_BASE, num_str);
    uart_send_string(USART1_BASE, " \r\nchip id 1 : "); // chip id = 0x11
    uint_to_str(chip_id[1], num_str);
    uart_send_string(USART1_BASE, num_str);
    os_heap_init();
    os_start();
    return 0;
}