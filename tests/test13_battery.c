// test13_battery.c  -  Chapter 13: the battery gauge
// Measures VCC by reading the internal 1.1 V bandgap against VCC, as the PX does,
// once in 8-bit form (the firmware's way) and once with all 10 bits.
// Flash it with:  make TEST=test13_battery flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

#define BG_VOLTAGE   28160          // 256 x 1.1 V x 100, from main.h
#define BAT_LOW      280            // 2.80 V, from main.h

// The PX batteryLevel(): returns ADCH, the top 8 bits of the bandgap reading.
static uint8_t batteryLevel(void)
{
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS0);     // ADC on, clock 8 MHz / 32
    ADMUX  = (1 << REFS0)                                   // reference: AVCC (= VCC)
           | (1 << MUX3) | (1 << MUX2) | (1 << MUX1)        // input: 1.1 V bandgap
           | (1 << ADLAR);                                  // left-adjust: ADCH = top 8 bits
    _delay_us(100);                                         // let the bandgap settle
    ADCSRA |= (1 << ADSC);                                  // start a conversion
    while (ADCSRA & (1 << ADSC));                           // wait for it to finish
    uint8_t value = ADCH;
    ADCSRA = 0;                                             // ADC off: saves power
    return value;
}

// The same measurement with all 10 bits.
static uint16_t batteryLevel10(void)
{
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1);     // clock 8 MHz / 64 = 125 kHz
    ADMUX  = (1 << REFS0) | (1 << MUX3) | (1 << MUX2) | (1 << MUX1);   // right-adjusted
    _delay_us(100);
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    uint16_t value = ADC;           // ADCL then ADCH, read together
    ADCSRA = 0;
    return value;
}

static void volts(uint16_t centivolts, char *s)     // 299 -> "2.99V"
{
    s[0] = '0' + centivolts / 100;
    s[1] = '.';
    s[2] = '0' + (centivolts / 10) % 10;
    s[3] = '0' + centivolts % 10;
    s[4] = 'V';
    s[5] = 0;
}

int main(void)
{
    char text[8];
    uint8_t raw8;
    uint16_t raw10, cv;

    spiInit();
    PORTB |= (1 << DISP_LED);
    dispInit();
    dispClear();
    drawString("8 BIT", 4, 0, DRAW_NORMAL);
    drawString("10 BIT", 4, 3, DRAW_NORMAL);
    drawString("LOW AT 2.80V", 4, 6, DRAW_NORMAL);

    for (;;) {
        raw8 = batteryLevel();
        cv = BG_VOLTAGE / raw8;                          // VCC x 100, the PX formula
        numToStr(raw8, text, 4);  drawString(text, 70, 0, DRAW_NORMAL);
        volts(cv, text);          drawString(text, 130, 0, DRAW_NORMAL);

        raw10 = batteryLevel10();
        cv = (uint16_t)(1100UL * 1024 / raw10 / 10);     // VCC x 100 from 10 bits
        numToStr(raw10, text, 4); drawString(text, 70, 3, DRAW_NORMAL);
        volts(cv, text);          drawString(text, 130, 3, DRAW_NORMAL);

        // The PX compares raw values: a HIGHER reading means a LOWER voltage
        if (raw8 >= BG_VOLTAGE / BAT_LOW) drawChar('u', 170, 6, DRAW_NORMAL);   // battery icon
        else { dispGoto(170, 6); for (uint8_t i = 0; i < 12; i++) spiSend(0);
               dispGoto(170, 7); for (uint8_t i = 0; i < 12; i++) spiSend(0); }

        _delay_ms(1000);
    }
}
