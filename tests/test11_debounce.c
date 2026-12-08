// test11_debounce.c  -  Chapter 11: debouncing
// Counts ON-key presses two ways: every falling edge (no debounce) and with the
// PX method (Timer 0 samples, a 16-bit shift register waits for 16 clean releases).
// Flash it with:  make TEST=test11_debounce flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

#define ON_ROW   PC3
#define ON_COL   PD2
#define DEBOUNCE 5                  // sample every 5 ticks, as the PX default

volatile uint8_t  pressed;          // 1 from the first edge until a clean release
volatile uint16_t presses;          // debounced count
volatile uint16_t fallingEdges;     // naive count: every high-to-low change
volatile uint8_t  edgesThisPress;   // all changes seen during one press
volatile uint8_t  report;           // set when a press has ended
volatile uint16_t keyDebounce;      // the shift register
volatile uint8_t  debounceTimer;

ISR(PCINT2_vect)                    // every change on PD2, bounces included
{
    uint8_t down = !(PIND & (1 << ON_COL));

    if (down) fallingEdges++;

    if (!pressed && down) {         // first edge of a new press: count it once
        pressed = 1;
        presses++;
        edgesThisPress = 0;
        keyDebounce = 1;            // start with a 1 so 16 zeros are needed
        debounceTimer = DEBOUNCE;
        TIMSK0 |= (1 << OCIE0A);    // start the debounce timer (KEY_TIMER_ON)
    }
    if (pressed && edgesThisPress < 255) edgesThisPress++;
}

ISR(TIMER0_COMPA_vect)              // 15,152 times a second: every 66 us
{
    if (pressed) {
        if (--debounceTimer == 0) {
            debounceTimer = DEBOUNCE;                        // a sample every 330 us
            uint8_t down = !(PIND & (1 << ON_COL));
            keyDebounce = (keyDebounce << 1) | down;         // newest sample in bit 0
            if (keyDebounce == 0) {                          // 16 "released" in a row
                pressed = 0;
                report = 1;
            }
        }
    } else {
        TIMSK0 &= ~(1 << OCIE0A);   // nothing to debounce: stop (KEY_TIMER_OFF)
    }
}

int main(void)
{
    char text[6];
    uint16_t p, f;
    uint8_t e;

    DDRC  = (1 << ON_ROW);          // only ROW3 drives low: only ON matters
    PORTC = 0;
    DDRD  = 0;
    PORTD = (1 << ON_COL);          // pull-up on PD2

    spiInit();
    PORTB |= (1 << DISP_LED);
    dispInit();
    dispClear();
    drawString("PRESS ON", 64, 0, DRAW_NORMAL);
    drawString("DEBOUNCED", 4, 2, DRAW_NORMAL);
    drawString("FALLING EDGES", 4, 4, DRAW_NORMAL);
    drawString("EDGES LAST PRESS", 4, 6, DRAW_NORMAL);

    TCCR0A = (1 << WGM01);          // Timer 0: CTC
    TCCR0B = (1 << CS01);           // prescaler 8
    OCR0A  = 65;                    // 8 MHz / 8 / 66 = 15,152 Hz, as in the PX

    PCMSK2 = (1 << ON_COL);         // pin change on PD2 only
    PCICR  = (1 << PCIE2);
    sei();

    for (;;) {
        if (report) {
            ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
                p = presses; f = fallingEdges; e = edgesThisPress; report = 0;
            }
            numToStr(p, text, 5); drawString(text, 150, 2, DRAW_NORMAL);
            numToStr(f, text, 5); drawString(text, 150, 4, DRAW_NORMAL);
            numToStr(e, text, 5); drawString(text, 150, 6, DRAW_NORMAL);
        }
    }
}
