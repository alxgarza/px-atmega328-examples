// test09_interrupts.c  -  Chapter 9: interrupts
// A Timer 0 interrupt keeps time and plays the key click in the background,
// while the main loop updates a seconds counter on the display.
// Flash it with:  make TEST=test09_interrupts flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

#define SPEAKER PC5

volatile uint16_t milliseconds;     // written by the interrupt, read by main
volatile uint8_t  beepToggles;      // main sets it, the interrupt counts it down

// Runs 4,000 times a second: 8 MHz / 8 / (249 + 1)
ISR(TIMER0_COMPA_vect)
{
    static uint8_t quarter;

    if (beepToggles) {              // 2 kHz tone: one toggle every 250 us
        PINC = (1 << SPEAKER);
        beepToggles--;
    }

    if (++quarter == 4) {           // every fourth call is one millisecond
        quarter = 0;
        milliseconds++;
    }
}

static void timer0Init(void)
{
    TCCR0A = (1 << WGM01);          // CTC: count 0..OCR0A, then start again
    TCCR0B = (1 << CS01);           // prescaler 8: 1 MHz timer clock
    OCR0A  = 249;                   // 250 counts = 250 us
    TIMSK0 = (1 << OCIE0A);         // enable the compare match A interrupt
}

int main(void)
{
    uint16_t now, last = 0, seconds = 0;
    char text[6];

    DDRC |= (1 << SPEAKER);
    spiInit();
    PORTB |= (1 << DISP_LED);
    dispInit();
    dispClear();
    drawString("SECONDS", 20, 3, DRAW_NORMAL);

    timer0Init();
    sei();                          // global interrupt enable: the I bit in SREG

    for (;;) {
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
            now = milliseconds;     // 16 bits: read both bytes with interrupts off
        }

        if ((uint16_t)(now - last) >= 1000) {
            last += 1000;
            seconds++;
            beepToggles = 150;      // the PX key click: 150 toggles = 37.5 ms
            numToStr(seconds, text, 5);
            drawString(text, 110, 3, DRAW_NORMAL);   // drawn while the beep plays
        }
    }
}
