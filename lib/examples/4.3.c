#define F_CPU 16000000UL
#include "../ntuaboard.h"

/* Ex4.3 (2026-27): CO monitor. The sensor (simulated by a pot) is on A2;
 * every ~100 ms its level is read and shown on LEDs PB0-PB5. Above 75 ppm
 * the LCD says "GAS DETECTED" and the LEDs blink (still showing the
 * level); back under 75 ppm they stop blinking and the LCD says "CLEAR".
 *
 * ULPSM-CO-968-001 at 20C/40%: Vgas = Vgas0 + ppm * M, with Vgas0 = 0.1 V
 * and M = 129 nA/ppm * 100 kV/A (the module's TIA gain) = 12.9 mV/ppm,
 * so ppm = (Vgas - 0.1 V) / 12.9 mV and 75 ppm is ~1.07 V.
 *
 * Wiring: the sheet says POT4, but on the ntuAboard_G1 POT4 can only be
 * jumpered to A3 -- use POT3 -> A2. See ../../ex4-adc-lcd/walkthrough.md. */

#define ALARM_PPM 75

/* ppm from a 10-bit reading: mV = ADC*5000/1024, ppm = (mV-100)*10/129 */
static uint16_t read_ppm(void) {
    adc_read8();
    uint16_t raw = ADC >> 6; /* full 10-bit value (left-adjusted) */
    uint16_t mv = (uint16_t)(((uint32_t) raw * 5000) >> 10);
    if (mv <= 100)
        return 0;
    return (uint16_t)(((uint32_t)(mv - 100) * 10) / 129);
}

/* 1 LED per 25 ppm, PB0 upwards, all 6 from 126 ppm. */
static uint8_t level_leds(uint16_t ppm) {
    uint8_t n = (uint8_t)((ppm + 24) / 25);
    if (n > 6)
        n = 6;
    return (uint8_t)((1 << n) - 1);
}

int main(void) {
    DDRB = 0x3F;                            /* LEDs PB0-PB5 */
    DDRD |= (1 << PD2) | (1 << PD3) | 0xF0; /* LCD */
    adc_init(2);                            /* A2 */
    lcd_init();
    lcd_string((const unsigned char *) "CLEAR");

    uint8_t alarm = 0;
    uint8_t tick = 0;

    while (1) {
        uint16_t ppm = read_ppm();
        uint8_t leds = level_leds(ppm);

        if (ppm > ALARM_PPM && !alarm) {
            alarm = 1;
            lcd_clear_display();
            lcd_string((const unsigned char *) "GAS DETECTED");
        } else if (ppm <= ALARM_PPM && alarm) {
            alarm = 0;
            lcd_clear_display();
            lcd_string((const unsigned char *) "CLEAR");
        }

        /* Alarm: blink the level, ~300 ms on / ~300 ms off. */
        if (alarm && (tick / 3) % 2)
            PORTB = 0x00;
        else
            PORTB = leds;

        tick++;
        _delay_ms(100);
    }
}
