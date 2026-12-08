#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

#include "given.h" /* the handed-out TWI/PCA9555 driver -- see given.h */

#define SETTLE_DELAY_MS 15
#define ROW_COUNT 4
#define BITS_PER_ROW 4

/* Drives one keypad row low on the port expander's IO1 output nibble,
 * then reads back which of its 4 columns got pulled low with it
 * (active-low wiring, so the raw read is inverted). */
uint8_t scan_row(uint8_t row_number) {
    uint8_t select_mask = (uint8_t)(1u << (row_number - 1));
    PCA9555_0_write(REG_OUTPUT_1, (uint8_t) ~select_mask);
    uint8_t raw_columns = PCA9555_0_read(REG_INPUT_1);
    return (uint8_t)((~raw_columns) >> 4);
}

/* Scans rows 4 down to 1, placing each row's 4-bit column reading at
 * its own fixed offset in the result (row 4 at bits 0-3, row 1 at bits
 * 12-15) -- equivalent to a left-shift accumulator, just built with
 * explicit placement instead. */
uint16_t scan_keypad(void) {
    uint16_t state = 0;
    for (int8_t row_number = ROW_COUNT; row_number >= 1; row_number--) {
        uint8_t shift_amount = (uint8_t)((ROW_COUNT - row_number) * BITS_PER_ROW);
        state |= (uint16_t)((uint16_t) scan_row((uint8_t) row_number) << shift_amount);
    }
    return state;
}

/* Debounces by taking two scans SETTLE_DELAY_MS apart and keeping, bit
 * by bit, only the keys that read identically pressed in both. */
static uint16_t read_settled_keys(void) {
    uint16_t first_sample = scan_keypad();
    _delay_ms(SETTLE_DELAY_MS);
    uint16_t second_sample = scan_keypad();

    uint16_t settled = 0;
    for (uint8_t bit = 0; bit < 16; bit++) {
        uint16_t mask = (uint16_t)(1u << bit);
        if ((first_sample & mask) == (second_sample & mask) && (second_sample & mask))
            settled |= mask;
    }
    return settled;
}

/* Keys currently held down (level-detect). */
uint16_t scan_keypad_pressed(void) {
    return read_settled_keys();
}

/* Keys newly pressed since the last call (edge-detect) -- each
 * physical press is reported exactly once, regardless of how long the
 * key is then held. */
uint16_t scan_keypad_rising_edge(void) {
    static uint16_t held_last_time = 0;
    uint16_t held_now = read_settled_keys();
    uint16_t just_pressed = (uint16_t)((held_last_time ^ held_now) & held_now);
    held_last_time = held_now;
    return just_pressed;
}

/* Decodes the keypad state to the ASCII character of whichever single
 * key is pressed, or 0 if none is. Uses the level-detect reading, since
 * 6.1(e) needs to know a key is *still* held, not just that it was
 * pressed. */
uint8_t keypad_to_ascii(void) {
    static const uint8_t key_codes[16] = {
        '1', '2', '3', 'A',
        '4', '5', '6', 'B',
        '7', '8', '9', 'C',
        '*', '0', '#', 'D'
    };
    uint16_t held = scan_keypad_pressed();
    for (uint8_t index = 0; index < 16; index++) {
        if (held & (1u << index))
            return key_codes[index];
    }
    return 0;
}

#define LED_A (1u << 0)
#define LED_B (1u << 1)
#define LED_C (1u << 2)
#define LED_D (1u << 3)

int main(void) {
    twi_init();
    PCA9555_0_write(REG_CONFIGURATION_1, 0xF0); /* IO1[3:0] rows: output, IO1[7:4] columns: input */
    DDRB = 0xFF; /* PB0-PB3 drive the four indicator LEDs */

    while (1) {
        uint8_t leds;
        switch (keypad_to_ascii()) {
            case 'A': leds = LED_A; break;
            case 'B': leds = LED_B; break;
            case 'C': leds = LED_C; break;
            case 'D': leds = LED_D; break;
            default:  leds = 0;     break;
        }
        PORTB = leds;
    }
}
