#define F_CPU 16000000UL
#include "../ntuaboard.h"
#include <string.h>

/* Ex8.1: connect the ESP8266 and set its target URL, showing each step's
 * Success/Fail on the LCD as "1.Success"/"2.Fail" etc.
 * See ../../ex8-final-project/walkthrough.md. */

static void step(uint8_t n, const unsigned char *command) {
    unsigned char reply[32];
    usart_command(command, reply, sizeof reply);

    lcd_clear_display();
    lcd_data((uint8_t)('0' + n));
    lcd_data('.');
    /* The ESP's reply may come wrapped in quotes ("Success", per the
     * example exchange in ex8-instructions.pdf), so search for the word
     * instead of checking the first character. Anything that's neither
     * word is shown raw on row 2, so an unexpected reply is visible
     * instead of being reported as a plain Fail. */
    if (reply[0] == '\0') { /* usart_receive_str() timed out -- nothing answered */
        lcd_string((const unsigned char *) "TIMEOUT");
    } else if (strstr((const char *) reply, "Success")) {
        lcd_string((const unsigned char *) "Success");
    } else if (strstr((const char *) reply, "Fail")) {
        lcd_string((const unsigned char *) "Fail");
    } else {
        lcd_data('?');
        lcd_command(0xC0); /* row 2, column 0 */
        for (uint8_t i = 0; i < 16 && reply[i]; i++)
            lcd_data(reply[i]);
    }
    _delay_ms(2000);
}

int main(void) {
    DDRD |= (1 << PD2) | (1 << PD3) | 0xF0;
    lcd_init();
    USART_Init(MYUBRR);

    while (1) {
        step(1, (const unsigned char *) "ESP:connect");
        step(2, (const unsigned char *) "ESP:url:\"http://192.168.1.250:5000/data\"");
    }
}
