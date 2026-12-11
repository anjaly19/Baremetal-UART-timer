#include "cmd.h"
#include "platform.h"
#include "timer.h"
#include "uart.h"

int main(void)
{
    plat_init();
    uart_init();
    timer_init();

    uart_puts("READY ");
    uart_puts(plat_name());
    uart_puts("\r\n");

    cmd_loop();
    return 0;
}
