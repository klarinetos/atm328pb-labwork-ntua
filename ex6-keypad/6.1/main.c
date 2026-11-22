#define F_CPU 16000000UL

#include<avr/io.h>
#include<util/delay.h>
#include<avr/interrupt.h>

#include "given.h" /* the handed-out TWI/PCA9555 driver -- see given.h */

uint8_t scan_row(uint8_t row){

uint8_t temp = 0x01;
	temp = temp << (row - 1); 							//
	PCA9555_0_write(REG_OUTPUT_1, ~temp);				// output zero to bit IO1_row
	temp = PCA9555_0_read(REG_INPUT_1);
	temp = ~temp;
	temp = temp >> 4;
	return temp;										// return the state of the pressed buttons

}


uint16_t scan_keypad(){

uint16_t result = 0x00;
	for(uint8_t i = 1; i < 5; i++){
		result = result << 4;
		result += scan_row(i);
		}
	return result;
}

// Returns the buttons that are pressed for the first time
uint16_t scan_keypad_rising_edge(){
	static uint16_t pressed = 0x00;
	uint16_t bounce, temp;

	bounce = scan_keypad();
	_delay_ms(15);
	temp = scan_keypad();
	bounce = (bounce ^ temp);								//
	bounce = ~bounce;										//
	bounce = bounce & temp;									// Keep only the bits that haven't changed for debouncing

	temp = pressed ^ bounce;
	temp = temp & bounce;									// Keep only the bits that changed from 0 -> 1 (were pressed now)
	pressed = bounce;
	return temp;
}

// Returns the buttons that are still pressed
uint16_t scan_keypad_pressed(){
	uint16_t bounce;
	uint16_t temp;

	bounce = scan_keypad();
	_delay_ms(15);
	temp = scan_keypad();
	bounce = (bounce ^ temp);								//
	bounce = ~bounce;										//
	bounce = bounce & temp;									// Keep only the bits that haven't changed for debouncing

	return bounce;
}


uint8_t keypad_to_ascii(){
	const uint8_t codes[] = {'1', '2', '3', 'A', '4', '5', '6', 'B', '7', '8', '9', 'C', '*', '0', '#', 'D'};
	uint8_t counter = 0;
	uint16_t keypad = scan_keypad_pressed();
	//uint16_t keypad = scan_keypad_rising_edge();
	while(counter<16){
		if(keypad%2){return codes[counter];}
		keypad = keypad >> 1;
		counter++;
	}
	return 0;
}

int main(void) {

 twi_init();
	PCA9555_0_write(REG_CONFIGURATION_1, 0xF0); 			// Set EXT_PORT1_0 as output and EXT_PORT1_4-7 as input
	DDRB=0xFF;												// Set PORTB as output

	uint8_t val = 0x00;

	while(1){
		val = keypad_to_ascii();
		if(val=='A') val = 0x01;
		else if(val=='B') val = 0x02;
		else if(val=='C') val = 0x04;
		else if(val=='D') val = 0x08;
		else val = 0;

		PORTB = val;										// Output result
	}



return 0;
}
