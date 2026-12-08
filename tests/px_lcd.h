// px_lcd.h  -  the UC1609 display driver from Chapter 6, shared by later tests
// Include it in one .c file only: all functions are static.

#ifndef PX_LCD_H
#define PX_LCD_H

#include <avr/io.h>
#include <util/delay.h>

#define DISP_CD     PB0     // low: command, high: data
#define DISP_LED    PB1     // backlight
#define DISP_RST    PB2     // display reset (also SS)
#define SPI_MOSI    PB3
#define SPI_SCK     PB5

#define COLUMNS     192
#define PAGES       8

#define CMD_MODE()  (PORTB &= ~(1 << DISP_CD))
#define DATA_MODE() (PORTB |=  (1 << DISP_CD))

static void spiInit(void)
{
    DDRB |= (1 << SPI_MOSI) | (1 << SPI_SCK) | (1 << DISP_CD) | (1 << DISP_RST) | (1 << DISP_LED);
    SPCR  = (1 << SPE) | (1 << MSTR);   // SPI on, master, mode 0, MSB first
    SPSR  = (1 << SPI2X);               // double speed: F_CPU / 2 = 4 MHz
}

static void spiSend(uint8_t data)
{
    SPDR = data;
    while (!(SPSR & (1 << SPIF)));
}

static void dispContrast(uint8_t level)  // level 0..15, as in the PX settings
{
    CMD_MODE();
    spiSend(0x81);
    spiSend(0x81 | (level * 4 + 5));
}

static void dispInit(void)
{
    PORTB |= (1 << DISP_RST);
    _delay_ms(3);
    PORTB &= ~(1 << DISP_RST);
    _delay_ms(3);
    PORTB |= (1 << DISP_RST);
    _delay_ms(5);

    CMD_MODE();
    spiSend(0xA0 | 0x00);               // frame rate 76 fps
    spiSend(0xE8 | 0x03);               // bias ratio
    spiSend(0x28 | 0x03 | 0x04);        // power control: charge pump on
    spiSend(0x24 | 0x03);               // temperature compensation
    spiSend(0x88 | 0x01);               // RAM address auto-increment
    _delay_ms(200);

    dispContrast(4);
    CMD_MODE();
    spiSend(0xC0 | 0x04);               // normal orientation
    spiSend(0xAF);                      // display on
}

static void dispGoto(uint8_t col, uint8_t page)
{
    CMD_MODE();
    spiSend(0xB0 | page);
    spiSend(0x10 | (col >> 4));
    spiSend(0x00 | (col & 0x0F));
    DATA_MODE();
}

static void dispFillPage(uint8_t page, uint8_t value)   // one 8-pixel band
{
    uint8_t x;
    dispGoto(0, page);
    for (x = 0; x < COLUMNS; x++) spiSend(value);
}

static void dispClear(void)
{
    uint8_t p;
    for (p = 0; p < PAGES; p++) dispFillPage(p, 0x00);
}

#endif
