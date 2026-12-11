#include "fmt.h"

size_t fmt_u32(char *out, uint32_t v)
{
    char tmp[10];
    size_t n = 0, i;

    do {
        tmp[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    for (i = 0; i < n; i++) {
        out[i] = tmp[n - 1 - i];
    }
    out[n] = '\0';
    return n;
}

size_t fmt_i32(char *out, int32_t v)
{
    if (v < 0) {
        out[0] = '-';
        return 1 + fmt_u32(out + 1, 0u - (uint32_t)v);
    }
    return fmt_u32(out, (uint32_t)v);
}

size_t fmt_hex32(char *out, uint32_t v)
{
    static const char digits[] = "0123456789ABCDEF";
    int i;

    for (i = 7; i >= 0; i--) {
        out[i] = digits[v & 0xFu];
        v >>= 4;
    }
    out[8] = '\0';
    return 8;
}

int parse_i32(const char *s, int32_t *out)
{
    int neg = 0;
    uint32_t acc = 0, limit;

    if (*s == '-' || *s == '+') {
        neg = (*s == '-');
        s++;
    }
    if (*s == '\0') {
        return -1;
    }
    limit = neg ? 2147483648u : 2147483647u;
    for (; *s; s++) {
        uint32_t d;

        if (*s < '0' || *s > '9') {
            return -1;
        }
        d = (uint32_t)(*s - '0');
        if (acc > (limit - d) / 10u) {
            return -1;
        }
        acc = acc * 10u + d;
    }
    *out = neg ? (int32_t)(0u - acc) : (int32_t)acc;
    return 0;
}

int str_eq(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}
