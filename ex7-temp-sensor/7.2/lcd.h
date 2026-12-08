/* 16x2 character LCD, 4-bit interface on PORTD */

#ifndef LCD_H
#define LCD_H

#define LCD_RS PD2
#define LCD_E  PD3

/* sends a byte as two halves on PD7-PD4, upper half first,
   without disturbing PD0-PD3 */
static void write_2_nibbles(uint8_t data) {
    uint8_t previous = PIND & 0x0F;
    uint8_t next = previous | (data & 0xF0);
    PORTD = next;
    PORTD |= (1 << LCD_E);
    PORTD &= ~(1 << LCD_E);

    next = previous | ((data << 4) & 0xF0);
    PORTD = next;
    PORTD |= (1 << LCD_E);
    PORTD &= ~(1 << LCD_E);
}

/* prints one character at the cursor (RS = 1) */
void lcd_data(uint8_t data) {
    PORTD |= (1 << LCD_RS);
    write_2_nibbles(data);
    _delay_us(250);
}

/* sends one instruction (RS = 0); 5 ms is enough for every command
   to finish on this board, including cursor moves */
void lcd_command(uint8_t command) {
    PORTD &= ~(1 << LCD_RS);
    write_2_nibbles(command);
    _delay_ms(5);
}

/* blanks the screen and puts the cursor back at the start */
void lcd_clear_display(void) {
    lcd_command(0x01);
    _delay_ms(5);
}

/* power-up sequence: force 8-bit mode three times so the display is
   in a known state, then switch it to 4-bit mode and configure it */
void lcd_init(void) {
    _delay_ms(200);

    for (uint8_t i = 0; i < 3; i++) {
        PORTD = (PORTD & 0x0F) | 0x30;
        PORTD |= (1 << LCD_E);
        PORTD &= ~(1 << LCD_E);
        _delay_us(250);
    }

    PORTD = (PORTD & 0x0F) | 0x20;
    PORTD |= (1 << LCD_E);
    PORTD &= ~(1 << LCD_E);
    _delay_us(250);

    lcd_command(0x28); /* two lines, 5x8 font */
    lcd_command(0x0C); /* screen on, no cursor */
    lcd_clear_display();
    lcd_command(0x06); /* cursor moves right after each character */
}

#endif
