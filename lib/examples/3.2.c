#define F_CPU 16000000UL
#include "../ntuaboard.h"

/* Ex3.2 (2026-27): Timer1 Fast PWM on PB1 at 62500 Hz, duty from a
 * precomputed table: starts at 50%, PB4 +6% (max 98%), PB5 -6% (min 2%).
 * Every ~100 ms: 16 10-bit readings of the PB1_PWM filter output (PC1 =
 * ADC1 on the ntuAboard_G1) averaged by >> 4, and one LED on PD0-PD4 for
 * the band 0-199 / 200-399 / 400-599 / 600-799 / 800+.
 * See ../../ex3-adc-pwm/walkthrough.md. */

/* OCR1A for 2%, 8%, ..., 98%: duty = (OCR1A+1)/256 */
static const uint8_t duty_table[] = {4, 19, 35, 50, 66, 81, 96, 112, 127,
                                     142, 158, 173, 188, 204, 219, 235, 250};
#define DC_STEPS (sizeof duty_table / sizeof duty_table[0]) /* 17 */

int main(void) {
    pwm1_init();  /* Fast PWM 8-bit, prescaler 1 -> 62500 Hz, PB1 output */
    adc_init(1);  /* ADC1 = PB1_PWM filter output */
    DDRD = 0x1F;  /* LEDs PD0-PD4 */

    uint8_t dc = 8; /* 50% */
    pwm1_set_duty(duty_table[dc]);

    uint8_t prev = PINB & 0x30; /* PB4/PB5, 0 = pressed */
    uint8_t ticks = 0;

    while (1) {
        uint8_t now = PINB & 0x30;
        uint8_t pressed = prev & (uint8_t) ~now; /* act once per press */
        prev = now;
        if ((pressed & (1 << PB4)) && dc < DC_STEPS - 1)
            dc++;
        if ((pressed & (1 << PB5)) && dc > 0)
            dc--;
        pwm1_set_duty(duty_table[dc]);

        if (++ticks >= 10) { /* every 10 x 10 ms = 100 ms */
            ticks = 0;
            uint16_t sum = 0;
            for (uint8_t i = 0; i < 16; i++) {
                adc_read8();     /* start + wait for one conversion */
                sum += ADC >> 6; /* full 10-bit value (left-adjusted) */
            }
            uint16_t value = sum >> 4;

            uint8_t led = (uint8_t)(value / 200);
            if (led > 4)
                led = 4;
            PORTD = (uint8_t)(1 << led);
        }
        _delay_ms(10); /* also debounces the buttons */
    }
}
