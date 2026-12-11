#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void timer_init(void);
uint32_t timer_ticks(void);                    /* raw platform ticks              */
uint32_t timer_elapsed_us(uint32_t start);     /* microseconds since `start`      */
uint32_t timer_uptime_us(void);                /* microseconds since timer_init() */
void timer_delay_us(uint32_t us);              /* busy-wait, us <= 100 s          */
void timer_delay_ms(uint32_t ms);              /* busy-wait, ms <= 100 s          */

#endif
