// test07_text.c  -  Chapter 7: fonts and text
// Draws the PX start-up screen with the 12-pixel font stored in EEPROM.
// Flash it with:  make TEST=test07_text flash eeprom

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"

#define DRAW_NORMAL   0x00
#define DRAW_INVERTED 0xFF

// Draw one character with its top-left corner at column x of page (uses page and page+1).
// Returns the column where the next character starts.
static uint8_t drawChar(char c, uint8_t x, uint8_t page, uint8_t color)
{
    uint8_t  index = c - 32;                        // the font starts at ASCII 32
    uint16_t start = index ? pgm_read_word(&FONT_12X7_END[index - 1]) : 0;
    uint16_t end   = pgm_read_word(&FONT_12X7_END[index]);
    uint8_t  width = end - start;
    uint8_t  top[16], bottom[16];
    uint8_t  i;

    for (i = 0; i < width; i++) {
        uint16_t k      = start + i;                                  // column number in the font
        uint8_t  low    = eeprom_read_byte(&eepromFONT_12X7[k]);      // pixels 0..7
        uint8_t  packed = eeprom_read_byte(&eepromFONT_12X7comp[k >> 1]);
        uint8_t  high   = (k & 1) ? (packed >> 4) : (packed & 0x0F);  // pixels 8..11
        uint16_t column = (((uint16_t)high << 8) | low) << 2;         // 12 pixels, 2 down

        top[i]    = (uint8_t)column        ^ color;
        bottom[i] = (uint8_t)(column >> 8) ^ color;
    }

    dispGoto(x, page);
    for (i = 0; i < width; i++) spiSend(top[i]);
    dispGoto(x, page + 1);
    for (i = 0; i < width; i++) spiSend(bottom[i]);

    return x + width + 1;                           // one blank column between characters
}

static uint8_t drawString_P(const char *s, uint8_t x, uint8_t page, uint8_t color)
{
    char c;
    while ((c = pgm_read_byte(s++)) != 0) x = drawChar(c, x, page, color);
    return x;
}

const char header[]  PROGMEM = "MON-DEC-07  7:48PM";
const char hello[]   PROGMEM = "HELLO!";
const char symbols[] PROGMEM = "s p z d k t u";     // sigma pi sqrt integral delta arrow battery
const char model[]   PROGMEM = "PX-16C";
const char version[] PROGMEM = "VER: 0.904";

int main(void)
{
    spiInit();
    PORTB |= (1 << DISP_LED);
    dispInit();
    dispClear();

    dispFillPage(0, 0xFF);                          // black band for the header
    dispFillPage(1, 0xFF);
    drawString_P(header, 25, 0, DRAW_INVERTED);     // white text on black

    drawString_P(hello,   72, 2, DRAW_NORMAL);
    drawString_P(symbols, 60, 4, DRAW_NORMAL);
    drawString_P(model,    0, 6, DRAW_NORMAL);
    drawString_P(version,120, 6, DRAW_NORMAL);

    for (;;) {
    }
}
