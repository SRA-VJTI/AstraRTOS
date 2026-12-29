#include "system_init.h"
#include "gpio.h"
#include "i2c.h"
#include "stmpe811.h"
#include "uart.h"
#include "task.h"
#include "heap.h"

#define COLS 24
#define ROWS 32

static uint8_t grid[ROWS][COLS];

static void clear_grid(void) {
    for(uint8_t r = 0; r < ROWS; r++) {
        for(uint8_t c = 0; c < COLS; c++) {
            grid[r][c] = 0;
        }
    }
}

static void grid_print(void) {
    uart_send_string(USART1_BASE, "\r\n screen touch map : \r\n");
    for(uint8_t r = 0; r < ROWS; r++) {
        for(uint8_t c = 0; c < COLS; c++) {
            if(grid[r][c]) {
                uart_send_char(USART1_BASE, '#');
            }
            else {
                uart_send_char(USART1_BASE, '.');
            }
        }
        uart_send_string(USART1_BASE, "\r\n");
    }
    uart_send_string(USART1_BASE, "\r\n\r\n");
}

void task1() {
    static i2c_config_t i2c3 = {.base = I2C3_BASE,
                                .scl_port = GPIOA_BASE,
                                .scl_pin = 8,
                                .sda_port = GPIOC_BASE,
                                .sda_pin = 9,
                                .mode = 0};
    i2c_init(&i2c3);
    stmpe811_init(&i2c3);
    uart_send_string(USART1_BASE, "press blue button to start drawing.\r\n");
    uint8_t drawing = 0;
    uint16_t raw_x = 0, raw_y = 0;

    while(1) {
        if(gpio_read(GPIOA_BASE, 0)) {
            os_delay(100); // debounce
            while(gpio_read(GPIOA_BASE, 0)) {
                if(!drawing) {
                    clear_grid();
                    stmpe811_reset_fifo(&i2c3);
                    drawing = 1;
                    uart_send_string(USART1_BASE,
                                     "draw on the screen and press button again to print \r\n");
                }
                else {
                    drawing = 0;
                    grid_print();
                    uart_send_string(USART1_BASE, "press blue button to draw again.\r\n");
                }
            }
        }
        if(drawing) {
            while(stmpe811_read(&i2c3, &raw_x, &raw_y) == 0) {
                uint8_t gx = (uint8_t)(((uint32_t)raw_x * COLS) / 4095);
                uint8_t gy = (uint8_t)(((uint32_t)raw_y * ROWS) / 4095);
                if(gx == COLS) {
                    gx = COLS - 1;
                }
                if(gy == ROWS) {
                    gy = ROWS - 1;
                }
                grid[gy][gx] = 1;
            }
        }
    }
}

int main(void) {
    uart_config_t config = {.baud_rate = 9600,
                            .data_bits = 8,
                            .parity = UART_PARITY_DISABLE,
                            .stop_bits = UART_STOPBITS_1,
                            .mode = UART_MODE_TX_RX,
                            .irq_flags = UART_IRQ_RXNE};
    gpio_config_t gpio = {.mode = GPIO_MODE_INPUT, .pull = GPIO_PULL_NONE};
    system_init();
    uart_init(USART1_BASE, &config);
    gpio_init(GPIOA_BASE, 0, &gpio);
    os_heap_init();
    os_task_create(task1, 2, 256);
    os_start();
    return 0;
}
