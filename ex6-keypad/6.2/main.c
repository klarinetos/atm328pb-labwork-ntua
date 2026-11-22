#define F_CPU 16000000UL
#include<avr/io.h>
#include<util/delay.h>

#include "given.h"      /* given in the instructions (Ex4/Ex5/6.1's TWI+LCD driver) */
#include "keypad_6_1.h" /* the keypad-scanning library written for 6.1 */

int main(){
	DDRD=0xFF;												// Set PORTD as output
	twi_init();
	PCA9555_0_write(REG_CONFIGURATION_1, 0xF0); 			// Set EXT_PORT1_0-3 as output and EXT_PORT1_4-7 as input
	lcd_init();

uint8_t prev = 0;
uint8_t val;

while(1){
val = keypad_to_ascii();
if(val==prev)continue;
if(val){
prev = val;
lcd_clear_display();
lcd_data(val);}

}

return 0;
}
