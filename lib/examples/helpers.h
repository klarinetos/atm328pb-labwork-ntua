/* Small LCD formatting helpers used by 7.2.c -- not part of the shared
 * ntuaboard library since they're specific to how this example displays
 * its reading, not general-purpose driver code. */

#ifndef HELPERS_H
#define HELPERS_H

#include <stdio.h>
#include <string.h>

static void lcd_write_centered(uint8_t row, const char *str) {
    uint8_t len = (uint8_t) strlen(str);
    if (len > 16)
        len = 16;
    uint8_t pad = (uint8_t) ((16 - len) / 2);
    lcd_command((uint8_t) ((row == 0 ? 0x80 : 0xC0) + pad));
    while (*str)
        lcd_data((uint8_t) *str++);
}

/* Formats "<n><degree><unit>" into buf and centers it on the given row. */
static void show_temp(uint8_t row, int16_t n, char unit) {
    char buf[10];
    sprintf(buf, "%d", n);
    uint8_t i = (uint8_t) strlen(buf);
    buf[i] = '\xDF'; /* degree symbol */
    buf[i + 1] = unit;
    buf[i + 2] = '\0';
    lcd_write_centered(row, buf);
}

#endif /* HELPERS_H */
