#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

#include "given.h"      /* given in the instructions (Ex5/6.1's TWI driver) */
#include "keypad_6_1.h" /* the keypad-scanning library written for 6.1 */

#define LOCKOUT_MS       8000u /* total time the keypad is ignored after 2 digits */
#define CORRECT_HOLD_MS  3000u
#define WRONG_FLASH_MS   1000u
#define WRONG_FLASH_REPS 3u    /* 3 x (1s on, 1s off) = 6s of blinking */

#define CORRECT_LED_MASK 0x15u /* PB0, PB2, PB4 */
#define WRONG_LED_MASK   0x2Au /* PB1, PB3, PB5 */

int main(void) {
    DDRB = 0xFF; /* PORTB drives the indicator LEDs */
    DDRD |= (1 << PD2) | (1 << PD3) | 0xF0; /* LCD control + data lines */
    twi_init();
    PCA9555_0_write(REG_CONFIGURATION_1, 0xF0); /* IO1[3:0] rows: output, IO1[7:4] columns: input */
    lcd_init(); /* clears whatever a previous program left on the LCD */
    PORTB = 0x00;

    const uint8_t team_code[2] = {'8', '3'}; /* Team 38 */
    uint8_t digit_buffer[2] = {0, 0};

    while (1) {
        uint8_t key = keypad_to_ascii();
        if (key == 0)
            continue;

        digit_buffer[1] = digit_buffer[0];
        digit_buffer[0] = key;

        if (digit_buffer[1] == 0)
            continue; /* still waiting on a second digit */

        uint8_t combination_ok = (digit_buffer[0] == team_code[0]) && (digit_buffer[1] == team_code[1]);

        if (combination_ok) {
            PORTB = CORRECT_LED_MASK;
            _delay_ms(CORRECT_HOLD_MS);
            PORTB = 0x00;
            _delay_ms(LOCKOUT_MS - CORRECT_HOLD_MS); /* pad out to the full lockout */
        } else {
            for (uint8_t rep = 0; rep < WRONG_FLASH_REPS; rep++) {
                PORTB = WRONG_LED_MASK;
                _delay_ms(WRONG_FLASH_MS);
                PORTB = 0x00;
                _delay_ms(WRONG_FLASH_MS);
            }
            _delay_ms(LOCKOUT_MS - (2u * WRONG_FLASH_REPS * WRONG_FLASH_MS)); /* pad out to the full lockout */
        }

        digit_buffer[0] = 0;
        digit_buffer[1] = 0;
    }
}
