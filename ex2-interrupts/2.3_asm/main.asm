;======================================================================
; Exercise 2.3 (assembly) - timed light
;
; A press of PD3 (INT1) turns the light (PB0) on for 3 s. Each press,
; even while it is already on, first flashes PB5-PB0 for 0.5 s, then
; keeps only PB0 on, and restarts the 3 s.
;
; The ISR only debounces and raises PRESSED; the timing is done in
; the main loop, which restarts whenever PRESSED is set again.
;======================================================================
.include "m328PBdef.inc"

.equ FLASH_MS    = 500
.equ TICK_MS     = 100
.equ HOLD_TICKS  = 25		; 25 x 100 ms = 2.5 s after the flash
.equ DEBOUNCE_MS = 5

.def TEMP    = r16
.def PRESSED = r20		; set by the ISR
.def TICKS   = r21

.org 0x0000
	rjmp	reset
.org 0x0004			; INT1
	rjmp	isr_int1

reset:
	ldi	TEMP, low(RAMEND)
	out	SPL, TEMP
	ldi	TEMP, high(RAMEND)
	out	SPH, TEMP

	ser	TEMP
	out	DDRB, TEMP		; LEDs
	clr	TEMP
	out	PORTB, TEMP
	out	DDRD, TEMP		; PD3 input
	ldi	TEMP, (1<<3)
	out	PORTD, TEMP		; pull-up on PD3

	ldi	TEMP, (1<<ISC11)	; INT1 on falling edge
	sts	EICRA, TEMP
	ldi	TEMP, (1<<INT1)
	out	EIMSK, TEMP
	clr	PRESSED
	sei

idle:
	tst	PRESSED
	breq	idle

light_on:				; (re)start the 3 s
	clr	PRESSED
	ldi	TEMP, 0x3F
	out	PORTB, TEMP		; PB5-PB0 for 0.5 s
	ldi	r24, low(FLASH_MS)
	ldi	r25, high(FLASH_MS)
	rcall	wait_x_msec
	ldi	TEMP, 0x01
	out	PORTB, TEMP		; only PB0
	ldi	TICKS, HOLD_TICKS
hold:
	ldi	r24, low(TICK_MS)
	ldi	r25, high(TICK_MS)
	rcall	wait_x_msec
	tst	PRESSED			; pressed again -> renew
	brne	light_on
	dec	TICKS
	brne	hold

	clr	TEMP
	out	PORTB, TEMP		; 3 s passed: light off
	rjmp	idle

;----------------------------------------------------------------------
; INT1: debounce, then flag the press
;----------------------------------------------------------------------
isr_int1:
	push	TEMP
	in	TEMP, SREG
	push	TEMP
	push	r24
	push	r25

bounce:
	ldi	TEMP, (1<<INTF1)
	out	EIFR, TEMP
	ldi	r24, low(DEBOUNCE_MS)
	ldi	r25, high(DEBOUNCE_MS)
	rcall	wait_x_msec
	sbic	EIFR, INTF1
	rjmp	bounce

	ldi	PRESSED, 1

	pop	r25
	pop	r24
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
