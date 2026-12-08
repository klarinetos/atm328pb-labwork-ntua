#define F_CPU 16000000UL
#include<avr/io.h>
#include<util/delay.h>

void enable_pulse(void);

void write_2_nibbles(unsigned char data){

unsigned char previous, next;
previous = PIND;
previous &= 0x0F;
next = previous;
previous += (data & 0xF0);		// data_high_byte
PORTD = previous;
enable_pulse();
data &= 0x0F ;					// data_low_byte
data = data << 4 ;
next += data;
PORTD = next;
enable_pulse();

}

void lcd_data(unsigned char data){

PORTD |= 0b00000100;			// LCD_RS=1(PD2=1), Data 
write_2_nibbles(data);
_delay_us(250);


}

void lcd_command(unsigned char command){

PORTD &= 0b11111011;				//LCD_RS=0(PD2=0), Instruction
write_2_nibbles(command);
_delay_us(250);

return;}

void lcd_clear_display(){

lcd_command(0x01);
_delay_ms(5);


}

void lcd_init(){

_delay_ms(200);
unsigned char temp = 0x30;
PORTD = temp;
enable_pulse();
for(int i=2; i>0; i--){
_delay_us(250);
PORTD = temp;					// command to switch to 8 bit mode 
enable_pulse();}
_delay_us(250);
temp = 0x20;
PORTD = temp;					// command to switch to 4 bit mode 
enable_pulse();
_delay_us(250);
lcd_command(0x28);				// 5x8 dots, 2 lines
lcd_command(0x0C);				// dislay on, cursor off
lcd_clear_display();
lcd_command(0x06);				// Increase address, no display shift


}


void enable_pulse(){
PORTD |= 0b00001000;			// Enable Pulse
_delay_us(1);
PORTD &= 0b11110111;			// Disable Pulse
}

/* Ex4.2 (2026-27): like 4.1 (POT3 -> A2, a conversion every 0.5 s) but
 * polling ADSC instead of the ADC interrupt. Prints VIN = ADC*5/1024
 * with two decimals ("2.56V"), no rounding, from row 1 column 1. */
int main(){

ADMUX = (1<<REFS0) | 2;				// AVcc (5V) ref, right-adjusted (10-bit), ADC2
ADCSRA = (1<<ADEN) | 0b111;			// enable, prescaler 128 (125 kHz)

DDRD = 0xFF;						// LCD on PORTD
lcd_init();
_delay_ms(100);

while(1)
{
ADCSRA |= (1<<ADSC);				// start a conversion
while(ADCSRA & (1<<ADSC));			// polling: wait until ADSC = 0

uint16_t adc = ADC;					// 0-1023
uint16_t cv = (uint16_t)(((uint32_t)adc * 500) >> 10);	// hundredths of a volt, 0-499

lcd_clear_display();
lcd_data('0' + cv / 100);			// integer part
lcd_data('.');
lcd_data('0' + (cv / 10) % 10);		// 1st decimal
lcd_data('0' + cv % 10);			// 2nd decimal
lcd_data('V');

_delay_ms(500);						// every 0.5 s
}

return 0;
}
