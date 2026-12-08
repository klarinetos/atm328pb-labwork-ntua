#define F_CPU 16000000UL
#include "../ntuaboard.h"

/* Ex4.2 (2026-27): every 0.5 s, poll the ADC on A2 (POT3) and print the
 * voltage V = ADC*5/1024 on the LCD to two decimal places, centered,
 * with a decimal point and a "V" unit suffix. No rounding.
 * See ../../ex4-adc-lcd/walkthrough.md. */

int main(void) {
    DDRD |= (1 << PD2) | (1 << PD3) | 0xF0; /* LCD control + data lines */
    adc_init(2); /* A2 (POT3 via jumper) */
    lcd_init();

    while (1) {
        adc_read8(); /* start + wait for one conversion (polls ADSC) */
        /* adc_init() left-adjusts the result, so the full 10-bit value
         * is the 16-bit ADC register shifted right by 6. */
        uint16_t raw = ADC >> 6;
        /* hundredths of a volt: ADC*500/1024 (0-499), truncated */
        uint16_t centivolts = (uint16_t)(((uint32_t) raw * 500) >> 10);

        lcd_clear_display();
        /* "D.DD V" is always exactly 6 characters -- center it on the
         * 16-column display: (16-6)/2 = 5 columns of padding. */
        lcd_command(0x85);
        lcd_data((uint8_t)('0' + centivolts / 100));
        lcd_data('.');
        lcd_data((uint8_t)('0' + (centivolts / 10) % 10));
        lcd_data((uint8_t)('0' + centivolts % 10));
        lcd_data(' ');
        lcd_data('V');

        _delay_ms(500);
    }
}
