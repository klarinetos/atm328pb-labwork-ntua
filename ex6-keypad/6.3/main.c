#define F_CPU 16000000UL

#include<avr/io.h>
#include<util/delay.h>
#include<avr/interrupt.h>

#include "given.h"      /* given in the instructions (Ex5/6.1's TWI driver) */
#include "keypad_6_1.h" /* the keypad-scanning library written for 6.1 */

const char team[]= {'8', '3'};							// Team 41
char input[]= {0,0};

void char_press(uint8_t character){
	input[1] = input[0];
	input[0] = character;
	if(!input[1]) {										// Still need one character
				return;
	}
	if(team[0]==input[0] && team[1]==input[1]){			// Correct password
		PORTB = 0x15;										// PB0, PB2, PB4 only
		_delay_ms(3000);
		PORTB = 0x00;
		_delay_ms(5000);									// pad out to the full 8s lockout below
	}
	else {												// False password
		for(int i = 0; i < 3; i++){							// 3x (1s on, 1s off) = 6s total
		PORTB = 0x2A;										// PB1, PB3, PB5 only
		_delay_ms(1000);
		PORTB = 0x00;
		_delay_ms(1000);
		}
		_delay_ms(2000);									// pad out to the full 8s lockout below
	}
	input[0]=0;											// Clear input
	input[1]=0;
	}


int main(){
	DDRB=0xFF;												// Set PORTB as output
	DDRD |= (1<<PD2)|(1<<PD3)|0xF0;							// LCD control + data lines
	twi_init();
	PCA9555_0_write(REG_CONFIGURATION_1, 0xF0); 			// Set EXT_PORT1_0-3 as output and EXT_PORT1_4-7 as input
	lcd_init();												// clears whatever a previous program left on the LCD
	PORTB = 0;

uint8_t val;

while(1){
	val = keypad_to_ascii();
	if(val) char_press(val);

}

return 0;
}
