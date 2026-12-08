#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

#include "lcd.h"
#include "onewire_7_1.h"
#include "helpers.h"

int main(void) {
    /* PD2 (RS), PD3 (E) and PD4-PD7 (data) drive the LCD */
    DDRD |= (1 << PD2) | (1 << PD3) | 0xF0;
    lcd_init();

    while (1) {
        uint16_t raw = temperature();

        /* the sensor shares PD4 with the LCD and leaves it as an input
           after every reading, so make the LCD pins outputs again */
        DDRD |= (1 << PD2) | (1 << PD3) | 0xF0;

        lcd_clear_display();

        if (raw == 0x8000) {
            lcd_write_centered(0, "NO Device");
        } else {
            /* 16 steps per degree: dropping the 4 fraction bits leaves
               whole degrees Celsius, with the sign kept */
            int16_t celsius = (int16_t) raw >> 4;
            int16_t fahrenheit = (int16_t) (celsius * 9 / 5 + 32);
            show_temp(0, celsius, 'C');
            show_temp(1, fahrenheit, 'F');
        }
        _delay_ms(1000); /* refresh once per second */
    }
}
