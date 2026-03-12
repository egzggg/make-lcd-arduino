#define F_CPU 16000000UL
#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>


#define BTN_INIT() PORTB &= ~(1 << PB0)

void io_init(void);
// void btod(uint16_t data);
void t1_init(void);
void int_init(void);
void t1_start(void);
// void t1_stop(void);
//void display(uint16_t data);

void spi_send(uint8_t data);
void spi_init(void);
void mode_1(void);
void mode_2(void);

volatile uint16_t cnt = 0;
volatile uint8_t switch_state = 0;
volatile uint8_t bcd_buffer[] = {0, 0, 0, 0};
volatile uint8_t data = 1;
volatile uint8_t flag = 0;

int main(void)
{
  io_init();
  spi_init();
  t1_init();
  t1_start();
  int_init();

  //BTN_INIT();
  //display(0);
  while (1)
  {
  }
}

// --------------------------------------------

ISR(TIMER1_COMPA_vect)
{
  switch(flag)
  {
    case 0:
      mode_1();
      break;
    case 1:
      mode_2();
  }
}

ISR(INT0_vect)
{
  if (++flag == 2) flag = 0;
  switch(flag){
    case 0:
      data = 0x01;
      break;
    case 1:
      data = 0xff;
      break;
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

// void t1_stop(void)
// {
//   TIMSK1 &= ~(1 << OCIE1A);
// }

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

void mode_1(void)
{
  static uint8_t dir = 1;
  PORTB &= ~(1 << PB1); // clk_out = 0
  spi_send(data);
  if (data == 0x80) 
    {
        dir = 0; 
    }
  if (data == 0x01) dir = 1;
    if (dir) data <<= 1; // frame = frame << 1;
    else data >>= 1;
    
  PORTB |= (1 << PB1); // clk_out = 1
  
}

void mode_2(void)
{
  PORTB &= ~(1 << PB1); // clk_out = 0 
  data = ~data;
  spi_send(data);
  PORTB |= (1 << PB1); // clk_out = 1
}
