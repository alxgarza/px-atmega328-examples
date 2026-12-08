// test14_sleep.c  -  Chapter 14: sleep modes
// Light sleep between clock ticks while "on", deep sleep with the display off when
// "off". Timer 2 keeps the time in both; only the ON key (INT0) wakes from deep sleep.
// Flash it with:  make TEST=test14_sleep flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <util/atomic.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

#define ON_ROW      PC3
#define ON_COL      PD2             // also INT0
#define AUTO_OFF    15              // seconds without a key before turning off

volatile uint16_t seconds;          // counted by Timer 2, asleep or awake
volatile uint8_t  halfTick, tick;
volatile uint8_t  onPressed;        // set by INT0

ISR(TIMER2_OVF_vect)                // every 0.5 s
{
    halfTick ^= 1;
    if (!halfTick) seconds++;
    tick = 1;
}

ISR(INT0_vect)                      // ON key: a low level on PD2
{
    EIMSK = 0;                      // a level interrupt repeats while the key is held: stop it
    onPressed = 1;
}

static uint16_t getSeconds(void)   // 16 bits shared with an ISR: read atomically
{
    uint16_t s;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { s = seconds; }
    return s;
}

static void rtcInit(void)
{
    TIMSK2 = 0;
    ASSR   = (1 << AS2);
    TCNT2  = 0;
    TCCR2A = 0;
    TCCR2B = (1 << CS22);           // 0.5 s overflow
    while (ASSR & 0x1F);            // all five busy flags
    TIFR2  = 0x07;
    TIMSK2 = (1 << TOIE2);
}

static void armOnKey(void)          // wait for release, then re-enable INT0
{
    while (!(PIND & (1 << ON_COL)));
    _delay_ms(30);                  // let the release bounce die out
    EIFR  = (1 << INTF0);
    EIMSK = (1 << INT0);
}

static void sleepNow(uint8_t mode)
{
    set_sleep_mode(mode);
    TCCR2B = (1 << CS22);           // dummy write to Timer 2 ...
    while (ASSR & (1 << TCR2BUB));  // ... and wait: one crystal cycle has passed (Chapter 12)
    sleep_mode();                   // SE on, SLEEP, SE off
}

static void showAwake(uint16_t left)
{
    char text[6];
    numToStr(getSeconds(), text, 5);
    drawString(text, 110, 2, DRAW_NORMAL);
    numToStr(left, text, 3);
    drawString(text, 130, 5, DRAW_NORMAL);
}

int main(void)
{
    uint16_t lastKey;

    DDRC  = (1 << ON_ROW);          // only ROW3 drives low: only ON can reach PD2
    PORTC = 0;
    DDRD  = 0;
    PORTD = 0xFF;                   // pull-ups on all columns: no floating inputs

    EICRA = 0;                      // INT0 on a LOW LEVEL: the only kind that wakes power-save
    spiInit();
    rtcInit();
    sei();

    for (;;) {
        // ---------- ON: light sleep between ticks ----------
        dispInit();
        dispClear();
        PORTB |= (1 << DISP_LED);
        drawString("AWAKE  SECONDS", 4, 2, DRAW_NORMAL);
        drawString("OFF IN", 60, 5, DRAW_NORMAL);
        armOnKey();
        onPressed = 0;
        lastKey = getSeconds();
        _delay_ms(2000);
        PORTB &= ~(1 << DISP_LED);  // backlight off: power-save allowed from here

        while (!onPressed && (uint16_t)(getSeconds() - lastKey) < AUTO_OFF) {
            if (tick) { tick = 0; showAwake(AUTO_OFF - (getSeconds() - lastKey)); }
            sleepNow(SLEEP_MODE_PWR_SAVE);          // wakes on Timer 2 or INT0
        }

        // ---------- OFF: deep sleep ----------
        dispClear();
        CMD_MODE();
        spiSend(0xAE);              // display off (dispShutDown in the PX)
        armOnKey();
        onPressed = 0;
        while (!onPressed) {
            sleepNow(SLEEP_MODE_PWR_SAVE);          // Timer 2 still ticks; only ON wakes us
        }
    }
}
