#ifndef FMT_H
#define FMT_H

#include <stddef.h>
#include <stdint.h>

/* Tiny formatting helpers: the firmware has no libc. `out` needs 12 bytes. */
size_t fmt_u32(char *out, uint32_t v);
size_t fmt_i32(char *out, int32_t v);
size_t fmt_hex32(char *out, uint32_t v);       /* 8 upper-case hex digits */
int parse_i32(const char *s, int32_t *out);    /* 0 = ok, -1 = bad/overflow */
int str_eq(const char *a, const char *b);

#endif
