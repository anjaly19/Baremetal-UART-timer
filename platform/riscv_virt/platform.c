/* Platform layer for QEMU "virt" (RV32): NS16550A UART and CLINT mtime. */
#include "platform.h"

#define UART0_BASE   0x10000000u
#define UART_REG(off) (*(volatile uint8_t *)(UART0_BASE + (off)))
#define UART_RBR     UART_REG(0)     /* receive buffer  (DLAB=0) */
#define UART_THR     UART_REG(0)     /* transmit holding (DLAB=0) */
#define UART_DLL     UART_REG(0)     /* divisor low     (DLAB=1) */
#define UART_IER     UART_REG(1)
#define UART_DLM     UART_REG(1)     /* divisor high    (DLAB=1) */
#define UART_FCR     UART_REG(2)
#define UART_LCR     UART_REG(3)
#define UART_LSR     UART_REG(5)
#define LSR_DR       (1u << 0)
#define LSR_THRE     (1u << 5)

#define CLINT_MTIME_LO (*(volatile uint32_t *)0x0200BFF8u)

void plat_init(void)
{
    UART_IER = 0x00;                 /* polled: no interrupts           */
    UART_LCR = 0x80;                 /* DLAB on                         */
    UART_DLL = 1;                    /* 115200 baud from 1.8432 MHz     */
    UART_DLM = 0;
    UART_LCR = 0x03;                 /* 8N1, DLAB off                   */
    UART_FCR = 0x07;                 /* enable and clear FIFOs          */
}

const char *plat_name(void)
{
    return "RISCV32-VIRT";
}

int plat_uart_tx_ready(void)
{
    return (UART_LSR & LSR_THRE) != 0;
}

void plat_uart_tx(uint8_t c)
{
    UART_THR = c;
}

int plat_uart_rx_ready(void)
{
    return (UART_LSR & LSR_DR) != 0;
}

uint8_t plat_uart_rx(void)
{
    return UART_RBR;
}

uint32_t plat_timer_ticks(void)
{
    return CLINT_MTIME_LO;           /* low 32 bits are enough for deltas */
}
