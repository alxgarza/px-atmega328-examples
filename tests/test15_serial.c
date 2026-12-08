// test15_serial.c  -  Chapter 15: the serial port
// Sends a greeting and the battery voltage to a PC at 9600 baud, and shows on the
// display every line typed in the PC's terminal. Received bytes arrive by interrupt.
// Connect a 3.3 V USB-serial adapter to J2. The keyboard is not used: PD0 and PD1
// belong to the USART during this test.
// Flash it with:  make TEST=test15_serial flash   (font loaded in Chapter 7)

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/atomic.h>
#include <util/delay.h>
#include "px_lcd.h"
#include "px_font.h"
#include "px_text.h"

#define BAUD        9600
#define UBRR_VALUE  (F_CPU / (16UL * BAUD) - 1)     // 51 at 8 MHz: 9,615 baud, +0.2 %

volatile char    rxBuffer[16];      // ring buffer, filled by the receive interrupt
volatile uint8_t rxWrite, rxRead, rxCount;

ISR(USART_RX_vect)
{
    char c = UDR0;                  // reading UDR0 clears the RXC0 flag
    if (rxCount < sizeof(rxBuffer)) {
        rxBuffer[rxWrite] = c;
        rxWrite = (rxWrite + 1) % sizeof(rxBuffer);
        rxCount++;
    }
}

static void uartInit(void)
{
    UBRR0  = UBRR_VALUE;
    UCSR0A = 0;                                     // normal speed (U2X0 = 0)
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);         // 8 data bits, no parity, 1 stop bit
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);   // receiver, transmitter, RX interrupt
}

static void uartPut(char c)
{
    while (!(UCSR0A & (1 << UDRE0)));               // wait until the transmit buffer is free
    UDR0 = c;
}

static void uartPrint_P(const char *s)
{
    char c;
    while ((c = pgm_read_byte(s++)) != 0) uartPut(c);
}

static int uartGet(void)            // -1 if nothing has arrived
{
    int c = -1;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        if (rxCount) {
            c = rxBuffer[rxRead];
            rxRead = (rxRead + 1) % sizeof(rxBuffer);
            rxCount--;
        }
    }
    return c;
}

static uint8_t batteryLevel(void)   // from Chapter 13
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

const char hello[] PROGMEM = "\r\nPX test15: type a line and press Enter\r\n";
const char vcc[]   PROGMEM = "VCC = ";

int main(void)
{
    char line[24], text[6];
    uint8_t len = 0, seconds = 0;
    uint16_t cv;
    int c;

    spiInit();
    PORTB |= (1 << DISP_LED);
    dispInit();
    dispClear();
    drawString("SERIAL 9600 8N1", 30, 0, DRAW_NORMAL);

    uartInit();
    sei();
    uartPrint_P(hello);

    for (;;) {
        while ((c = uartGet()) >= 0) {
            if (c == '\r' || c == '\n') {           // end of line: show it
                if (len) {
                    line[len] = 0;
                    dispFillPage(3, 0); dispFillPage(4, 0);
                    drawString(line, 4, 3, DRAW_NORMAL);
                    uartPut('\r'); uartPut('\n');
                    len = 0;
                }
            } else if (c >= ' ' && c <= 'Z' && len < sizeof(line) - 1) {
                line[len++] = c;
                uartPut(c);                         // echo it back to the terminal
            } else if (c >= 'a' && c <= 'z' && len < sizeof(line) - 1) {
                line[len++] = c - 32;               // the font's lowercase slots are symbols
                uartPut(c);
            }
        }

        _delay_ms(10);
        if (++seconds >= 100) {                     // about once a second
            seconds = 0;
            cv = 28160 / batteryLevel();            // VCC x 100
            text[0] = '0' + cv / 100; text[1] = '.';
            text[2] = '0' + (cv / 10) % 10; text[3] = '0' + cv % 10; text[4] = 'V'; text[5] = 0;
            drawString(text, 140, 6, DRAW_NORMAL);
            if (len == 0) {                         // don't break into a line being typed
                uartPrint_P(vcc);
                for (uint8_t i = 0; i < 5; i++) uartPut(text[i]);
                uartPut('\r'); uartPut('\n');
            }
        }
    }
}
