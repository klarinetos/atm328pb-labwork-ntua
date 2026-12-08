#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>

#include "given.h"      /* given in the instructions (Ex4/Ex5/6.1's TWI+LCD driver) */
#include "keypad_6_1.h" /* the keypad-scanning library written for 6.1 */

int main(void) {
    DDRD |= (1 << PD2) | (1 << PD3) | 0xF0; /* LCD control + data lines */
    twi_init();
    PCA9555_0_write(REG_CONFIGURATION_1, 0xF0); /* IO1[3:0] rows: output, IO1[7:4] columns: input */
    lcd_init();

    uint8_t shown_char = 0;

    while (1) {
        uint8_t pressed_char = keypad_to_ascii();
        if (pressed_char != 0 && pressed_char != shown_char) {
            shown_char = pressed_char;
            lcd_clear_display();
            lcd_data(shown_char);
        }
    }
}
