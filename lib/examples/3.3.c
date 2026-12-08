#define F_CPU 16000000UL
#include "../ntuaboard.h"

/* Ex3.3 (2026-27): Timer1 Fast PWM on PB1 at 62500 Hz with two modes.
 * mode1: duty from DC_VALUE via a precomputed table -- 50% start, PB4 +6%
 * (max 98%), PB5 -6% (min 2%). mode2: duty follows POT1 (ADC0).
 * PD0 selects mode1, PD1 selects mode2. See ../../ex3-adc-pwm/walkthrough.md. */

/* OCR1A for 2%, 8%, ..., 98%: duty = (OCR1A+1)/256 */
static const uint8_t duty_table[] = {4, 19, 35, 50, 66, 81, 96, 112, 127,
                                     142, 158, 173, 188, 204, 219, 235, 250};
#define DC_STEPS (sizeof duty_table / sizeof duty_table[0]) /* 17 */

int main(void) {
    pwm1_init();  /* Fast PWM 8-bit, prescaler 1 -> 62500 Hz, PB1 output */
    adc_init(0);  /* POT1 = ADC0 */
    DDRD = 0x00;  /* PD0/PD1 mode buttons */

    uint8_t DC_VALUE = 8; /* 50% */
    uint8_t mode = 1;
    uint8_t prev = PINB & 0x30; /* PB4/PB5, 0 = pressed */

    while (1) {
        if (!(PIND & (1 << PD0)))
            mode = 1;
        if (!(PIND & (1 << PD1)))
            mode = 2;

        uint8_t now = PINB & 0x30;
        uint8_t pressed = prev & (uint8_t) ~now;
        prev = now;

        if (mode == 1) {
            if ((pressed & (1 << PB4)) && DC_VALUE < DC_STEPS - 1)
                DC_VALUE++;
            if ((pressed & (1 << PB5)) && DC_VALUE > 0)
                DC_VALUE--;
            pwm1_set_duty(duty_table[DC_VALUE]);
        } else {
            pwm1_set_duty(adc_read8()); /* POT1 -> 0-255 */
        }
        _delay_ms(10); /* also debounces the buttons */
    }
}
