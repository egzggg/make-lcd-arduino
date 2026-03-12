#define F_CPU 16000000UL
#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>


#define BTN_INIT() PORTB &= ~(1 << PB0)

uint8_t segments[] = {
  0b00111111, // 0 - A, B, C, D, E, F
  0b00000110, // 1 - B, C
  0b01011011, // 2 - A, B, D, E, G
  0b01001111, // 3 - A, B, C, D, G
  0b01100110, // 4 - B, C, F, G
  0b01101101, // 5 - A, C, D, F, G
  0b01111101, // 6 - A, C, D, E, F, G
  0b00000111, // 7 - A, B, C
  0b01111111, // 8 - A, B, C, D, E, F, G
  0b01101111, // 9 - A, B, C, D, F, G
};

void io_init(void);
void btod(uint16_t data);
void t1_init(void);
void int_init(void);
void t1_start(void);
void t1_stop(void);
void display(uint16_t data);

void spi_send(uint8_t data);
void spi_init(void);

volatile uint16_t cnt = 0;
volatile uint8_t switch_state = 0;
volatile uint8_t bcd_buffer[] = {0, 0, 0, 0};

int main(void)
{
  io_init();
   t1_start();
  spi_init();
  t1_init();
  int_init();
  BTN_INIT();
  display(0);
  while (1)
  {
  }
}

// --------------------------------------------
ISR(TIMER1_COMPA_vect)
{
  display(cnt);
  if (cnt < 9999)
  {
    cnt++;
  }
  else
  {
    cnt = 0;
  }
}

ISR(INT0_vect)
{
  if (switch_state == 0)
  {
    switch_state = 1;
    t1_start();
  }
  else
  {
    t1_stop();
    display(cnt);
    switch_state = 0;
    cnt = 0;
  }
}

// --------------------------------------------
void io_init(void)
{
  DDRD &= ~(1 << PD2);
  PORTD |= (1 << PD2);
}

void int_init(void)
{
  EIMSK |= (1 << INT0);
  EICRA |= (1 << ISC01);
  sei();
}

void t1_init(void)
{
  TCCR1A = 0;
  TCCR1B = (1 << CS11 | 1 << CS10 | 1 << WGM12);
  TCNT1 = 0;
  OCR1A = 15624;
}

void t1_start(void)
{
  TCNT1 = 0;
  TIMSK1 |= (1 << OCIE1A);
}

void t1_stop(void)
{
  TIMSK1 &= ~(1 << OCIE1A);
}

void btod(uint16_t data)
{
  bcd_buffer[3] = (uint8_t)(data / 1000);
  data = data % 1000;
  bcd_buffer[2] = (uint8_t)(data / 100);
  data = data % 100;
  bcd_buffer[1] = (uint8_t)(data / 10);
  data = data % 10;
  bcd_buffer[0] = (uint8_t)(data);
}

void display(uint16_t data)
{
  btod(data);
  PORTB &= ~(1 << PB1); // clk_out = 0
  spi_send(segments[bcd_buffer[0]]);
  spi_send(segments[bcd_buffer[1]]);
  spi_send(segments[bcd_buffer[2]]);
  spi_send(segments[bcd_buffer[3]]);
  PORTB |= (1 << PB1); // clk_out = 1
}

void spi_init(void)
{
  DDRB |= (1 << PB3 | 1 << PB5 | 1 << PB2 | 1 << PB0 | 1 << PB1);
  SPCR = (1 << SPE | 1 << MSTR);
  PORTB &= ~(1 << PB3 | 1 << PB5);
}

void spi_send(uint8_t data)
{
  SPDR = data;
  while (!(SPSR & (1 << SPIF)));
}