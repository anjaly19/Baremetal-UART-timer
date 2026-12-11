/* Platform layer for QEMU "versatilepb": PL011 UART0 and SP804 Timer0. */
#include "platform.h"

#define UART0_BASE   0x101F1000u
#define UART_DR      (*(volatile uint32_t *)(UART0_BASE + 0x00u))
#define UART_FR      (*(volatile uint32_t *)(UART0_BASE + 0x18u))
#define UART_IBRD    (*(volatile uint32_t *)(UART0_BASE + 0x24u))
#define UART_FBRD    (*(volatile uint32_t *)(UART0_BASE + 0x28u))
#define UART_LCRH    (*(volatile uint32_t *)(UART0_BASE + 0x2Cu))
#define UART_CR      (*(volatile uint32_t *)(UART0_BASE + 0x30u))
#define FR_RXFE      (1u << 4)
#define FR_TXFF      (1u << 5)
#define LCRH_8N1_FIFO 0x70u
#define CR_ENABLE    0x301u        /* UARTEN | TXE | RXE */

#define TIMER0_BASE  0x101E2000u
#define TIMER_LOAD   (*(volatile uint32_t *)(TIMER0_BASE + 0x00u))
#define TIMER_VALUE  (*(volatile uint32_t *)(TIMER0_BASE + 0x04u))
#define TIMER_CTRL   (*(volatile uint32_t *)(TIMER0_BASE + 0x08u))
#define CTRL_32BIT   (1u << 1)
#define CTRL_ENABLE  (1u << 7)

void plat_init(void)
{
    /* 115200 baud from a 24 MHz UART clock: divisor 13.02 */
    UART_CR = 0;
    UART_IBRD = 13;
    UART_FBRD = 1;
    UART_LCRH = LCRH_8N1_FIFO;
    UART_CR = CR_ENABLE;

    /* Free-running 32-bit down counter */
    TIMER_CTRL = 0;
    TIMER_LOAD = 0xFFFFFFFFu;
    TIMER_CTRL = CTRL_ENABLE | CTRL_32BIT;
}

const char *plat_name(void)
{
    return "ARM-VERSATILEPB";
}

int plat_uart_tx_ready(void)
{
    return !(UART_FR & FR_TXFF);
}

void plat_uart_tx(uint8_t c)
{
    UART_DR = c;
}

int plat_uart_rx_ready(void)
{
    return !(UART_FR & FR_RXFE);
}

uint8_t plat_uart_rx(void)
{
    return (uint8_t)UART_DR;
}

uint32_t plat_timer_ticks(void)
{
    return 0xFFFFFFFFu - TIMER_VALUE;   /* counter counts down */
}
