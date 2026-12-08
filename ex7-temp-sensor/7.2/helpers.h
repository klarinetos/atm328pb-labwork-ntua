/* text formatting for the 16x2 display */

#ifndef HELPERS_H
#define HELPERS_H

#include <stdio.h>
#include <string.h>

/* prints str in the middle of a row (0 = top, 1 = bottom) */
static void lcd_write_centered(uint8_t row, const char *str) {
    uint8_t len = (uint8_t) strlen(str);
    if (len > 16)
        len = 16;
    uint8_t pad = (uint8_t) ((16 - len) / 2);
    lcd_command((uint8_t) ((row == 0 ? 0x80 : 0xC0) + pad));
    while (*str)
        lcd_data((uint8_t) *str++);
}

/* prints a temperature such as 23 degrees C, centered on a row */
static void show_temp(uint8_t row, int16_t n, char unit) {
    char buf[10];
    sprintf(buf, "%d", n);
    uint8_t i = (uint8_t) strlen(buf);
    buf[i] = '\xDF'; /* the display's own degree symbol */
    buf[i + 1] = unit;
    buf[i + 2] = '\0';
    lcd_write_centered(row, buf);
}

#endif
