// test02_blink.c  -  Chapter 4: outputs
// Blinks the PX backlight once per second.

#include <avr/io.h>
#include <util/delay.h>

int main(void)
{
    DDRB |= (1 << PB1);             // backlight pin is an output

    for (;;) {
        PINB = (1 << PB1);          // writing 1 to PINB toggles PORTB bit 1
        _delay_ms(500);             // half a second on, half a second off
    }
}
