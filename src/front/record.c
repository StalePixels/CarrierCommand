/* The check of a file, and the names of saved games. */
#include "front/inside.h"

static uint8_t sum_a, sum_b;

/* Fletcher's sum, so that two bytes in the wrong order do not fit. */
void sum_start(void)
{
    sum_a = 0x5A;
    sum_b = 0;
}

void sum_add(const uint8_t *from, uint16_t length)
{
    uint8_t a = sum_a, b = sum_b;

    do {
        a += *from++;
        b += a;
    } while (--length);
    sum_a = a;
    sum_b = b;
}

uint16_t sum_value(void)
{
    return (uint16_t)sum_b << 8 | sum_a;
}

uint8_t game_name(char *to, const char *entry)
{
    uint8_t n = 0;
    char c;

    while ((c = *entry++) != '.') {
        if (c >= 'a' && c <= 'z')
            c -= 32;
        if (n == 8 || !((c >= 'A' && c <= 'Z') || (n && c >= '0' && c <= '9')))
            return 0;
        to[n++] = c;
    }
    if (!n)
        return 0;
    to[n] = 0;
    return (entry[0] & 0xDF) == 'C' && (entry[1] & 0xDF) == 'C' && (entry[2] & 0xDF) == 'S' && !entry[3];
}
