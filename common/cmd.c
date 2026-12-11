/*
 * Line-based command interpreter running over the UART.
 * Commands are upper-case words, optionally followed by one space and arguments.
 * Replies end with "\r\n". See docs/test-plan.md for the protocol.
 */
#include "cmd.h"
#include "fmt.h"
#include "platform.h"
#include "timer.h"
#include "uart.h"

#define VERSION_STRING "1.0.0"
#define DELAY_MAX_MS 5000

static struct {
    char line[CMD_LINE_MAX];
    uint32_t commands;      /* lines received, including rejected ones */
    uint32_t errors;        /* ERR replies sent                        */
} ctx;

static void say(const char *s)
{
    uart_puts(s);
    uart_puts("\r\n");
}

static void reply_err(const char *code)
{
    ctx.errors++;
    uart_puts("ERR ");
    say(code);
}

static void put_u32(uint32_t v)
{
    char buf[12];

    fmt_u32(buf, v);
    uart_puts(buf);
}

/*
 * Read one line into ctx.line. Backspace/DEL edit the line, empty lines are
 * skipped. Returns the length, or -1 if the line was too long (the remainder
 * of the line is discarded).
 */
static int readline(void)
{
    int len = 0;
    int too_long = 0;

    for (;;) {
        char c = uart_getc();

        if (c == '\r' || c == '\n') {
            if (len == 0 && !too_long) {
                continue;
            }
            break;
        }
        if (c == '\b' || c == 0x7f) {
            if (len > 0 && !too_long) {
                len--;
            }
            continue;
        }
        if (too_long) {
            continue;
        }
        if (len < CMD_LINE_MAX - 1) {
            ctx.line[len++] = c;
        } else {
            too_long = 1;
        }
    }
    if (too_long) {
        return -1;
    }
    ctx.line[len] = '\0';
    return len;
}

/* ---- command handlers ---- */

static void cmd_ping(char *args)
{
    (void)args;
    say("PONG");
}

static void cmd_version(char *args)
{
    (void)args;
    say("VERSION " VERSION_STRING);
}

static void cmd_platform(char *args)
{
    (void)args;
    uart_puts("PLATFORM ");
    say(plat_name());
}

static void cmd_echo(char *args)
{
    say(args);
}

static void cmd_add(char *args)
{
    char *second = args;
    int32_t a, b, sum;
    char buf[12];

    while (*second && *second != ' ') {
        second++;
    }
    if (*second == '\0') {
        reply_err("ARG");
        return;
    }
    *second++ = '\0';
    if (parse_i32(args, &a) || parse_i32(second, &b)) {
        reply_err("ARG");
        return;
    }
    if (__builtin_add_overflow(a, b, &sum)) {
        reply_err("RANGE");
        return;
    }
    fmt_i32(buf, sum);
    say(buf);
}

static void cmd_crc32(char *args)
{
    uint32_t crc = 0xFFFFFFFFu;
    char buf[12];

    for (; *args; args++) {
        int bit;

        crc ^= (uint8_t)*args;
        for (bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    fmt_hex32(buf, ~crc);
    say(buf);
}

static void cmd_time(char *args)
{
    (void)args;
    uart_puts("TIME ");
    put_u32(timer_uptime_us());
    uart_puts("\r\n");
}

static void cmd_delay(char *args)
{
    int32_t ms;
    uint32_t start;

    if (parse_i32(args, &ms)) {
        reply_err("ARG");
        return;
    }
    if (ms < 1 || ms > DELAY_MAX_MS) {
        reply_err("RANGE");
        return;
    }
    start = timer_ticks();
    timer_delay_ms((uint32_t)ms);
    uart_puts("DELAYED ");
    put_u32(timer_elapsed_us(start));
    uart_puts("\r\n");
}

static void cmd_stats(char *args)
{
    (void)args;
    uart_puts("STATS commands=");
    put_u32(ctx.commands);
    uart_puts(" errors=");
    put_u32(ctx.errors);
    uart_puts(" rx_bytes=");
    put_u32(uart_rx_bytes());
    uart_puts("\r\n");
}

struct command {
    const char *name;
    void (*handler)(char *args);
};

static const struct command cmd_table[] = {
    { "PING", cmd_ping },
    { "VERSION", cmd_version },
    { "PLATFORM", cmd_platform },
    { "ECHO", cmd_echo },
    { "ADD", cmd_add },
    { "CRC32", cmd_crc32 },
    { "TIME", cmd_time },
    { "DELAY", cmd_delay },
    { "STATS", cmd_stats },
};

static void dispatch(char *line)
{
    char *args = line;
    unsigned int i;

    while (*args && *args != ' ') {
        args++;
    }
    if (*args == ' ') {
        *args++ = '\0';
    }
    for (i = 0; i < sizeof(cmd_table) / sizeof(cmd_table[0]); i++) {
        if (str_eq(line, cmd_table[i].name)) {
            cmd_table[i].handler(args);
            return;
        }
    }
    reply_err("UNKNOWN");
}

void cmd_loop(void)
{
    for (;;) {
        int len = readline();

        ctx.commands++;
        if (len < 0) {
            reply_err("TOOLONG");
            continue;
        }
        dispatch(ctx.line);
    }
}
