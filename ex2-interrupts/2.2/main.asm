;======================================================================
; Exercise 2.2 - INT0 shows how many buttons are pressed
;
; (A) Main program: counter like figure 2.1 but 0..15 on PC3-PC0,
;     1000 ms per step.
; (B) INT0 (PD2, falling edge): counts how many of the 5 buttons
;     PB4-PB0 are pressed (active low) and lights that many PORTC LEDs
;     starting from PC0, for 1 s; then the counter continues.
;======================================================================
.include "m328PBdef.inc"

.equ DELAY_MS    = 1000
.equ SHOW_MS     = 1000
.equ DEBOUNCE_MS = 5

.def TEMP  = r16
.def KEYS  = r17		; pressed buttons, 1 = pressed
.def NUM   = r18		; how many are pressed
.def BAR   = r19		; LED pattern

.org 0x0000
	rjmp	reset
.org 0x0002			; INT0
	rjmp	isr_int0

reset:
	ldi	TEMP, low(RAMEND)
	out	SPL, TEMP
	ldi	TEMP, high(RAMEND)
	out	SPH, TEMP

	ser	TEMP
	out	DDRC, TEMP		; LEDs
	clr	TEMP
	out	DDRB, TEMP		; buttons PB4-PB0
	ldi	TEMP, 0x1F
	out	PORTB, TEMP		; pull-ups

	ldi	TEMP, (1<<ISC01)	; INT0 on falling edge
	sts	EICRA, TEMP
	ldi	TEMP, (1<<INT0)
	out	EIMSK, TEMP
	sei

count_restart:
	clr	r26
count_loop:
	out	PORTC, r26
	ldi	r24, low(DELAY_MS)
	ldi	r25, high(DELAY_MS)
	rcall	wait_x_msec
	inc	r26
	cpi	r26, 16			; 0..15
	breq	count_restart
	rjmp	count_loop

;----------------------------------------------------------------------
; INT0 service routine
;----------------------------------------------------------------------
isr_int0:
	push	TEMP
	in	TEMP, SREG
	push	TEMP
	push	KEYS
	push	NUM
	push	BAR
	push	r24
	push	r25

bounce:
	ldi	TEMP, (1<<INTF0)
	out	EIFR, TEMP
	ldi	r24, low(DEBOUNCE_MS)
	ldi	r25, high(DEBOUNCE_MS)
	rcall	wait_x_msec
	sbic	EIFR, INTF0
	rjmp	bounce

	in	KEYS, PINB
	com	KEYS			; pressed = 1
	andi	KEYS, 0x1F		; PB4-PB0 only

	clr	NUM			; NUM = number of 1s in KEYS
count_bits:
	lsr	KEYS
	brcc	bit_done
	inc	NUM
bit_done:
	tst	KEYS
	brne	count_bits

	clr	BAR			; BAR = NUM ones from the LSB
fill:
	tst	NUM
	breq	show
	sec
	rol	BAR
	dec	NUM
	rjmp	fill

show:
	out	PORTC, BAR
	ldi	r24, low(SHOW_MS)
	ldi	r25, high(SHOW_MS)
	rcall	wait_x_msec

	pop	r25
	pop	r24
	pop	BAR
	pop	NUM
	pop	KEYS
	pop	TEMP
	out	SREG, TEMP
	pop	TEMP
	reti

;----------------------------------------------------------------------
; wait_x_msec (from Ex1.1): x msec, x in r25:r24, r22/r23 saved
;----------------------------------------------------------------------
wait_x_msec:
	push	r22
	push	r23
next_ms:
	ldi	r22, 43
outer:
	ldi	r23, 123
inner:
	dec	r23
	brne	inner
	dec	r22
	brne	outer
	sbiw	r24, 1
	brne	next_ms
	pop	r23
	pop	r22
	ret
