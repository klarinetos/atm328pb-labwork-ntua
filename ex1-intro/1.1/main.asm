;======================================================================
; Exercise 1.1 - delay of x msec
;
; wait_x_msec waits x msec, x = 1..65535 in r25:r24.
; Test program: the PORTD LEDs toggle every DELAY_MS msec, so the delay
; can be measured with the MPLAB X Stopwatch or seen on the board.
;======================================================================
.include "m328PBdef.inc"

.equ DELAY_MS = 1000

reset:
	ldi	r24, low(RAMEND)
	out	SPL, r24
	ldi	r24, high(RAMEND)
	out	SPH, r24

	ser	r16
	out	DDRD, r16		; PORTD output
	clr	r16

main:
	out	PORTD, r16
	ldi	r24, low(DELAY_MS)
	ldi	r25, high(DELAY_MS)
	rcall	wait_x_msec
	com	r16			; toggle LEDs
	rjmp	main

;----------------------------------------------------------------------
; wait_x_msec
;   r25:r24 = x (msec), counted down to 0 with sbiw
;   r22, r23 are saved
;
; 1 msec = 16000 cycles @ 16 MHz. The two nested 8-bit loops take
; 43*(3*123+3) = 15996 cycles, plus 4 for sbiw/brne = 16000.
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
