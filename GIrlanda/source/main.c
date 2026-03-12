#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

#define SET_BIT(PORT, BIT) (PORT |= (1 << BIT))
#define MAX_VALUE (100)

volatile uint32_t frame = (uint32_t)0x01;
volatile uint8_t dir = 1;
volatile uint8_t pos = 0;
volatile uint8_t flag = 1;

void init(void);
void runing(void);
void accamulation(void);
void runing_for_3(void);
void generate_frame(void);
void spi_send19(uint32_t data);

void io_init(void);
// void btod(uint16_t data);
void t1_init(void);
void int_init(void);
void t1_start(void);
// void t1_stop(void);
//void display(uint16_t data);

void spi_send(uint8_t data);
void spi_init(void);

int main(void)
{
	//init();
  io_init();
  spi_init();
  t1_init();
  t1_start();
  int_init();
  spi_send19(frame);
    //uint32_t count = 0;
  while(1) 
  {
  }
}
//------------------------------------

ISR(TIMER1_COMPA_vect)
{
  switch(pos)
  {
    case 0:
      runing();;
      break;
    case 1:
      accamulation();
      break;
    case 2:
      runing_for_3();
      break;
  }

}

ISR(INT0_vect)
{
  if (++pos == 3) pos = 0;
  switch(pos){
    case 0:
      frame = (uint32_t)0x01;
      break;
    case 1:
      frame = (uint32_t)0x01;
      break;
    case 2:
      frame = (uint32_t)0x07; 
  }
}

//------------------------------------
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
  OCR1A = 15000;
}

void t1_start(void)
{
  TCNT1 = 0;
  TIMSK1 |= (1 << OCIE1A);
}
//------------------------------------
void spi_init(void)
{
  DDRB |= (1 << PB3 | 1 << PB5 | 1 << PB2 | 1 << PB0 | 1 << PB1);
  SPCR = (1 << SPE | 1 << MSTR);
  PORTB &= ~(1 << PB3 | 1 << PB5);
}

// void spi_send(uint32_t data)
// {
//   SPDR = data;
//   while (!(SPSR & (1 << SPIF)));
// }

void spi_send19(uint32_t data)
{
  SPDR = (data >> 16);   // старшие 8 бит 
  while (!(SPSR & (1 << SPIF)));

  SPDR = (data >> 8);    // средние 8 бит 
  while (!(SPSR & (1 << SPIF)));

  SPDR = data;           // младшие 8 бит
  while (!(SPSR & (1 << SPIF)));
}
//------------------------------------

void runing(void)
{
    PORTB &= ~(1 << PB1); // clk_out = 0 
    spi_send19(frame);
    if (frame >= (uint32_t)1 << 18) 
    {
      dir = 0; 
    }
    if (frame == 0x00000001) dir = 1;
    if (dir) frame <<= 1; // frame = frame << 1;
    else frame >>= 1;
    
    PORTB |= (1 << PB1); // clk_out = 1     

}

void accamulation(void)
{
    PORTB &= ~(1 << PB1); // clk_out = 0
    
    if (frame >= (uint32_t)1 << 18) {dir = 0;}
    if (frame == 0x00000000) 
    {
      dir = 1;
      frame = 1;
      
    }
    spi_send19(frame);
    if (dir) {
      frame |= (frame << 1);
    } // frame = frame << 1;
    else {frame >>= 1;}
    PORTB |= (1 << PB1); // clk_out = 1
}

void runing_for_3(void)
{
    PORTB &= ~(1 << PB1); // clk_out = 0  
    spi_send19(frame);
    if (frame >= ((uint32_t)0x07 << 16)) 
    {
        dir = 0; // переполнение uint16_t
    }
    if (frame == 0x07) dir = 1;
    
    if (dir)
    { 
       frame <<= 1; 
    }// frame = frame << 1;
    else frame >>= 1;
    
    PORTB |= (1 << PB1); // clk_out = 1    
}