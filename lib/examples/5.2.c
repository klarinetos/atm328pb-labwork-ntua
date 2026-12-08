#define F_CPU 16000000UL
#include "../ntuaboard.h"

/* Ex5.2 (2026-27): every 1 s, count how many of A-D (PINB[3:0]: A=PB0,
 * B=PB1, C=PB2, D=PB3) are 1. IO0_0 = 1 if the count is >= 3, IO0_1 = 1
 * if it is < 2 (both 0 otherwise), through the PCA9555. IO0_0/IO0_1 are
 * wired to LED_PD0/LED_PD1 (J18). See ../../ex5-i2c/walkthrough.md. */

int main(void) {
    twi_init();
    PCA9555_0_write(REG_CONFIGURATION_0, 0xFC); /* IO0_0, IO0_1 outputs */
    DDRB = 0x00;                                /* PORTB as input */

    while (1) {
        uint8_t val = PINB & 0x0F;
        uint8_t ones = 0;
        for (uint8_t i = 0; i < 4; i++)
            ones += (val >> i) & 0x01;

        uint8_t out = 0;
        if (ones >= 3)
            out |= 0x01; /* IO0_0 */
        if (ones < 2)
            out |= 0x02; /* IO0_1 */
        PCA9555_0_write(REG_OUTPUT_0, out);

        _delay_ms(1000);
    }
}
