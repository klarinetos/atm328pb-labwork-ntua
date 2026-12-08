;======================================================================
; Exercise 2.1 - counting INT1 interrupts
;
; Main program: the counter of figure 2.1 (0..15 on PB3-PB0, 500 ms
; per step).
; INT1 (PD3, falling edge): counts presses 0..31 (then back to 0) and
; shows the count on PC4-PC0. While PD6 is held down the count is
; frozen - presses are ignored until PD6 is released.
; (B) Debouncing: the ISR waits until INTF1 stays clear for 5 ms.
;======================================================================
.include "m328PBdef.inc"

.equ DELAY_MS    = 500
.equ DEBOUNCE_MS = 5

.def TEMP   = r16
.def PRESSES = r20		; INT1 counter, 0..31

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
	out	DDRB, TEMP		; counter LEDs
	out	DDRC, TEMP		; interrupt count LEDs
	clr	TEMP
	out	DDRD, TEMP		; buttons
	ser	TEMP
	out	PORTD, TEMP		; pull-ups

	ldi	TEMP, (1<<ISC11)	; INT1 on falling edge
	sts	EICRA, TEMP
	ldi	TEMP, (1<<INT1)
	out	EIMSK, TEMP

	clr	PRESSES
	out	PORTC, PRESSES
	sei

;----------------------------------------------------------------------
; counter of figure 2.1
;----------------------------------------------------------------------
count_restart:
	clr	r26
count_loop:
	out	PORTB, r26
	ldi	r24, low(DELAY_MS)
	ldi	r25, high(DELAY_MS)
	rcall	wait_x_msec
	inc	r26
	cpi	r26, 16
	breq	count_restart
	rjmp	count_loop

;----------------------------------------------------------------------
; INT1 service routine
;----------------------------------------------------------------------
isr_int1:
	push	TEMP
	in	TEMP, SREG
	push	TEMP
	push	r24
	push	r25

bounce:					; wait until the contact settles
	ldi	TEMP, (1<<INTF1)
	out	EIFR, TEMP
	ldi	r24, low(DEBOUNCE_MS)
	ldi	r25, high(DEBOUNCE_MS)
	rcall	wait_x_msec
	sbic	EIFR, INTF1
	rjmp	bounce

	sbis	PIND, 6			; PD6 held -> frozen, don't count
	rjmp	isr_exit

	inc	PRESSES
	andi	PRESSES, 0x1F		; 31 -> 0
	out	PORTC, PRESSES

isr_exit:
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
