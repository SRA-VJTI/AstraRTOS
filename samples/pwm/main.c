#include "system_init.h"
#include "task.h"
#include "gpio.h"
#include "pwm.h"
#include "rcc.h"
#include "heap.h"

#define AIN1 7
#define AIN2 3
#define BIN1 12
#define BIN2 8
#define STBY 4
#define MOTOR1_PWM 5
#define MOTOR2_PWM 6

pwm_config_t motor1 = {
    .channel = 1,
    .timer = TIM2_BASE,
    .port = GPIOA_BASE,
    .pin = MOTOR1_PWM,
    .freq = 100000,
    .pwm_mode = PWM_MODE1,
};
pwm_config_t motor2 = {
    .channel = 1,
    .timer = TIM3_BASE,
    .port = GPIOA_BASE,
    .pin = MOTOR2_PWM,
    .freq = 100000,
    .pwm_mode = PWM_MODE1,
};

void motor_task(void) {
    os_pwm_set_duty(&motor1, 50);
    os_pwm_set_duty(&motor2, 50);
    while(1) {
        // Forward
        gpio_write(GPIOA_BASE, AIN1, 1);
        gpio_write(GPIOA_BASE, AIN2, 0);
        gpio_write(GPIOA_BASE, BIN1, 1);
        gpio_write(GPIOA_BASE, BIN2, 0);
        os_delay(1000);

        // Reverse
        gpio_write(GPIOA_BASE, AIN1, 0);
        gpio_write(GPIOA_BASE, AIN2, 1);
        gpio_write(GPIOA_BASE, BIN1, 0);
        gpio_write(GPIOA_BASE, BIN2, 1);
        os_delay(1000);
    }
}

int main() {
    system_init();
    os_heap_init();
    rcc_enable_gpio(GPIOA_EN);

    os_pwm_init(&motor1);
    os_pwm_init(&motor2);
    gpio_set_mode(GPIOA_BASE, AIN1, GPIO_MODE_OUTPUT);
    gpio_set_mode(GPIOA_BASE, AIN2, GPIO_MODE_OUTPUT);
    gpio_set_mode(GPIOA_BASE, BIN1, GPIO_MODE_OUTPUT);
    gpio_set_mode(GPIOA_BASE, BIN2, GPIO_MODE_OUTPUT);
    gpio_set_mode(GPIOA_BASE, STBY, GPIO_MODE_OUTPUT);
    gpio_write(GPIOA_BASE, STBY, 1);

    os_task_create(motor_task, 2, 128);
    os_start();
    return 0;
}
