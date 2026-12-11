#include "timer.h"
#include "platform.h"
#include <platform_config.h>

static uint32_t boot_ticks;

void timer_init(void)
{
    boot_ticks = plat_timer_ticks();
}

uint32_t timer_ticks(void)
{
    return plat_timer_ticks();
}

/* Unsigned subtraction makes this correct across a counter wrap-around. */
uint32_t timer_elapsed_us(uint32_t start)
{
    return (uint32_t)(plat_timer_ticks() - start) / PLAT_TICKS_PER_US;
}

uint32_t timer_uptime_us(void)
{
    return timer_elapsed_us(boot_ticks);
}

void timer_delay_us(uint32_t us)
{
    uint32_t start = plat_timer_ticks();
    uint32_t wait = us * PLAT_TICKS_PER_US;

    while ((uint32_t)(plat_timer_ticks() - start) < wait) {
    }
}

void timer_delay_ms(uint32_t ms)
{
    timer_delay_us(ms * 1000u);
}
