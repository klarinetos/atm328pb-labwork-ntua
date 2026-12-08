;======================================================================
; Exercise 1.3 - wagon on PORTD
;
; One lit LED runs from PD0 to PD7 and back, forever.
;   - one step every ~3 sec
;   - direction in the T flag (T=1 towards PD7, T=0 towards PD0)
;   - at each end it turns around with an extra ~1 sec stop (~4 sec)
; Delays use wait_x_msec from 1.1.
;======================================================================
.include "m328PBdef.inc"

.equ STEP_MS = 3000
.equ TURN_MS = 1000

.def POS = r16			; wagon position (one bit set)

reset:
	ldi	r24, low(RAMEND)
	out	SPL, r24
	ldi	r24, high(RAMEND)
	out	SPH, r24

	ser	POS
	out	DDRD, POS		; PORTD output
	ldi	POS, 0x01		; start at PD0 ...
	set				; ... heading towards PD7

loop:
	out	PORTD, POS
	ldi	r24, low(STEP_MS)
	ldi	r25, high(STEP_MS)
	rcall	wait_x_msec

	; at an end? (PD7 while T=1, or PD0 while T=0)
	ldi	r17, 0x80
	brts	check_end
	ldi	r17, 0x01
check_end:
	cp	POS, r17
	brne	move

	ldi	r24, low(TURN_MS)	; extra stop, then turn around
	ldi	r25, high(TURN_MS)
	rcall	wait_x_msec
	brts	go_down
	set
	rjmp	move
go_down:
	clt

move:
	brts	move_up
	lsr	POS			; towards PD0
	rjmp	loop
move_up:
	lsl	POS			; towards PD7
	rjmp	loop

;----------------------------------------------------------------------
; wait_x_msec (same as 1.1): x msec, x in r25:r24, r22/r23 saved.
; Does not touch the T flag.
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
