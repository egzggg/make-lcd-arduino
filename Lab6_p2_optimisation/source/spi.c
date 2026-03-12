// //#include "spi.h"
// #include <avr/io.h>

// #define MOSI PB3
// #define SCK PB5
// #define SS PB2
// #define OE PB0
// #define ST_CP PB1

// void spi_init(void)
// {
//     DDRB |= (1 << MOSI | 1 << SCK | 1 << SS | 1 << OE | 1 << ST_CP);
//     SPCR = (1 << SPE | 1 << MSTR);
//     PORTB &= ~(1 << MOSI | 1 << SCK);
// }

// void spi_send(uint8_t data)
// {
//     SPDR = data;
//     while (!(SPSR & (1 << SPIF)));
// }