.include "m328PBdef.inc"

.equ PD0=0
.equ PD1=1
.equ PD2=2
.equ PD3=3
.equ PD4=4
.equ PD5=5
.equ PD6=6
.equ PD7=7

.org 0x0
    rjmp reset
.org 0x2A
	rjmp ADCint
	reti
	
	
reset:

	ldi r24, LOW(RAMEND)
	out SPL, r24
	ldi r24, HIGH(RAMEND)
	out SPH, r24			;Initialize Stack Pointer
	ser r24
    out DDRD, r24 				; set PORTD as output
	out DDRB, r24

; Ex4.1 (2026-27): POT3 -> A2 (jumper). A conversion of A2 is started
; every 0.5 s by the main loop; the ADC-complete interrupt (vector 0x2A)
; reads the 10-bit result and prints VIN = ADC*5/1024 on the LCD, from
; the first character of row 1, with two decimals (e.g. "2.56V", no
; rounding).
ldi r16, 0b01000010			; REFS=01 (AVcc=5V), ADLAR=0 (10-bit, right-adjusted), MUX=0010 (A2)
sts ADMUX, r16
ldi r16, 0b10001111			; ADEN=1, ADIE=1, prescaler 128 (125 kHz)
sts ADCSRA, r16
rcall lcd_init
ldi r24, low(100)
ldi r25, high(100) 			; delay 100 mS
rcall wait_msec
sei

main:
	lds r16, ADCSRA
	ori r16, (1<<ADSC)
	sts ADCSRA, r16			; start a conversion of A2
	ldi r24, low(500)
	ldi r25, high(500)
	rcall wait_msec			; every 0.5 s
	rjmp main


; ---------------------------------------------------------------------
; ADC conversion complete: V*100 = ADC*500/1024 (0..499), printed as
; "d.ddV". Saves everything it touches -- main may be in the middle of
; wait_msec (r24/r25) when this fires.
; ---------------------------------------------------------------------
ADCint:
	push r0
	push r1
	push r16
	push r17
	push r18
	push r19
	push r20
	push r21
	push r22
	push r23
	push r24
	push r25
	in r16, SREG
	push r16

	lds r16, ADCL			; ADCL first, then ADCH (hardware order)
	lds r17, ADCH			; r17:r16 = ADC (0..1023)

	; r20:r19:r18 = ADC * 500  (500 = 0x01F4)
	ldi r22, low(500)
	ldi r23, high(500)
	clr r20
	mul r16, r22			; ADCL*0xF4
	mov r18, r0
	mov r19, r1
	mul r17, r22			; ADCH*0xF4 (<<8)
	add r19, r0
	adc r20, r1
	mul r16, r23			; ADCL*0x01 (<<8)
	add r19, r0
	adc r20, r1
	mul r17, r23			; ADCH*0x01 (<<16)
	add r20, r0

	; /1024: drop r18 (/256), then shift r20:r19 right twice (/4)
	lsr r20
	ror r19
	lsr r20
	ror r19				; r20:r19 = V*100 (0..499)

	; hundreds digit (volts)
	clr r21
	clr r22
hundreds:
	cpi r19, 100
	cpc r20, r22
	brlo tens_start
	subi r19, 100
	sbci r20, 0
	inc r21
	rjmp hundreds
tens_start:				; r19 < 100 now
	clr r23
tens:
	cpi r19, 10
	brlo print
	subi r19, 10
	inc r23
	rjmp tens

print:					; r21 = volts, r23 = tenths, r19 = hundredths
	rcall lcd_clear_display		; start from row 1, column 1
	mov r24, r21
	subi r24, -'0'
	rcall lcd_data
	ldi r24, '.'
	rcall lcd_data
	mov r24, r23
	subi r24, -'0'
	rcall lcd_data
	mov r24, r19
	subi r24, -'0'
	rcall lcd_data
	ldi r24, 'V'
	rcall lcd_data

	pop r16
	out SREG, r16
	pop r25
	pop r24
	pop r23
	pop r22
	pop r21
	pop r20
	pop r19
	pop r18
	pop r17
	pop r16
	pop r1
	pop r0
	reti


write_2_nibbles:
    push r24        		; save r24(LCD_Data)     
    in r25 ,PIND      		; read PIND   
    andi r25 ,0x0f 
    andi r24 ,0xf0      	; r24[3:0] Holds previus PORTD[3:0] 
    add r24 ,r25 			; r24[7:4] <-- LCD_Data_High_Byte 
    out PORTD ,r24  
    sbi PORTD ,PD3 			; Enable  Pulse 
    nop
    nop
    cbi PORTD ,PD3
    
    pop r24   				; Recover r24(LCD_Data) 
    swap r24 
    andi r24 ,0xf0 			; r24[3:0] Holds previus PORTD[3:0]   
    add r24 ,r25  			; r24[7:4] <-- LCD_Data_Low_Byte 
    out PORTD ,r24
    
    sbi PORTD ,PD3 			; Enable  Pulse 
    nop
    nop
    cbi PORTD ,PD3
    
    ret



lcd_data:
    sbi PORTD ,PD2 					; LCD_RS=1(PD2=1), Data 
    rcall write_2_nibbles     		; send data 
    ldi r24 ,250                  
    ldi r25 ,0                    	; Wait 250uSec 
    rcall wait_usec
    ret 
	
	
lcd_command:
    cbi PORTD ,PD2         			; LCD_RS=0(PD2=0), Instruction  
    rcall write_2_nibbles    		; send Instruction 
    ldi r24 ,250                  
    ldi r25 ,0                   	; Wait 250uSec 
    rcall wait_usec
    ret



lcd_clear_display:
    
    ldi r24 ,0x01           ; clear display command 
    rcall lcd_command
    
    ldi r24 ,low(5)  
    ldi r25 ,high(5)  		; Wait 5 mSec 
    rcall wait_msec      
    ret



lcd_init:

    ldi r24 ,low(200)  
    ldi r25 ,high(200)  			; Wait 200 mSec 
    rcall wait_msec    
    ldi r24 ,0x30  					; command to switch to 8 bit mode 
    out PORTD ,r24 
    sbi PORTD ,PD3 					; Enable  Pulse 
    nop
    nop
    cbi PORTD ,PD3
    ldi r24 ,250  
    ldi r25 ,0 						; Wait 250uSec  
    rcall wait_usec           
    ldi r24 ,0x30  					; command to switch to 8 bit mode 
    out PORTD ,r24 
    sbi PORTD ,PD3 					; Enable  Pulse  
    nop
    nop
    cbi PORTD ,PD3
    ldi r24 ,250  
    ldi r25 ,0 						; Wait 250uSec  
    rcall wait_usec            
    ldi r24 ,0x30  					; command to switch to 8 bit mode 
    out PORTD ,r24 
    sbi PORTD ,PD3 					; Enable  Pulse  
    nop
    nop
    cbi PORTD ,PD3
    ldi r24 ,250                  
    ldi r25 ,0                    	; Wait 250uSec 
    rcall wait_usec
    ldi r24 ,0x20                	; command to switch to 4 bit mode 
    out PORTD ,r24
    sbi PORTD ,PD3 					; Enable  Pulse 
    nop
    nop
    cbi PORTD ,PD3
    ldi r24 ,250                  
    ldi r25 ,0                    	; Wait 250uSec 
    rcall wait_usec    
    ldi r24 ,0x28              		;  5x8 dots, 2 lines 
    rcall lcd_command
    ldi r24 ,0x0c                	; dislay on, cursor off 
    rcall lcd_command      
	rcall lcd_clear_display 
 
    ldi r24 ,0x06                	; Increase address, no display shift 
    rcall lcd_command           
    ret 



wait_msec:

    push r24 					; 2 cycles 
    push r25 					; 2 cycles 
    ldi r24 , low(999) 			; 1 cycle 
    ldi r25 , high(999)			; 1 cycle 
    rcall wait_usec 			; 998.375 usec   
    pop r25 					; 2 cycles 
    pop r24 					; 2 cycles 
    nop  						; 1 cycle 
    nop  						; 1 cycle 
    sbiw r24 , 1 				; 2 cycles  
    brne wait_msec 				; 1 or 2 cycles 

    ret  						; 4 cycles 
    



wait_usec:
    sbiw r24 ,1  				; 2 cycles (2/16 usec) 
    call delay_8cycles 			; 4+8=12 cycles
    brne wait_usec 				; 1 or 2 cycles 
    ret
	
delay_8cycles:
	nop
	nop
	nop
	nop
	ret