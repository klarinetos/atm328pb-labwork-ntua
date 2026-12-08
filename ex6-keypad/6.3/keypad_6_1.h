/* The keypad-scanning library written for 6.1, carried over unchanged --
 * not new for 6.3. See ../6.1/main.c and ../walkthrough.md. Needs
 * given.h's PCA9555_0_read/write included first. */

#ifndef KEYPAD_6_1_H
#define KEYPAD_6_1_H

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
 * key was just pressed, or 0 if none was. Uses the edge-detect reading,
 * since presses shouldn't be counted twice for however long a key is
 * held. */
uint8_t keypad_to_ascii(void) {
    static const uint8_t key_codes[16] = {
        '1', '2', '3', 'A',
        '4', '5', '6', 'B',
        '7', '8', '9', 'C',
        '*', '0', '#', 'D'
    };
    uint16_t pressed_now = scan_keypad_rising_edge();
    for (uint8_t index = 0; index < 16; index++) {
        if (pressed_now & (1u << index))
            return key_codes[index];
    }
    return 0;
}

#endif /* KEYPAD_6_1_H */
