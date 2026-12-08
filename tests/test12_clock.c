// test12_clock.c  -  Chapter 12: the real-time clock
// Timer 2 runs from the 32.768 kHz crystal and interrupts every half second.
// The main loop shows the date and a clock with a blinking colon.
// Flash it with:  make TEST=test12_clock flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

// Set these to the time when you flash the test
volatile uint8_t hour = 23, minute = 59, second = 50;
volatile uint8_t day = 31, month = 12, year = 26;      // year 2026

volatile uint8_t halfTick;          // toggles every 0.5 s
volatile uint8_t changed = 1;       // tells main to redraw

const uint8_t dowTable[] PROGMEM = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
const char dowText[]   PROGMEM = "SUNMONTUEWEDTHUFRISAT";
const char monthText[] PROGMEM = "JANFEBMARAPRMAYJUNJULAUGSEPOCTNOVDEC";

static uint8_t daysInMonth(uint8_t m, uint8_t y)       // from time.c
{
    if (m == 2) return (y % 4) ? 28 : 29;
    return 31 - (m - 1) % 7 % 2;
}

static uint8_t dayOfWeek(uint8_t y, uint8_t m, uint8_t d)   // 0 = Sunday
{
    y -= m < 3;
    return (y + y / 4 + pgm_read_byte(&dowTable[m - 1]) + d) % 7;
}

ISR(TIMER2_OVF_vect)                // 32,768 / 64 / 256 = 2 times a second
{
    halfTick ^= 1;
    changed = 1;
    if (halfTick) return;           // count a second on every other tick

    if (++second < 60) return;
    second = 0;
    if (++minute < 60) return;
    minute = 0;
    if (++hour < 24) return;
    hour = 0;
    if (++day <= daysInMonth(month, year)) return;
    day = 1;
    if (++month <= 12) return;
    month = 1;
    year++;
}

static void rtcInit(void)           // the datasheet's procedure for asynchronous mode
{
    TIMSK2 = 0;                     // 1. no Timer 2 interrupts while switching
    ASSR   = (1 << AS2);            // 2. clock Timer 2 from the crystal on TOSC1/TOSC2
    TCNT2  = 0;                     // 3. write the timer registers ...
    TCCR2A = 0;                     //    normal mode
    TCCR2B = (1 << CS22);           //    prescaler 64
    while (ASSR & ((1 << TCN2UB) | (1 << OCR2AUB) | (1 << OCR2BUB) |
                   (1 << TCR2AUB) | (1 << TCR2BUB)));   // 4. ... and wait until they arrive
    TIFR2  = 0x07;                  // 5. clear any stale Timer 2 flags (write 1s)
    TIMSK2 = (1 << TOIE2);          // 6. overflow interrupt on
}

static void two(char *s, uint8_t n) { s[0] = '0' + n / 10; s[1] = '0' + n % 10; }

int main(void)
{
    char date[] = "MON-JAN-01-2026";
    char time[] = "00:00:00";
    uint8_t i, d;

    spiInit();
    PORTB |= (1 << DISP_LED);
    dispInit();
    dispClear();

    _delay_ms(1000);                // give the watch crystal time to start
    rtcInit();
    sei();

    for (;;) {
        if (!changed) continue;
        changed = 0;

        cli();                      // take a consistent copy of the time
        uint8_t h = hour, mi = minute, se = second, dd = day, mo = month, yy = year, blink = halfTick;
        sei();

        d = dayOfWeek(yy, mo, dd);
        for (i = 0; i < 3; i++) {
            date[i]     = pgm_read_byte(&dowText[d * 3 + i]);
            date[4 + i] = pgm_read_byte(&monthText[(mo - 1) * 3 + i]);
        }
        two(&date[8], dd);
        two(&date[13], yy);
        two(&time[0], h);
        two(&time[3], mi);
        two(&time[6], se);
        time[2] = time[5] = blink ? ' ' : ':';     // colon blinks with the half-second tick

        dispFillPage(0, 0xFF); dispFillPage(1, 0xFF);
        drawString(date, 30, 0, DRAW_INVERTED);
        drawString(time, 60, 4, DRAW_NORMAL);
    }
}
