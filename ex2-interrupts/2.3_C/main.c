/*
 * Exercise 2.3 (C) - timed light
 *
 * A press of PD3 (INT1) turns the light (PB0) on for 3 s. Each press,
 * even while it is already on, first flashes PB5-PB0 for 0.5 s, then
 * keeps only PB0 on, and restarts the 3 s.
 *
 * The ISR only debounces and sets `pressed`; main() does the timing and
 * starts over whenever `pressed` is set again.
 */
#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

#define FLASH_MS   500
#define TICK_MS    100
#define HOLD_TICKS 25            /* 25 x 100 ms = 2.5 s after the flash */

static volatile uint8_t pressed;

ISR(INT1_vect)
{
    do {                         /* debounce: wait for INTF1 to stay clear */
        EIFR = (1 << INTF1);
        _delay_ms(5);
    } while (EIFR & (1 << INTF1));

    pressed = 1;
}

int main(void)
{
    DDRB  = 0xFF;                /* LEDs */
    PORTB = 0x00;
    DDRD  = 0x00;
    PORTD = (1 << PD3);          /* pull-up on the button */

    EICRA = (1 << ISC11);        /* INT1 on falling edge */
    EIMSK = (1 << INT1);
    sei();

    while (1) {
        if (!pressed)
            continue;

restart:
        pressed = 0;
        PORTB = 0x3F;            /* PB5-PB0 */
        _delay_ms(FLASH_MS);
        PORTB = 0x01;            /* only PB0 */

        for (uint8_t t = 0; t < HOLD_TICKS; t++) {
            _delay_ms(TICK_MS);
            if (pressed)         /* pressed again -> renew */
                goto restart;
        }
        PORTB = 0x00;            /* 3 s passed: light off */
    }
}
