#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>

/* Ex3.3 (2026-27): 3.1 in C with two modes for the LED brightness on
 * PB1 (8-bit Fast PWM, 62500 Hz):
 *   mode1 -- duty from DC_VALUE: PB4 +6% (max 98%), PB5 -6% (min 2%),
 *            OCR1A values from a precomputed table, starting at 50%
 *   mode2 -- duty follows POT1 (ADC0)
 * PD0 selects mode1, PD1 selects mode2. Starts in mode1. */

/* OCR1A for 2%, 8%, ..., 98%: duty = (OCR1A+1)/256 */
const uint8_t DC_TABLE[] = {4, 19, 35, 50, 66, 81, 96, 112, 127,
                            142, 158, 173, 188, 204, 219, 235, 250};
#define DC_STEPS (sizeof DC_TABLE / sizeof DC_TABLE[0])   /* 17 */
#define DC_50    8                                         /* index of 50% */

int main(void) {
    TCCR1A = (1 << WGM10) | (1 << COM1A1);   /* Fast PWM 8-bit, non-inverting */
    TCCR1B = (1 << WGM12) | (1 << CS10);     /* prescaler 1 -> 62500 Hz */
    ADMUX = (1 << REFS0) | (1 << ADLAR) | 0; /* AVcc ref, left-adjusted, ADC0 */
    ADCSRA = (1 << ADEN) | 0b111;            /* enable, prescaler 128 */

    DDRB = (1 << PB1);                       /* PB1 out, PB4/PB5 in */
    DDRD = 0x00;                             /* PD0/PD1 mode buttons in */

    uint8_t DC_VALUE = DC_50;
    uint8_t mode = 1;
    OCR1A = DC_TABLE[DC_VALUE];

    uint8_t prev = PINB & 0x30;              /* last PB4/PB5 state (0 = pressed) */

    while (1) {
        if (!(PIND & (1 << PD0)))
            mode = 1;
        if (!(PIND & (1 << PD1)))
            mode = 2;

        uint8_t now = PINB & 0x30;
        uint8_t pressed = prev & (uint8_t) ~now; /* falling edges */
        prev = now;

        if (mode == 1) {
            if ((pressed & (1 << PB4)) && DC_VALUE < DC_STEPS - 1)
                DC_VALUE++;                  /* +6% */
            if ((pressed & (1 << PB5)) && DC_VALUE > 0)
                DC_VALUE--;                  /* -6% */
            OCR1A = DC_TABLE[DC_VALUE];
        } else {
            ADCSRA |= (1 << ADSC);
            while (ADCSRA & (1 << ADSC))
                ;
            OCR1A = ADCH;                    /* POT1 -> 0-255 duty */
        }

        _delay_ms(10); /* also debounces the buttons */
    }
}
