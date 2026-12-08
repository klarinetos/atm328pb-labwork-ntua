#define F_CPU 16000000UL
#include "../ntuaboard.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ex8.3: send temperature+pressure+status to the Gateway as JSON, show
 * its reply on the LCD as step "4.". See
 * ../../ex8-final-project/walkthrough.md.
 *
 * Unlike the original submission -- where the "NURSE CALL" status and a
 * keypad_to_ascii() call both existed but nothing ever wired them
 * together, so that status was dead code -- this version actually reads
 * the keypad: the key matching this team's last digit ('8', team 38) sets it,
 * '#' clears it back to OK.
 *
 * Row 2 of the LCD always shows the latest temperature and pressure
 * ("T:36.0C P:10.0"); row 1 shows the step number (and the server's
 * reply at step 4). */

static char line2[17];         /* row 2: latest temperature + pressure */
static int16_t temp_tenths;    /* temperature x10, deg C */
static uint8_t pressure_raw;   /* POT1, 0-255 */
static uint16_t pressure_tenths; /* pressure x10, cm H2O (0-20) */

/* Reads the DS18B20 and POT1 and rebuilds line2. */
static void read_sensors(void) {
    uint16_t raw = therm_read_temperature();
    /* +9.0C offset, tuned for ~27C room temperature -- see 8.2.c. */
    temp_tenths = (int16_t)(((int32_t) raw * 10) >> 4) + 90;
    pressure_raw = adc_read8();
    pressure_tenths = (uint16_t)(((uint32_t) pressure_raw * 200) / 255);
    snprintf(line2, sizeof line2, "T:%d.%dC P:%u.%u", temp_tenths / 10,
             abs(temp_tenths % 10), pressure_tenths / 10, pressure_tenths % 10);
}

/* Clears the LCD, writes "<n>." on row 1 and the readings on row 2, and
 * leaves the cursor on row 1 right after "<n>.".
 *
 * Re-runs lcd_init() every time instead of just clearing: the ESP's
 * activity (WiFi connect etc.) can disturb the LCD enough that it loses
 * its 4-bit nibble alignment, garbling every screen after step 1 until
 * it's re-initialized. lcd_init()'s 3x "8-bit mode" sequence resyncs it
 * from any state (and clears the display). */
static void step_screen(uint8_t n) {
    lcd_init();
    lcd_command(0xC0); /* row 2 */
    lcd_string((const unsigned char *) line2);
    lcd_command(0x80); /* back to row 1, column 1 */
    lcd_data((uint8_t)('0' + n));
    lcd_data('.');
}

/* Shows the ESP's answer to step n (1-3) after the "<n>.": "Success" or
 * "Fail" -- the ESP wraps it in quotes ("Success"), so search for the
 * word -- or, if it's neither, the reply itself (cut to fit row 1).
 * Held for 1.5 s so it can be read. */
static void step_result(uint8_t n, const unsigned char *reply) {
    step_screen(n);
    if (strstr((const char *) reply, "Success"))
        lcd_string((const unsigned char *) "Success");
    else if (strstr((const char *) reply, "Fail"))
        lcd_string((const unsigned char *) "Fail");
    else
        for (uint8_t i = 0; i < 14 && reply[i]; i++)
            lcd_data(reply[i]);
    _delay_ms(1500);
}

int main(void) {
    twi_init();
    PCA9555_0_write(REG_CONFIGURATION_1, 0xF0);
    DDRD |= (1 << PD2) | (1 << PD3) | 0xF0;
    lcd_init();
    USART_Init(MYUBRR);
    adc_init(0);

    uint8_t nurse_call = 0;
    read_sensors(); /* so row 2 isn't empty during the first steps 1-2 */

    while (1) {
        unsigned char reply[64];

        step_screen(1);
        usart_command((const unsigned char *) "ESP:connect", reply, sizeof reply);
        step_result(1, reply);

        step_screen(2);
        usart_command((const unsigned char *) "ESP:url:\"http://192.168.1.250:5000/data\"",
                      reply, sizeof reply);
        step_result(2, reply);

        read_sensors(); /* 8.2: temperature + pressure */

        uint8_t key = keypad_to_ascii();
        if (key == '8')
            nurse_call = 1;
        else if (key == '#')
            nurse_call = 0;

        const char *status = "OK";
        if (nurse_call)
            status = "NURSE CALL";
        else if (temp_tenths < 340 || temp_tenths > 370)
            status = "CHECK TEMP";
        else if (pressure_raw < 51 || pressure_raw > 153)
            status = "CHECK PRESSURE";

        char payload[160];
        sprintf(payload,
                "ESP:payload:[{\"name\":\"temperature\",\"value\":\"%d.%d\"},"
                "{\"name\":\"pressure\",\"value\":\"%d.%d\"},"
                "{\"name\":\"team\",\"value\":\"38\"},"
                "{\"name\":\"status\",\"value\":\"%s\"}]",
                temp_tenths / 10, abs(temp_tenths % 10), pressure_tenths / 10,
                pressure_tenths % 10, status);

        step_screen(3);
        usart_command((const unsigned char *) payload, reply, sizeof reply);
        step_result(3, reply);

        usart_command((const unsigned char *) "ESP:transmit", reply, sizeof reply);
        step_screen(4); /* after the reply: the transmit's WiFi traffic can't garble it */
        lcd_string(reply);

        _delay_ms(2000);
    }
}
