#include "uart.h"
#include "platform.h"

static uint32_t rx_bytes;

void uart_init(void)
{
    rx_bytes = 0;
}

void uart_putc(char c)
{
    while (!plat_uart_tx_ready()) {
    }
    plat_uart_tx((uint8_t)c);
}

void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

int uart_try_getc(void)
{
    if (!plat_uart_rx_ready()) {
        return -1;
    }
    rx_bytes++;
    return plat_uart_rx();
}

char uart_getc(void)
{
    int c;

    while ((c = uart_try_getc()) < 0) {
    }
    return (char)c;
}

uint32_t uart_rx_bytes(void)
{
    return rx_bytes;
}
