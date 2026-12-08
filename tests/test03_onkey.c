// test03_onkey.c  -  Chapter 4: inputs and pull-ups
// The backlight follows the ON key, and the speaker clicks once per press.

#include <avr/io.h>
#include <util/delay.h>

#define ON_ROW      PC3     // ON key is switch A-4: ROW3 ...
#define ON_COL      PD2     // ... and COL0, on PD2
#define SPEAKER     PC5

int main(void)
{
    uint8_t now, before = 0;

    DDRB |= (1 << PB1);                         // backlight: output

    DDRC  = (1 << ON_ROW) | (1 << SPEAKER);     // ROW3 and speaker: outputs
    PORTC = 0;                                  // ROW3 low, speaker low

    DDRD  = 0;                                  // all columns: inputs
    PORTD = 0xFF;                               // pull-ups on: columns read 1

    for (;;) {
        now = !(PIND & (1 << ON_COL));          // 1 while ON is pressed

        if (now) PORTB |=  (1 << PB1);          // backlight follows the key
        else     PORTB &= ~(1 << PB1);

        if (now && !before) {                   // key just went down
            PINC = (1 << SPEAKER);              // one edge = one click
        }
        before = now;

        _delay_ms(10);                          // look 100 times a second
    }
}
