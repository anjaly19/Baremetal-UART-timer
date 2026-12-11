#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdint.h>

/*
 * Contract between the portable drivers (common/) and a platform layer
 * (platform/<name>/). Porting to a new board means implementing exactly
 * these functions, plus startup code, a linker script and a
 * platform_config.h that defines PLAT_TICKS_PER_US.
 */

void plat_init(void);                /* bring up UART and timer hardware      */
const char *plat_name(void);         /* e.g. "ARM-VERSATILEPB"                */

int plat_uart_tx_ready(void);        /* non-zero if a byte can be written     */
void plat_uart_tx(uint8_t c);        /* write one byte (caller checked ready) */
int plat_uart_rx_ready(void);        /* non-zero if a byte is waiting         */
uint8_t plat_uart_rx(void);          /* read one byte (caller checked ready)  */

uint32_t plat_timer_ticks(void);     /* free-running 32-bit counter           */

#endif
