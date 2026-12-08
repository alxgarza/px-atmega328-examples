// test04_beep.c  -  Chapter 5: the PX key click
// Plays the same 2 kHz, 37.5 ms beep as the PX firmware, once per second.

#include <avr/io.h>
#include <util/delay.h>

#define SPEAKER PC5

static void keyBeep(void)
{
    uint8_t i;

    for (i = 0; i < 150; i++) {         // 150 half periods = 75 full cycles
        PORTC ^= (1 << SPEAKER);        // flip the pin ...
        _delay_us(250);                 // ... every 250 us: 2 kHz
    }
}

int main(void)
{
    DDRC |= (1 << SPEAKER);

    for (;;) {
        keyBeep();
        _delay_ms(1000);
    }
}
