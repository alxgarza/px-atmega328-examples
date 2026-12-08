// px_text.h  -  text drawing from Chapter 7, shared by later tests
// Needs px_lcd.h and px_font.h included first. All functions are static.

#ifndef PX_TEXT_H
#define PX_TEXT_H

#include <avr/pgmspace.h>
#include <avr/eeprom.h>

#define DRAW_NORMAL   0x00
#define DRAW_INVERTED 0xFF

// Draw one character at column x of page (it covers page and page+1).
// Returns the column where the next character starts.
static __attribute__((unused)) uint8_t drawChar(char c, uint8_t x, uint8_t page, uint8_t color)
{
    uint8_t  index = c - 32;
    uint16_t start = index ? pgm_read_word(&FONT_12X7_END[index - 1]) : 0;
    uint8_t  width = pgm_read_word(&FONT_12X7_END[index]) - start;
    uint8_t  top[16], bottom[16], i;

    for (i = 0; i < width; i++) {
        uint16_t k      = start + i;
        uint8_t  packed = eeprom_read_byte(&eepromFONT_12X7comp[k >> 1]);
        uint8_t  high   = (k & 1) ? (packed >> 4) : (packed & 0x0F);
        uint16_t column = (((uint16_t)high << 8) | eeprom_read_byte(&eepromFONT_12X7[k])) << 2;
        top[i]    = (uint8_t)column ^ color;
        bottom[i] = (uint8_t)(column >> 8) ^ color;
    }
    dispGoto(x, page);     for (i = 0; i < width; i++) spiSend(top[i]);
    dispGoto(x, page + 1); for (i = 0; i < width; i++) spiSend(bottom[i]);
    return x + width + 1;
}

static __attribute__((unused)) uint8_t drawString(const char *s, uint8_t x, uint8_t page, uint8_t color)
{
    while (*s) x = drawChar(*s++, x, page, color);
    return x;
}

static __attribute__((unused)) uint8_t drawString_P(const char *s, uint8_t x, uint8_t page, uint8_t color)
{
    char c;
    while ((c = pgm_read_byte(s++)) != 0) x = drawChar(c, x, page, color);
    return x;
}

// Write n as decimal into buf, right-aligned in width characters (spaces in front).
static __attribute__((unused)) void numToStr(uint16_t n, char *buf, uint8_t width)
{
    buf[width] = 0;
    do {
        buf[--width] = '0' + n % 10;
        n /= 10;
    } while (n && width);
    while (width) buf[--width] = ' ';
}

#endif
