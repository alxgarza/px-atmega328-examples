// test01_backlight.c  -  Chapter 3: the first flash
// Turns the PX backlight on and stays there.

#include <avr/io.h>

int main(void)
{
    DDRB  |= (1 << PB1);    // PB1 drives the backlight: make it an output
    PORTB |= (1 << PB1);    // drive PB1 high: current flows through R2 and the LED

    for (;;) {
        // nothing else to do; the pin keeps its level
    }
}
