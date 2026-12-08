#define F_CPU 16000000UL
#include "../ntuaboard.h"

/* Ex5.3 (2026-27): keypad keys "1" "2" "3" "A" light LEDs PD0-PD3, which
 * are wired to the PCA9555's IO0_0-IO0_3 (J18); no key -> all off. Only
 * IO1_3 (the row holding those four keys) is an output, driven low; the
 * columns IO1_4-IO1_7 are inputs (a pressed key reads 0).
 * See ../../ex5-i2c/walkthrough.md. */

int main(void) {
    twi_init();
    PCA9555_0_write(REG_CONFIGURATION_0, 0x00); /* IO0 as output */
    PCA9555_0_write(REG_CONFIGURATION_1, 0xF7); /* IO1_3 out, IO1_4-7 in */
    PCA9555_0_write(REG_OUTPUT_1, 0x00);        /* IO1_3 = 0 */

    while (1) {
        uint8_t cols = PCA9555_0_read(REG_INPUT_1) >> 4;
        PCA9555_0_write(REG_OUTPUT_0, (uint8_t)(~cols) & 0x0F);
    }
}
