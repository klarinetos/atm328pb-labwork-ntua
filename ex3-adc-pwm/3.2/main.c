#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>

/* Ex3.2 (2026-27): 3.1 in C -- 8-bit Fast PWM on PB1 (OC1A) at
 * 16 MHz / 256 = 62500 Hz, duty starting at 50%, PB4 +6% (max 98%),
 * PB5 -6% (min 2%), OCR1A values precomputed in a table.
 * Plus: every ~100 ms the ADC reads the PB1_PWM filter's DC output (PC1 =
 * ADC1 on the ntuAboard_G1) at 10 bits, averages 16 readings (sum >> 4),
 * and lights one LED on PORTD:
 *     0- 199 -> PD0,  200-399 -> PD1,  400-599 -> PD2,
 *   600- 799 -> PD3,  800+    -> PD4
 * (flicker at the band edges is normal, per the sheet).
 * Wiring: A1 jumpered to the PB1_PWM filter, J5 fitted. */

/* OCR1A for 2%, 8%, ..., 98%: duty = (OCR1A+1)/256 */
const uint8_t DC_TABLE[] = {4, 19, 35, 50, 66, 81, 96, 112, 127,
                            142, 158, 173, 188, 204, 219, 235, 250};
#define DC_STEPS (sizeof DC_TABLE / sizeof DC_TABLE[0])   /* 17 */
#define DC_50    8                                         /* index of 50% */

static uint16_t adc_read10(void) {
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC))
        ;
    return ADC; /* ADCL then ADCH, right-adjusted 0-1023 */
}

int main(void) {
    TCCR1A = (1 << WGM10) | (1 << COM1A1); /* Fast PWM 8-bit, non-inverting */
    TCCR1B = (1 << WGM12) | (1 << CS10);   /* prescaler 1 -> 62500 Hz */
    ADMUX = (1 << REFS0) | 1;              /* AVcc ref, right-adjusted, ADC1 */
    ADCSRA = (1 << ADEN) | 0b111;          /* enable, prescaler 128 */

    DDRB = (1 << PB1);                     /* PB1 out, PB4/PB5 in */
    DDRD = 0x1F;                           /* PD0-PD4 LEDs */

    uint8_t DC_VALUE = DC_50;
    OCR1A = DC_TABLE[DC_VALUE];

    uint8_t prev = PINB & 0x30;            /* last PB4/PB5 state (0 = pressed) */
    uint8_t ticks = 0;

    while (1) {
        /* buttons: act once per press (on the falling edge) */
        uint8_t now = PINB & 0x30;
        uint8_t pressed = prev & (uint8_t) ~now;
        prev = now;
        if ((pressed & (1 << PB4)) && DC_VALUE < DC_STEPS - 1)
            DC_VALUE++;                    /* +6% */
        if ((pressed & (1 << PB5)) && DC_VALUE > 0)
            DC_VALUE--;                    /* -6% */
        OCR1A = DC_TABLE[DC_VALUE];

        /* every 10 x 10 ms = 100 ms: average 16 readings, pick the LED */
        if (++ticks >= 10) {
            ticks = 0;
            uint16_t sum = 0;
            for (uint8_t i = 0; i < 16; i++)
                sum += adc_read10();
            uint16_t ADCvalue = sum >> 4;  /* /16 by shifting */

            uint8_t led;
            if (ADCvalue < 200)      led = 0;
            else if (ADCvalue < 400) led = 1;
            else if (ADCvalue < 600) led = 2;
            else if (ADCvalue < 800) led = 3;
            else                     led = 4;
            PORTD = (uint8_t)(1 << led);
        }

        _delay_ms(10); /* also debounces the buttons */
    }
}
