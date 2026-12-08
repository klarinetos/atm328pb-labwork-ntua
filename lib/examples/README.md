# lib/examples

The lab exercises that actually touch a peripheral `../ntuaboard.h`
covers, rewritten to use it instead of each carrying its own copy of the
TWI/PCA9555/LCD/DS18B20/USART driver code. Same application behavior as
the original submission in each case (see the corresponding
`ExN-*/walkthrough.md` for exactly what that behavior is and how it maps
to the assignment) unless noted in the file's own header comment.

| File | From | Notes |
|---|---|---|
| `3.2.c` | `ex3-adc-pwm/3.2` | 2026-27: 6% steps 2-98% from a table, 16-sample 10-bit average of ADC1 every 100 ms, LED on PD0-PD4 |
| `3.3.c` | `ex3-adc-pwm/3.3` | 2026-27: 6% steps, PB4/PB5 in mode1, POT1 in mode2, PD0/PD1 pick the mode |
| `4.2.c` | `ex4-adc-lcd/4.2` | 2026-27: every 0.5 s on A2; full 10-bit value, 2 exact decimals via integer math |
| `4.3.c` | `ex4-adc-lcd/4.3` | 2026-27: A2, read every 100 ms, level in ppm (datasheet formula) on PB0-PB5, blinks only above 75 ppm |
| `5.2.c` | `ex5-i2c/5.2` | 2026-27: count of 1s among A-D every 1 s -> IO0_0 (>=3), IO0_1 (<2) |
| `5.3.c` | `ex5-i2c/5.3` | 2026-27: keys 1/2/3/A -> LEDs PD0-PD3; only row IO1_3 driven |
| `6.1.c` | `ex6-keypad/6.1` | |
| `6.2.c` | `ex6-keypad/6.2` | |
| `6.3.c` | `ex6-keypad/6.3` | timings nudged to match the assignment's 3s/6s exactly |
| `7.2.c` | `ex7-temp-sensor/7.2` | now actually shows on the **LCD** (signed, `NO Device` handled) — the original only ever wrote the raw reading to `PORTB` in binary |
| `8.1.c` | `ex8-final-project/8.1` (original, since removed) | now shows literal `Success`/`Fail`, not the raw ESP reply, on every step |
| `8.2.c` | `ex8-final-project/8.2` (original, since removed) | |
| `8.3.c` | `ex8-final-project/8.3` (original, since removed) | **NURSE CALL is now actually wired to the keypad** — in the original, that status and `keypad_to_ascii()` both existed but nothing called the latter, so the status was dead code (see the walkthrough) |

**Not included:** `ex2-interrupts/2.3_C` and every `.asm` exercise. `2.3_C`
is pure GPIO/interrupt handling — it doesn't touch TWI, the LCD, the ADC,
PWM, or the sensor, so there's nothing in `ntuaboard.h` for it to use.
The `.asm` exercises are a different language entirely; the library is
C-only.

`ex5-i2c/5.4` (name on the LCD through the PCA9555) isn't here either:
this library's LCD driver talks to the LCD on PORTD only, not through the
expander -- `ex5-i2c/5.4/main.c` has its own expander-LCD driver.

`ex7-temp-sensor/7.1` isn't here as its own file either — the routine it
leaves as a stub is exactly `therm_read_temperature()`, so "7.1 finished"
*is* `7.2.c`.

## Building

```
make EX=6.3        # build out/6.3.hex
make EX=6.3 flash    # build, then flash to the board
make list            # see all the example names
make EX=6.3 clean   # remove out/6.3.{elf,hex}
```

Every example was compiled and linked against `../ntuaboard.c` with
`-Wall -Wextra` before being committed — zero warnings, all 13.
