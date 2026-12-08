// test10_keys.c  -  Chapter 10: reading the keyboard
// Reads keys the way the PX does: a pin-change interrupt, a row/column swap,
// and a ring buffer. Shows each key's code and switch name on the display.
// Flash it with:  make TEST=test10_keys flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

#define SPEAKER     PC5
#define ROWS_DDR    DDRC
#define ROWS_PORT   PORTC
#define ROWS_PIN    PINC
#define COLS_DDR    DDRD
#define COLS_PORT   PORTD
#define COLS_PIN    PIND
#define NO_KEY      0xFF

volatile uint8_t keyBuffer[8];      // ring buffer: the interrupt writes, main reads
volatile uint8_t keyWrite, keyRead, keyCount;

static void waitForKeys(void)       // the resting state: rows low, columns pulled up
{
    COLS_DDR  = 0x00;
    COLS_PORT = 0xFF;
    ROWS_DDR  = 0x1F | (1 << SPEAKER);
    ROWS_PORT = 0x00;
}

ISR(PCINT2_vect)
{
    uint8_t cols = ~COLS_PIN;       // a pressed key reads 0; invert so it reads 1
    uint8_t rows, col, row, i;

    if (cols == 0 || (cols & (cols - 1))) return;   // released, or two columns: ignore

    // swap: rows become inputs with pull-ups, columns drive low
    ROWS_DDR  = (1 << SPEAKER);
    ROWS_PORT = 0x1F;
    COLS_DDR  = 0xFF;
    COLS_PORT = 0x00;

    for (i = 0; i < 150; i++) {     // the key click; also lets the contacts settle
        ROWS_PORT ^= (1 << SPEAKER);
        _delay_us(250);
    }

    rows = ~ROWS_PIN & 0x1F;        // which row is pulled low now?

    if (rows && !(rows & (rows - 1))) {             // exactly one row
        col = 0; while (cols >>= 1) col++;          // bit number of the column
        row = 0; while (rows >>= 1) row++;          // bit number of the row

        if (keyCount < 8) {
            keyBuffer[keyWrite] = (row << 3) | col; // the PX key code
            keyWrite = (keyWrite + 1) & 7;
            keyCount++;
        }
        PCICR = 0;                  // no more key interrupts until it is released
    }

    ROWS_PORT &= ~(1 << SPEAKER);
    waitForKeys();
}

static uint8_t getKey(void)
{
    uint8_t key = NO_KEY;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (keyCount) {
            key = keyBuffer[keyRead];
            keyRead = (keyRead + 1) & 7;
            keyCount--;
        }
    }
    return key;
}

// Port D bit -> column letter of the switch name (COL0 is PD2, COL1 PD0, COL2 PD1 ...)
const char colLetter[8] PROGMEM = { 'B', 'C', 'A', 'D', 'E', 'F', 'G', 'H' };

int main(void)
{
    uint8_t key, quiet;
    uint16_t presses = 0;
    char text[8];

    spiInit();
    PORTB |= (1 << DISP_LED);
    dispInit();
    dispClear();
    drawString("PRESS A KEY", 50, 0, DRAW_NORMAL);

    waitForKeys();
    PCMSK2 = 0xFF;                  // all eight columns can raise PCINT2
    PCICR  = (1 << PCIE2);          // enable pin-change interrupts on port D
    sei();

    for (;;) {
        key = getKey();
        if (key != NO_KEY) {
            presses++;
            dispFillPage(3, 0); dispFillPage(4, 0);
            numToStr(key, text, 2);
            drawString("CODE", 30, 3, DRAW_NORMAL);
            drawString(text, 70, 3, DRAW_NORMAL);
            text[0] = pgm_read_byte(&colLetter[key & 7]);   // switch name, e.g. A-4
            text[1] = '-';
            text[2] = '1' + (key >> 3);
            text[3] = 0;
            drawString("SWITCH", 100, 3, DRAW_NORMAL);
            drawString(text, 150, 3, DRAW_NORMAL);
            numToStr(presses, text, 4);
            drawString(text, 150, 6, DRAW_NORMAL);
        }

        if (!(PCICR & (1 << PCIE2))) {      // waiting for the key to be released
            quiet = 0;
            while (quiet < 20) {            // 20 ms in a row with no column low
                quiet = (COLS_PIN == 0xFF) ? quiet + 1 : 0;
                _delay_ms(1);
            }
            PCIFR = (1 << PCIF2);           // forget changes seen while disabled
            PCICR = (1 << PCIE2);
        }
    }
}
