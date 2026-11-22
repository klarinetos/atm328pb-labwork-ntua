/* Given in the instructions: the TWI/PCA9555 driver (ex6-instructions.pdf,
 * the same block as Ex5/6.1) plus the LCD driver (ex4-instructions.pdf,
 * handed out complete there -- added here just so main.c can clear
 * whatever's left on the LCD from a previous program at startup; 6.3
 * itself doesn't otherwise use the LCD). See ../walkthrough.md's "What
 * was given" and ../../ex4-adc-lcd/walkthrough.md.
 *
 * keypad_6_1.h has the keypad-scanning functions 6.1 wrote on top of this;
 * main.c has what's actually new for 6.3 (the combination lock). */

#ifndef GIVEN_H
#define GIVEN_H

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

#define PCA9555_0_ADDRESS 0x40       			// A0=A1=A2=0 by hardware
#define TWI_READ    1    						// reading from twi device
#define TWI_WRITE   0    						// writing to twi device
#define SCL_CLOCK  100000L  					// twi clock in Hz

//Fscl=Fcpu/(16+2*TWBR0_VALUE*PRESCALER_VALUE)
#define TWBR0_VALUE ((F_CPU/SCL_CLOCK)-16)/2

// PCA9555 REGISTERS
typedef enum {
  REG_INPUT_0                = 0,
  REG_INPUT_1                = 1,
  REG_OUTPUT_0               = 2,
  REG_OUTPUT_1               = 3,
  REG_POLARITY_INV_0         = 4,
  REG_POLARITY_INV_1         = 5,
  REG_CONFIGURATION_0    	 = 6,
  REG_CONFIGURATION_1        = 7
} PCA9555_REGISTERS;

//----------- Master Transmitter/Receiver -------------------
#define TW_START         0x08
#define TW_REP_START 	 0x10

//---------------- Master Transmitter ----------------------
#define TW_MT_SLA_ACK 	 0x18
#define TW_MT_SLA_NACK   0x20
#define TW_MT_DATA_ACK   0x28

//---------------- Master Receiver ----------------
#define TW_MR_SLA_ACK  	 0x40
#define TW_MR_SLA_NACK   0x48
#define TW_MR_DATA_NACK  0x58

#define TW_STATUS_MASK  0b11111000
#define TW_STATUS (TWSR0 & TW_STATUS_MASK)

//initialize TWI clock
void twi_init()
{
  TWSR0 = 0;                        // PRESCALER_VALUE=1
  TWBR0 = TWBR0_VALUE;              // SCL_CLOCK  100KHz
}

// Read one byte from the twi device (request more data from device)
unsigned char twi_readAck()
{
TWCR0 = (1<<TWINT) | (1<<TWEN) | (1<<TWEA);
while(!(TWCR0 & (1<<TWINT)));

return TWDR0;
}

//Read one byte from the twi device, read is followed by a stop condition
unsigned char twi_readNak()
{
TWCR0 = (1<<TWINT) | (1<<TWEN);
while(!(TWCR0 & (1<<TWINT)));

return TWDR0;
}

// Issues a start condition and sends address and transfer direction.
// return 0 = device accessible, 1 = failed to access device
unsigned char twi_start(unsigned char address)
{
   uint8_t   twi_status;

// send START condition
TWCR0 = (1<<TWINT) | (1<<TWSTA) | (1<<TWEN);

// wait until transmission completed
while(!(TWCR0 & (1<<TWINT)));

// check value of TWI Status Register.
twi_status = TW_STATUS & 0xF8;
if ((twi_status != TW_START) && (twi_status != TW_REP_START)) return 1;

// send device address
TWDR0 = address;
TWCR0 = (1<<TWINT) | (1<<TWEN);

// wail until transmission completed and ACK/NACK has been received
while(!(TWCR0 & (1<<TWINT)));

// check value of TWI Status Register.
twi_status = TW_STATUS & 0xF8;
if ( (twi_status != TW_MT_SLA_ACK) && (twi_status != TW_MR_SLA_ACK) )
    { return 1; }

return 0;
}

// Send start condition, address, transfer direction.
// Use ack polling to wait until device is ready
void twi_start_wait(unsigned char address)
{
    uint8_t   twi_status;
  while(1){

// send START condition
TWCR0 = (1<<TWINT) | (1<<TWSTA) | (1<<TWEN);

// wait until transmission completed
while(!(TWCR0 & (1<<TWINT)));

// check value of TWI Status Register.
twi_status = TW_STATUS & 0xF8;
if ( (twi_status != TW_START) && (twi_status != TW_REP_START)){ continue; }

// send device address
TWDR0 = address;
TWCR0 = (1<<TWINT) | (1<<TWEN);

// wail until transmission completed
while(!(TWCR0 & (1<<TWINT)));

// check value of TWI Status Register.
twi_status = TW_STATUS & 0xF8;
if ( (twi_status == TW_MT_SLA_NACK )||(twi_status ==TW_MR_DATA_NACK) )
{
     /* device busy, send stop condition to terminate write operation */
TWCR0 = (1<<TWINT) | (1<<TWEN) | (1<<TWSTO);

// wait until stop condition is executed and bus released
while(TWCR0 & (1<<TWSTO));

continue;

}
break;
     }
}


// Send one byte to twi device, Return 0 if write successful or 1 if write failed
unsigned char twi_write(unsigned char data)
{
// send data to the previously addressed device
TWDR0 = data;
TWCR0 = (1<<TWINT) | (1<<TWEN);

// wait until transmission completed
while(!(TWCR0 & (1<<TWINT)));

if( (TW_STATUS & 0xF8) != TW_MT_DATA_ACK) return 1;

return 0;
}

// Send repeated start condition, address, transfer direction
//Return: 0 device accessible
//        1 failed to access device
unsigned char twi_rep_start(unsigned char address)
{
    return twi_start(address);
}


// Terminates the data transfer and releases the twi bus
void twi_stop()
{
// send stop condition
TWCR0 = (1<<TWINT) | (1<<TWEN) | (1<<TWSTO);

// wait until stop condition is executed and bus released
while(TWCR0 & (1<<TWSTO));
}

void PCA9555_0_write(PCA9555_REGISTERS reg, uint8_t value)
{
      twi_start_wait(PCA9555_0_ADDRESS + TWI_WRITE);
      twi_write(reg);
      twi_write(value);
      twi_stop();
}

uint8_t PCA9555_0_read(PCA9555_REGISTERS reg)
{
uint8_t ret_val;

      twi_start_wait(PCA9555_0_ADDRESS + TWI_WRITE);
      twi_write(reg);
      twi_rep_start(PCA9555_0_ADDRESS + TWI_READ);
      ret_val = twi_readNak();
      twi_stop();

      return ret_val;
}

#endif /* GIVEN_H */
