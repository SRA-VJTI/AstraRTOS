#ifndef CONSOLE_H
#define CONSOLE_H

#include "uart.h"
#include "os_config.h"

#if defined(SIM_QEMU)
#define OS_CONSOLE_UART USART2_BASE
#elif !defined(OS_CONSOLE_USART)
#error "set OS_CONSOLE_USART in astra.config"
#elif OS_CONSOLE_USART == 1
#define OS_CONSOLE_UART USART1_BASE
#elif OS_CONSOLE_USART == 2
#define OS_CONSOLE_UART USART2_BASE
#elif OS_CONSOLE_USART == 3
#define OS_CONSOLE_UART USART3_BASE
#else
#error "OS_CONSOLE_USART unsupported"
#endif

#endif
