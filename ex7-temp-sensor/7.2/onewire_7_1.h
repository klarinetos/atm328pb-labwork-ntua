/* DS18B20 on PD4 over 1-Wire: C versions of the handout's assembly
   routines, plus temperature() which reads a full measurement */

#ifndef ONEWIRE_7_1_H
#define ONEWIRE_7_1_H

uint8_t one_wire_reset(){
	DDRD |= (1 << PD4);					// take control of the line
	PORTD &= ~(1 << PD4);				// and hold it low
	_delay_us(480);						// for the reset pulse

	DDRD &= ~(1 << PD4);				// let go of the line
	PORTD &= ~(1 << PD4);				// with no internal pull-up
	_delay_us(100);						// and give the sensor time to answer

uint8_t input;
	input = PIND;
	_delay_us(380);						// let the reset slot run out
	input = input & (1 << PD4) ;
	if(input) return 0;					// line stayed high: nothing answered
	return 1;							// sensor pulled it low: it's there
}


uint8_t one_wire_receive_bit(){
	DDRD |= (1 << PD4);					// a read slot starts with
	PORTD &= ~(1 << PD4);				// a short low pulse
	_delay_us(2);

	DDRD &= ~(1 << PD4);				// then release the line
	PORTD &= ~(1 << PD4);				// and listen
	_delay_us(10);						// sample inside the valid window

uint8_t input;
	input = PIND;
	input = input & (1 << PD4) ;
	_delay_us(49);						// wait out the rest of the slot

	if(input) return 1;
	return 0;
}


void one_wire_transmit_bit(uint8_t bit){
	DDRD |= (1 << PD4);					// a write slot also starts with
	PORTD &= ~(1 << PD4);				// a short low pulse
	_delay_us(2);

	if(bit%2) {PORTD |= (1 << PD4);}	// then the line is held at
	else {PORTD &= ~(1 << PD4);}		// the value of the bit
	_delay_us(58);						// long enough for the sensor to read it

	DDRD &= ~(1 << PD4);				// release the line
	PORTD &= ~(1 << PD4);
	_delay_us(1);						// short recovery before the next slot
}


uint8_t one_wire_receive_byte(){

uint8_t result = 0;

for(int i = 0; i < 8; i++){				// least significant bit arrives first,
	result = result >> 1;				// so each new bit enters from the top
	if(one_wire_receive_bit()) result += 0x80;
}
return result;
}


void one_wire_transmit_byte(uint8_t byte){
for(int i = 0; i < 8; i++){				// least significant bit goes out first
	one_wire_transmit_bit(byte);
	byte = byte >> 1;
}
}


uint16_t temperature(){
	if(!one_wire_reset()) return 0x8000;	// no sensor on the line

	one_wire_transmit_byte(0xCC);			// skip ROM: there's only one device
	one_wire_transmit_byte(0x44);			// start a conversion
	while(!one_wire_receive_bit());			// reads 0 until the conversion ends

	one_wire_reset();
	one_wire_transmit_byte(0xCC);
	one_wire_transmit_byte(0xBE);			// read the scratchpad

	uint16_t low = one_wire_receive_byte();	// first byte: low half of the reading
	uint16_t high = one_wire_receive_byte();	// second byte: high half, with the sign
	return (high << 8) | low;
}

#endif
