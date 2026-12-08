;======================================================================
; Exercise 1.2 - logic functions
;
;   F0 = A'C' + BD
;   F1 = (A + C)(B' + D')
;
; Six passes. Start A=0x0A, B=0x0B, C=0x0C, D=0x0D; after each pass
; A += 4, B += 3, C += 2, D += 1. Stop at the nop to read F0/F1.
;
; By De Morgan, A'C' = (A+C)' and B'+D' = (BD)', so with
; s = A+C and p = BD:   F0 = s' + p,   F1 = s * p'
;
; Expected:
;   A    B    C    D    F0   F1
;   0A   0B   0C   0D   F9   06
;   0E   0E   0E   0E   FF   00
;   12   11   10   0F   ED   12
;   16   14   12   10   F9   06
;   1A   17   14   11   F1   0E
;   1E   1A   16   12   F3   0C
;======================================================================
.include "m328PBdef.inc"

.def A     = r16
.def B     = r17
.def C     = r18
.def D     = r19
.def F0    = r20
.def F1    = r21
.def SUM   = r22		; A + C
.def PROD  = r23		; B * D
.def COUNT = r24

	ldi	A, 0x0A
	ldi	B, 0x0B
	ldi	C, 0x0C
	ldi	D, 0x0D
	ldi	COUNT, 6

pass:
	mov	SUM, A
	or	SUM, C			; A + C
	mov	PROD, B
	and	PROD, D			; B * D

	mov	F0, SUM
	com	F0			; (A + C)' = A'C'
	or	F0, PROD		; F0 = A'C' + BD

	mov	F1, PROD
	com	F1			; (BD)' = B' + D'
	and	F1, SUM			; F1 = (A + C)(B' + D')

	nop				; breakpoint

	subi	A, -4
	subi	B, -3
	subi	C, -2
	subi	D, -1
	dec	COUNT
	brne	pass

done:
	rjmp	done
