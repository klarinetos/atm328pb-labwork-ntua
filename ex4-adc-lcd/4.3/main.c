#define F_CPU 16000000UL
#include<avr/io.h>
#include<util/delay.h>
#include<avr/interrupt.h>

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

}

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


void lcd_string(unsigned char *str){
lcd_clear_display();
int i=0;
while(str[i]){
lcd_data(str[i]);
i++;
}
}


/* Ex4.3 (2026-27): CO monitor. Sensor (simulated by a pot) on A2, read
 * every ~100 ms; its level is always shown on LEDs PB0-PB5. Above 75 ppm
 * the LCD says "GAS DETECTED" and the LEDs blink (still showing the
 * level); back at or under 75 ppm they stop blinking and it says "CLEAR".
 *
 * ULPSM-CO-968-001 at 20C/40%: Vgas = Vgas0 + ppm*M, Vgas0 = 0.1 V,
 * M = 129 nA/ppm * 100 kV/A (the module's TIA gain) = 12.9 mV/ppm,
 * so ppm = (Vgas - 0.1 V)/12.9 mV and 75 ppm is ~1.07 V.
 * Wiring: the sheet says POT4, but on the ntuAboard_G1 POT4 only reaches
 * A3 -- use POT3 -> A2. */

#define ALARM_PPM 75

uint16_t read_ppm(void){
ADCSRA |= (1<<ADSC);
while(ADCSRA & (1<<ADSC));
uint16_t mv = (uint16_t)(((uint32_t)ADC * 5000) >> 10);	// millivolts
if(mv <= 100) return 0;
return (uint16_t)(((uint32_t)(mv - 100) * 10) / 129);	// ppm
}

uint8_t level_leds(uint16_t ppm){		// 1 LED per 25 ppm, PB0 upwards
uint8_t n = (uint8_t)((ppm + 24) / 25);
if(n > 6) n = 6;
return (uint8_t)((1 << n) - 1);
}

int main(){

ADMUX = (1<<REFS0) | 2;				// AVcc (5V) ref, right-adjusted (10-bit), ADC2
ADCSRA = (1<<ADEN) | 0b111;			// enable, prescaler 128 (125 kHz)

DDRB = 0x3F;						// LEDs PB0-PB5
DDRD = 0xFF;						// LCD on PORTD
lcd_init();
_delay_ms(100);
lcd_string((unsigned char *)"CLEAR");

uint8_t alarm = 0;
uint8_t tick = 0;

while(1){
uint16_t ppm = read_ppm();

if(ppm > ALARM_PPM && !alarm){
alarm = 1;
lcd_string((unsigned char *)"GAS DETECTED");
}
else if(ppm <= ALARM_PPM && alarm){
alarm = 0;
lcd_string((unsigned char *)"CLEAR");
}

if(alarm && (tick / 3) % 2)			// alarm: blink, ~300 ms on / ~300 ms off
PORTB = 0x00;
else
PORTB = level_leds(ppm);

tick++;
_delay_ms(100);						// every ~100 ms
}

return 0;
}
