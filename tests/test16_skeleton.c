// test16_skeleton.c  -  Chapter 16: putting it together
// The PX firmware without the emulator: keyboard with line reversal and key click,
// Timer 0 debounce, Timer 1 backlight with timeout, Timer 2 clock and header,
// battery check every minute, light sleep between keys, deep sleep on ON or after
// one minute idle, and wake on ON through INT0.
// Flash it with:  make TEST=test16_skeleton flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <avr/wdt.h>
#include <avr/pgmspace.h>
#include <util/atomic.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

// ---------------------------------------------------------------- settings
#define BRIGHTNESS        5         // backlight level 1..9 (Chapter 8)
#define BACKLIGHT_TIMEOUT 5         // seconds
#define AUTO_POWER_OFF    60        // seconds
#define DEBOUNCE_TIME     5         // Timer 0 ticks between samples (Chapter 11)
#define BG_VOLTAGE        28160     // 256 x 1.1 V x 100 (Chapter 13)
#define BAT_LOW_LEVEL     280       // 2.80 V

// ---------------------------------------------------------------- pins
#define SPEAKER   PC5
#define ROW3      PC3
#define ON_BTN    26                // key code of ON: row 3, port bit 2
#define NO_KEY    0xFF

// ---------------------------------------------------------------- shared state
enum { SLEEP_OFF, SLEEP_LIGHT, SLEEP_DEEP };
volatile uint8_t sleepMode = SLEEP_OFF;

volatile uint8_t keyBuffer[8], keyWrite, keyRead, keyCount;     // Chapter 9
volatile uint8_t buttonPressedStatus;
volatile uint16_t keyDebounce;
volatile uint8_t debounceTimer;

volatile uint8_t halfTick, second, minute = 47, hour = 19;      // Chapter 12
volatile uint8_t day = 7, month = 12, year = 26;
volatile uint8_t backlightTimer, powerOffTimer;
volatile uint8_t batLevel;
volatile uint8_t headerDirty = 1;                               // redraw flags

// ---------------------------------------------------------------- helpers
static void setBacklight(uint8_t level)                         // Chapter 8
{
    if (level == 0) TCCR1A &= ~(1 << COM1A1);
    else { TCCR1A |= (1 << COM1A1); OCR1A = ((level + 1) * 255) / 10; }
}

static uint8_t batteryLevel(void)                               // Chapter 13
{
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS0);
    ADMUX  = (1 << REFS0) | (1 << MUX3) | (1 << MUX2) | (1 << MUX1) | (1 << ADLAR);
    _delay_us(100);
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    uint8_t v = ADCH;
    ADCSRA = 0;
    return v;
}

static void keyboardWait(void)      // rows low, columns pulled up (Chapter 10)
{
    DDRD  = 0x00;  PORTD = 0xFF;
    DDRC  = 0x1F | (1 << SPEAKER);  PORTC = 0x00;
}

static void pushKey(uint8_t code)   // call with interrupts off
{
    if (keyCount < 8) {
        keyBuffer[keyWrite] = code;
        keyWrite = (keyWrite + 1) & 7;
        keyCount++;
    }
}

static uint8_t getKey(void)
{
    uint8_t k = NO_KEY;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (keyCount) { k = keyBuffer[keyRead]; keyRead = (keyRead + 1) & 7; keyCount--; }
    }
    return k;
}

static uint8_t daysInMonth(uint8_t m, uint8_t y)
{
    if (m == 2) return (y % 4) ? 28 : 29;
    return 31 - (m - 1) % 7 % 2;
}

// ---------------------------------------------------------------- interrupts
ISR(PCINT2_vect)                    // a key went down (Chapter 10)
{
    uint8_t cols = ~PIND, rows, col = 0, row = 0, i;
    if (cols == 0 || (cols & (cols - 1))) return;

    DDRC = (1 << SPEAKER); PORTC = 0x1F;            // swap rows and columns
    DDRD = 0xFF;           PORTD = 0x00;
    for (i = 0; i < 150; i++) { PORTC ^= (1 << SPEAKER); _delay_us(250); }   // click
    rows = ~PINC & 0x1F;

    if (rows && !(rows & (rows - 1))) {
        while (cols >>= 1) col++;
        while (rows >>= 1) row++;
        pushKey((row << 3) | col);
        buttonPressedStatus = 1;                    // start the debounce (Chapter 11)
        keyDebounce = 1;
        debounceTimer = DEBOUNCE_TIME;
        TIMSK0 |= (1 << OCIE0A);
        PCICR = 0;
        backlightTimer = BACKLIGHT_TIMEOUT;         // a key lights the backlight
        setBacklight(BRIGHTNESS);
        if (sleepMode == SLEEP_LIGHT) sleepMode = SLEEP_OFF;
    }
    PORTC &= ~(1 << SPEAKER);
    keyboardWait();
    powerOffTimer = AUTO_POWER_OFF;
}

ISR(TIMER0_COMPA_vect)              // release debounce, every 66 us (Chapter 11)
{
    if (buttonPressedStatus) {
        if (--debounceTimer == 0) {
            debounceTimer = DEBOUNCE_TIME;
            keyDebounce = (keyDebounce << 1) | (PIND != 0xFF);
            if (keyDebounce == 0) {
                buttonPressedStatus = 0;
                PCIFR = (1 << PCIF2);
                PCICR = (1 << PCIE2);
            }
        }
    } else TIMSK0 &= ~(1 << OCIE0A);
}

ISR(TIMER2_OVF_vect)                // every 0.5 s (Chapter 12)
{
    halfTick ^= 1;
    if (halfTick) return;

    if (sleepMode != SLEEP_DEEP && powerOffTimer && --powerOffTimer == 0) {
        sleepMode = SLEEP_OFF;      // like the PX: press ON for the user
        pushKey(ON_BTN);
    }
    if (backlightTimer) backlightTimer--;
    else setBacklight(0);

    if (++second < 60) return;
    second = 0;
    headerDirty = 1;                // a new minute: redraw the header ...
    batLevel = batteryLevel();      // ... and check the battery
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

ISR(INT0_vect)                      // ON key in deep sleep (Chapter 14)
{
    EIMSK = 0;
    sleepMode = SLEEP_OFF;
}

// ---------------------------------------------------------------- set-up
static void setup(void)
{
    MCUSR = 0;                      // clear the reset flags, including WDRF ...
    wdt_disable();                  // ... so the watchdog can really be switched off

    keyboardWait();
    PCMSK2 = 0xFF;                  // every column can raise PCINT2
    PCICR  = (1 << PCIE2);

    TCCR0A = (1 << WGM01);          // Timer 0: CTC, /8, 15,152 Hz; interrupt off until a key
    TCCR0B = (1 << CS01);
    OCR0A  = 65;

    DDRB  |= (1 << PB1);            // Timer 1: 8-bit phase-correct PWM on OC1A
    TCCR1A = (1 << WGM10);
    TCCR1B = (1 << CS10);

    TIMSK2 = 0;                     // Timer 2: asynchronous, 0.5 s overflow
    ASSR   = (1 << AS2);
    TCNT2  = 0;
    TCCR2A = 0;
    TCCR2B = (1 << CS22);
    while (ASSR & 0x1F);
    TIFR2  = 0x07;
    TIMSK2 = (1 << TOIE2);

    EICRA = 0;                      // INT0 on a low level (enabled only for deep sleep)
    spiInit();
    sei();                          // everything is ready: interrupts on
}

// ---------------------------------------------------------------- drawing
const uint8_t dowTable[] PROGMEM = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
const char dowText[]   PROGMEM = "SUNMONTUEWEDTHUFRISAT";
const char monthText[] PROGMEM = "JANFEBMARAPRMAYJUNJULAUGSEPOCTNOVDEC";
const char colLetter[] PROGMEM = "BCADEFGH";

static void drawHeader(void)        // date, time and battery icon, on a black band
{
    char t[] = "MON-JAN-01  00:00";
    uint8_t h, mi, d, mo, y, w, i;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { h = hour; mi = minute; d = day; mo = month; y = year; headerDirty = 0; }
    uint8_t yy = y - (mo < 3);
    w = (yy + yy / 4 + pgm_read_byte(&dowTable[mo - 1]) + d) % 7;
    for (i = 0; i < 3; i++) {
        t[i]     = pgm_read_byte(&dowText[w * 3 + i]);
        t[4 + i] = pgm_read_byte(&monthText[(mo - 1) * 3 + i]);
    }
    t[8] = '0' + d / 10;  t[9] = '0' + d % 10;
    t[12] = '0' + h / 10; t[13] = '0' + h % 10;
    t[15] = '0' + mi / 10; t[16] = '0' + mi % 10;
    dispFillPage(0, 0xFF); dispFillPage(1, 0xFF);
    drawString(t, 26, 0, DRAW_INVERTED);
    if (batLevel >= BG_VOLTAGE / BAT_LOW_LEVEL) drawChar('u', 4, 0, DRAW_INVERTED);
}

static void drawKey(uint8_t key, uint16_t count)
{
    char t[] = "KEY 00  X-0";
    char n[6];
    t[4] = '0' + key / 10; t[5] = '0' + key % 10;
    t[8] = pgm_read_byte(&colLetter[key & 7]);
    t[10] = '1' + (key >> 3);
    dispFillPage(3, 0); dispFillPage(4, 0);
    drawString(t, 50, 3, DRAW_NORMAL);
    numToStr(count, n, 5);
    drawString(n, 140, 6, DRAW_NORMAL);
}

// ---------------------------------------------------------------- power
static void sleepUntilInterrupt(uint8_t mode)
{
    set_sleep_mode(mode);
    TCCR2B = (1 << CS22);                       // dummy write, wait one crystal cycle
    while (ASSR & (1 << TCR2BUB));
    cli();
    if (sleepMode != SLEEP_OFF) {               // still nothing to do?
        sleep_enable();
        sei();                                  // the instruction after SEI always runs,
        sleep_cpu();                            // so no interrupt can slip in between
        sleep_disable();
    }
    sei();
}

static void deepSleep(void)
{
    while (buttonPressedStatus);                // wait until ON is released and debounced:
                                                // a held key would trigger INT0 at once
    setBacklight(0);
    dispClear();
    CMD_MODE(); spiSend(0xAE);                  // display off
    PCICR = 0;                                  // keyboard interrupt off
    DDRC  = (1 << ROW3); PORTC = 0;             // only ROW3 drives: only ON can reach PD2
    EIFR  = (1 << INTF0);
    EIMSK = (1 << INT0);                        // ON wakes us
    sleepMode = SLEEP_DEEP;
    while (sleepMode == SLEEP_DEEP) sleepUntilInterrupt(SLEEP_MODE_PWR_SAVE);

    while (!(PIND & (1 << PD2)));               // wait for ON to be released
    _delay_ms(30);
    keyboardWait();
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { keyCount = keyRead = keyWrite = 0; }
    PCIFR = (1 << PCIF2);
    PCICR = (1 << PCIE2);
    powerOffTimer = AUTO_POWER_OFF;
    backlightTimer = BACKLIGHT_TIMEOUT;
    setBacklight(BRIGHTNESS);
}

// ---------------------------------------------------------------- main
int main(void)
{
    uint8_t key;
    uint16_t count = 0;

    setup();
    batLevel = batteryLevel();
    powerOffTimer = AUTO_POWER_OFF;
    backlightTimer = BACKLIGHT_TIMEOUT;
    setBacklight(BRIGHTNESS);

    for (;;) {
        dispInit();                             // (re)start the display
        dispClear();
        drawHeader();
        drawString("PX SKELETON", 50, 3, DRAW_NORMAL);

        for (;;) {
            // 1. work: handle every key waiting in the buffer
            while ((key = getKey()) != NO_KEY) {
                if (key == ON_BTN) break;
                drawKey(key, ++count);
            }
            if (key == ON_BTN) break;           // ON while awake: turn off

            // 2. redraw only what changed
            if (headerDirty) drawHeader();

            // 3. nothing left to do: light sleep until a key or the clock
            ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
                if (!keyCount && !buttonPressedStatus) sleepMode = SLEEP_LIGHT;
            }
            while (sleepMode == SLEEP_LIGHT) {
                sleepUntilInterrupt((TCCR1A & (1 << COM1A1)) ? SLEEP_MODE_IDLE
                                                             : SLEEP_MODE_PWR_SAVE);
                if (headerDirty) drawHeader();  // woken by a new minute
            }
        }

        deepSleep();                            // "off" until ON is pressed
    }
}
