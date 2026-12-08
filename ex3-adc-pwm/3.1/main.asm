.include "m328PBdef.inc"

; Ex3.1 (2026-27): Timer1 (OC1A) in 8-bit Fast PWM on PB1 at
; 16 MHz / 256 = 62500 Hz (prescaler 1, BOTTOM = 0). An LED on PB1 shows
; the duty cycle:
;   - starts at 50%, kept in DC_VALUE (an index into the table below)
;   - each press of PB4: +6%, up to 98% (then no further change)
;   - each press of PB5: -6%, down to 2% (then no further change)
; The OCR1A value for every duty cycle is precomputed in a table in flash
; (duty = (OCR1A+1)/256), so nothing is calculated at run time.

.equ PB1 = 1		; m328PBdef.inc has no PBn bit names
.equ PB4 = 4
.equ PB5 = 5

.def DC_VALUE = r17	; 0..16 -> 2%, 8%, ..., 98%
.equ DC_MAX   = 16	; index of 98%
.equ DC_50    = 8	; index of 50%
.equ DEBOUNCE_mS = 20

.cseg
.org 0x0
    rjmp reset

reset:
    ldi r24, LOW(RAMEND)
    out SPL, r24
    ldi r24, HIGH(RAMEND)
    out SPH, r24

    ldi r16, (1<<WGM10) | (1<<COM1A1)	; Fast PWM 8-bit, non-inverting on OC1A
    sts TCCR1A, r16
    ldi r16, (1<<WGM12) | (1<<CS10)	; prescaler 1 -> 62500 Hz
    sts TCCR1B, r16

    ldi r16, (1<<PB1)
    out DDRB, r16			; PB1 output, PB4/PB5 inputs
    ldi r16, (1<<PB4) | (1<<PB5)
    out PORTB, r16			; pull-ups on the buttons

    clr r16
    sts OCR1AH, r16			; high byte stays 0 (8-bit mode)
    ldi DC_VALUE, DC_50
    rcall set_duty			; 50%

main:
    sbis PINB, PB4
    rjmp up_pressed
    sbis PINB, PB5
    rjmp down_pressed
    rjmp main

up_pressed:
    cpi DC_VALUE, DC_MAX		; already 98%?
    breq wait_release
    inc DC_VALUE			; +6%
    rcall set_duty
    rjmp wait_release

down_pressed:
    cpi DC_VALUE, 0			; already 2%?
    breq wait_release
    dec DC_VALUE			; -6%
    rcall set_duty

wait_release:				; one step per press: wait for both buttons up
    ldi r24, low(DEBOUNCE_mS)
    ldi r25, high(DEBOUNCE_mS)
    rcall wait_x_msec
    in r16, PINB
    andi r16, (1<<PB4) | (1<<PB5)
    cpi r16, (1<<PB4) | (1<<PB5)
    brne wait_release
    ldi r24, low(DEBOUNCE_mS)
    ldi r25, high(DEBOUNCE_mS)
    rcall wait_x_msec			; debounce the release too
    rjmp main

; OCR1A <- DC_TABLE[DC_VALUE]
set_duty:
    ldi ZH, high(DC_TABLE*2)
    ldi ZL, low(DC_TABLE*2)
    add ZL, DC_VALUE
    clr r16
    adc ZH, r16
    lpm r18, Z
    sts OCR1AH, r16			; write high (0) first, then low
    sts OCR1AL, r18
    ret

; wait_x_msec (from Ex1.1): x msec, x = r25:r24. Changes r24:r25.
wait_x_msec:
    push r26
    push r27
ms_loop:				; exactly 16000 cycles per millisecond
    ldi r26, low(3998)
    ldi r27, high(3998)
inner:
    sbiw r26, 1
    brne inner
    nop
    nop
    nop
    sbiw r24, 1
    brne ms_loop
    pop r27
    pop r26
    ret

; OCR1A for 2%, 8%, ..., 98% (duty = (OCR1A+1)/256); trailing 0 pads
; the row to an even byte count.
DC_TABLE:
.db 4, 19, 35, 50, 66, 81, 96, 112, 127, 142, 158, 173, 188, 204, 219, 235, 250, 0
