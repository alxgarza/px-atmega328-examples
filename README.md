# PX ATmega328 Book: test programs

Test programs for *Building the PX Calculator: Learning the ATmega328P one peripheral at a time*.
Every chapter of the book ends with a small program you build, flash to the PX calculator
(on its PCB or a breadboard) and try. This repository holds all of them, with the Makefile that builds them.
All the code is C, built with avr-gcc.

## Hardware and tools

- A PX calculator on its PCB or a breadboard, with the UC1609 192 × 64 display and a CR2032 cell
- USBasp programmer on the 6-pin ISP header J1 (3.3 V or no power from the USBasp, never 5 V)
- avr-gcc, avr-libc and avrdude

## Build and flash

```sh
cd tests
make                          # builds test01_backlight
make fuse                     # once per new chip: lfuse 0xE2, hfuse 0xD7
make flash                    # writes the program
make TEST=test02_blink flash  # pick another test by name
make eeprom                   # writes the test's EEPROM data (the font)
make flash PART=atmega328     # for an ATmega328 (non-P) chip
```

## Tests by chapter

| Chapter | Test | What it does |
|---|---|---|
| 3. Tools, fuses and the first flash | `test01_backlight.c` | Turns the backlight on (PB1) |
| 4. GPIO | `test02_blink.c` | Blinks the backlight by writing to `PINB` |
| 4. GPIO | `test03_onkey.c` | Backlight follows the ON key; a click per press |
| 5. Making sound | `test04_beep.c` | The PX key click: 2 kHz for 37.5 ms |
| 5. Making sound | `test05_tones.c` | A C major scale and "Ode to Joy" |
| 6. SPI and the UC1609 display | `test06_display.c` | Display start-up, test patterns and a frame |
| 7. Fonts and text | `test07_text.c` | The PX start-up screen with the EEPROM font (`make TEST=test07_text flash eeprom`) |
| 8. Backlight with PWM | `test08_backlight.c` | The ten brightness levels, then a fade |
| 9. Interrupts | `test09_interrupts.c` | Timer 0 interrupt: a seconds counter with the key click playing in the background |
| 10. Reading the keyboard | `test10_keys.c` | Pin-change interrupt and line reversal: shows each key's code and switch name |
| 11. Debouncing | `test11_debounce.c` | Counts ON presses with and without the PX's Timer 0 shift-register debounce |
| 12. The real-time clock | `test12_clock.c` | Timer 2 from the 32.768 kHz crystal: date and clock with a blinking colon |
| 13. The battery gauge | `test13_battery.c` | Reads the 1.1 V bandgap against VCC in 8 and 10 bits; low-battery icon |
| 14. Sleep modes | `test14_sleep.c` | Light sleep between clock ticks, deep sleep with the display off, wake on ON (INT0) |
| 15. The serial port | `test15_serial.c` | 9600 8N1: sends VCC to a PC, shows typed lines on the display (3.3 V adapter on J2) |
| 16. Putting it together | `test16_skeleton.c` | The PX firmware without the emulator: keys, debounce, clock header, backlight timeout, battery, light and deep sleep |

Shared files: `px_lcd.h` is the Chapter 6 display driver, `px_font.h` is the PX font, and `px_text.h` holds the text functions (from Chapter 9 on).
Tests that use the font need its EEPROM image once: `make TEST=<test> eeprom`.


