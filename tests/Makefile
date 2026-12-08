# Makefile for the PX book test programs
#   make                     build TEST (default test01_backlight)
#   make TEST=test02_blink   build another test
#   make fuse                write the PX fuses (once per new chip)
#   make flash               build and write the program with the USBasp
#   make eeprom              write the test's EEPROM data (the font, Chapter 7 on)
# Use PART=atmega328 for a non-P chip (signature 1E 95 14).

DEVICE     = atmega328
CLOCK      = 8000000L
PROGRAMMER = -c usbasp
PART      ?= atmega328p
FUSES      = -U lfuse:w:0xe2:m -U hfuse:w:0xd7:m
TEST      ?= test01_backlight

CC      = avr-gcc
CFLAGS  = -Wall -Os -DF_CPU=$(CLOCK) -mmcu=$(DEVICE)
AVRDUDE = avrdude $(PROGRAMMER) -p $(PART)

all: $(TEST).hex

$(TEST).elf: $(TEST).c $(wildcard px_*.h)
	$(CC) $(CFLAGS) -o $@ $<

$(TEST).hex: $(TEST).elf
	avr-objcopy -j .text -j .data -O ihex $< $@
	avr-size --format=avr --mcu=$(DEVICE) $<

$(TEST).eep: $(TEST).elf
	avr-objcopy -j .eeprom --change-section-lma .eeprom=0 -O ihex $< $@

fuse:
	$(AVRDUDE) -B 10 $(FUSES)

flash: $(TEST).hex
	$(AVRDUDE) -B 0.5 -U flash:w:$(TEST).hex:i

eeprom: $(TEST).eep
	$(AVRDUDE) -B 0.5 -U eeprom:w:$(TEST).eep:i

clean:
	rm -f *.elf *.hex *.eep

.PHONY: all fuse flash eeprom clean
