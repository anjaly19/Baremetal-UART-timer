#ifndef UART_H
#define UART_H

#include <stdint.h>

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
int uart_try_getc(void);             /* next byte, or -1 if none waiting */
char uart_getc(void);                /* blocking */
uint32_t uart_rx_bytes(void);        /* total bytes received since boot  */

#endif
