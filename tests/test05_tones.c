// test05_tones.c  -  Chapter 5: tones of any pitch
// Plays a C major scale, then the opening of Beethoven's "Ode to Joy".

#include <avr/io.h>
#include <util/delay.h>
#include <util/delay_basic.h>
#include <avr/pgmspace.h>

#define SPEAKER PC5

// Play freq Hz for ms milliseconds by toggling the speaker pin.
// _delay_loop_2(n) waits 4*n CPU cycles, so half a period is F_CPU/(8*freq) counts.
static void tone(uint16_t freq, uint16_t ms)
{
    uint16_t half  = F_CPU / 8UL / freq;              // counts per half period
    uint32_t edges = (uint32_t)freq * ms / 500;       // 2 edges per cycle

    while (edges--) {
        PINC = (1 << SPEAKER);                        // toggle
        _delay_loop_2(half);
    }
}

static void rest(uint16_t ms)
{
    while (ms--) _delay_ms(1);
}

// Notes in Hz, from C5 to C6
enum { C5 = 523, D5 = 587, E5 = 659, F5 = 698, G5 = 784, A5 = 880, B5 = 988, C6 = 1047 };

const uint16_t scale[] PROGMEM = { C5, D5, E5, F5, G5, A5, B5, C6 };

// Ode to Joy: note, length in eighths
const uint16_t ode[][2] PROGMEM = {
    {E5,2},{E5,2},{F5,2},{G5,2},{G5,2},{F5,2},{E5,2},{D5,2},
    {C5,2},{C5,2},{D5,2},{E5,2},{E5,3},{D5,1},{D5,4}
};

int main(void)
{
    uint8_t i;

    DDRC |= (1 << SPEAKER);

    for (;;) {
        for (i = 0; i < sizeof(scale) / sizeof(scale[0]); i++) {
            tone(pgm_read_word(&scale[i]), 250);
            rest(30);
        }
        rest(600);

        for (i = 0; i < sizeof(ode) / sizeof(ode[0]); i++) {
            tone(pgm_read_word(&ode[i][0]), pgm_read_word(&ode[i][1]) * 150);
            rest(30);
        }
        rest(2000);
    }
}
