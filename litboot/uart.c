#include "uart.h"
#include <stdint.h>

/* QEMU virt's NS16550 UART, with byte-wide registers. */
#define UART_BASE ((uintptr_t)0x10000000)
#define UART_THR 0
#define UART_LSR 5
#define UART_LSR_THRE (1u << 5)

void uart_putc(char c) {
    volatile uint8_t *uart = (volatile uint8_t *)UART_BASE;

    if (c == '\n')
        uart_putc('\r');

    while (!(uart[UART_LSR] & UART_LSR_THRE))
        ;
    uart[UART_THR] = (uint8_t)c;
}