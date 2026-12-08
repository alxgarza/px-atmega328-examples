// test06_display.c  -  Chapter 6: SPI and the UC1609 display
// Starts the display, then cycles through test patterns and a frame.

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
    SPDR = data;                        // start shifting out 8 bits
    while (!(SPSR & (1 << SPIF)));      // wait until all 8 are gone
}

static void dispContrast(uint8_t level)  // level 0..15, as in the PX settings
{
    uint8_t value = level * 4 + 5;
    CMD_MODE();
    spiSend(0x81);                      // "set contrast" (two-byte command)
    spiSend(0x81 | value);              // value as the PX firmware sends it
}

static void dispInit(void)
{
    PORTB |= (1 << DISP_RST);           // hardware reset pulse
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
    _delay_ms(200);                     // let the charge pump settle

    dispContrast(4);
    CMD_MODE();
    spiSend(0xC0 | 0x04);               // normal orientation
    spiSend(0xAF);                      // display on
}

static void dispGoto(uint8_t col, uint8_t page)
{
    CMD_MODE();
    spiSend(0xB0 | page);               // page 0..7
    spiSend(0x10 | (col >> 4));         // column, high nibble
    spiSend(0x00 | (col & 0x0F));       // column, low nibble
    DATA_MODE();
}

static void dispFill(uint8_t even, uint8_t odd)
{
    uint16_t i;
    dispGoto(0, 0);
    for (i = 0; i < COLUMNS * PAGES; i++) {
        spiSend((i & 1) ? odd : even);  // alternate two bytes, column by column
    }
}

static void dispFrame(void)
{
    uint8_t x, p;
    dispFill(0x00, 0x00);
    dispGoto(0, 0);
    for (x = 0; x < COLUMNS; x++) spiSend(0x01);   // top edge: bit 0 of page 0
    dispGoto(0, PAGES - 1);
    for (x = 0; x < COLUMNS; x++) spiSend(0x80);   // bottom edge: bit 7 of page 7
    for (p = 0; p < PAGES; p++) {
        dispGoto(0, p);           spiSend(0xFF);   // left edge
        dispGoto(COLUMNS - 1, p); spiSend(0xFF);   // right edge
    }
}

int main(void)
{
    spiInit();
    PORTB |= (1 << DISP_LED);           // backlight on
    dispInit();

    for (;;) {
        dispFill(0xFF, 0xFF); _delay_ms(1000);   // all pixels on
        dispFill(0x55, 0x55); _delay_ms(1000);   // horizontal lines
        dispFill(0xFF, 0x00); _delay_ms(1000);   // vertical lines
        dispFill(0xAA, 0x55); _delay_ms(1000);   // checkerboard
        dispFrame();          _delay_ms(2000);   // a border around the screen
    }
}
