// test08_backlight.c  -  Chapter 8: backlight with PWM
// Steps through the ten PX brightness levels, then fades the backlight up and down.
// Flash it with:  make TEST=test08_backlight flash eeprom

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"

static uint8_t drawChar(char c, uint8_t x, uint8_t page)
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
        top[i] = column; bottom[i] = column >> 8;
    }
    dispGoto(x, page);     for (i = 0; i < width; i++) spiSend(top[i]);
    dispGoto(x, page + 1); for (i = 0; i < width; i++) spiSend(bottom[i]);
    return x + width + 1;
}

static uint8_t drawString(const char *s, uint8_t x, uint8_t page)
{
    while (*s) x = drawChar(*s++, x, page);
    return x;
}

// Timer 1: 8-bit phase-correct PWM on OC1A (PB1), no prescaler, as in the PX firmware.
static void pwmInit(void)
{
    DDRB  |= (1 << PB1);
    TCCR1A = (1 << WGM10);                  // mode 1: PWM, phase correct, 8-bit (TOP = 255)
    TCCR1B = (1 << CS10);                   // clock = F_CPU: 8 MHz / 510 = 15.7 kHz
}

// The PX setBacklight(): 0 is off, 1..9 give a duty cycle of (level + 1) x 10 %.
static void setBacklight(uint8_t level)
{
    if (level == 0) {
        TCCR1A &= ~(1 << COM1A1);           // disconnect OC1A: PB1 follows PORTB, which is 0
    } else {
        TCCR1A |= (1 << COM1A1);            // non-inverting PWM on OC1A
        OCR1A = ((level + 1) * 255) / 10;   // 51 .. 255
    }
}

int main(void)
{
    char text[] = "BKLT 0";
    uint8_t level;
    uint16_t v;

    spiInit();
    dispInit();
    dispClear();
    pwmInit();

    for (;;) {
        for (level = 0; level <= 9; level++) {          // the ten settings levels
            setBacklight(level);
            text[5] = '0' + level;
            drawString(text, 70, 3);
            _delay_ms(800);
        }

        dispFillPage(3, 0); dispFillPage(4, 0);
        drawString("FADE", 74, 3);
        TCCR1A |= (1 << COM1A1);
        for (v = 0; v < 512; v++) {                     // up, then down again
            OCR1A = (v < 256) ? v : 511 - v;
            _delay_ms(4);
        }
        dispFillPage(3, 0); dispFillPage(4, 0);
    }
}
