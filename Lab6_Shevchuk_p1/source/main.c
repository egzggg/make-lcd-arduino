/*
 * Lab6_shevchuk_p1.c
 *
 * Created: 24.10.2025 20:23:13
 * Author : user
 */

#define F_CPU 16000000UL
#define TICK 16
#define MAX_VALUE 9999
#define MIN_VALUE 0
#define TIMER_TRIG 100

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>
#include <stdint.h>

/* 7-segment codes for common-cathode (segments: A..G, dp unused) */
static const uint8_t segments[] = {
  0b00111111, /* 0 - A, B, C, D, E, F */
  0b00000110, /* 1 - B, C */
  0b01011011, /* 2 - A, B, D, E, G */
  0b01001111, /* 3 - A, B, C, D, G */
  0b01100110, /* 4 - B, C, F, G */
  0b01101101, /* 5 - A, C, D, F, G */
  0b01111101, /* 6 - A, C, D, E, F, G */
  0b00000111, /* 7 - A, B, C */
  0b01111111, /* 8 - A, B, C, D, E, F, G */
  0b01101111  /* 9 - A, B, C, D, F, G */
};

/* Function prototypes */
static void InitPorts(void);
static void InitTimer0(void);
static void send_data(uint8_t digit,uint8_t index); //
static void Bin2Dec(uint16_t value);
static void InitTimer1(void);

/* Shared state */
volatile uint16_t cnt = 0;
volatile uint8_t switch_state = 0;
volatile uint8_t bcd_buffer[4] = {0, 0, 0, 0};
volatile uint16_t ms_counter = 0;
volatile uint8_t flag_100ms = 0;

int main(void)
{
  InitPorts();
  InitTimer0();
  InitTimer1();
  /* External INT0: falling edge */
  EIMSK |= (1 << INT0);
  EICRA |= (1 << ISC01);
  sei(); /* global interrupts */
  while (1) 
  {
    if (switch_state == 0) 
    {
      if (flag_100ms)
      {
        Bin2Dec(cnt);
        if (cnt < MAX_VALUE) 
        {
          cnt++;
        } 
        else 
        {
          cnt = MIN_VALUE;
        }
        flag_100ms = 0;
      }
    }
  }

  /* never reached */
  return 0;
}

/* Timer0 Compare Match A interrupt: multiplex display */
ISR(TIMER0_COMPA_vect)
{
    static uint8_t digit = 0;
    //send_data(bcd_buffer[3 - digit], digit);
    send_data(bcd_buffer[3 - digit], digit);
    digit = (digit + 1) % 4;   // 0 → 1 → 2 → 3 → 0
}

ISR(TIMER1_COMPA_vect) 
{
  flag_100ms = 1;
}

/* External INT0: toggle/ reset switch_state and counter */
ISR(INT0_vect)
{
  if (switch_state == 0) 
  {
    switch_state = 1;
  } 
  else 
  {
    switch_state = 0;
    cnt = 0;
  }
}

/* Port configuration:
 * - PORTB: segment data (outputs)
 * - PORTC PC0..PC3: digit selects (outputs, active low)
 * - PD2 (INT0): input with pull-up
 */
static void InitPorts(void)
{
  DDRB = 0xFF;                      /* all PORTB pins as outputs (segments) */
  DDRC = (1 << PC0) | (1 << PC1) | (1 << PC2) | (1 << PC3) | (1 << PC4); /* digit selects */
  PORTC = 0x0F;                     /* deselect all digits (pins high if active-low) */
  DDRD &= ~(1 << PD2);              /* PD2 (INT0) as input */
  PORTD |= (1 << PD2);              /* enable pull-up on PD2 */
}

/* Send single digit to display at index (0..3):
 * - index selects which digit line to pull low (active low)
 * - digit is 0..9 (index into segments[])
 */

static void send_data(uint8_t value, uint8_t digit)
{
  PORTC |= 0x0f;                 // выключить все разряды
  uint8_t lsi = segments[value];
  PORTB = lsi;//segments[value];      // сегменты

  if (lsi & (1 << 6))
  {
    PORTC |= (1 << PC4);   
  }   
  else 
  {
    PORTC &= ~(1 << PC4); 
  }
  PORTC &= ~(1 << digit);       // включить нужный разряд
}

/* Timer0 initialization: CTC mode, prescaler 1024, OCR0A for compare */
static void InitTimer0(void)
{
  TCCR0A = (1 << WGM01);                  /* CTC mode (clear on compare match) */
  TCCR0B = (1 << CS02) | (1 << CS00);     /* prescaler = clk/1024 */
  TCNT0 = 0x00;                           /* start value */
  OCR0A = TICK;                             /* compare value */
  TIMSK0 |= (1 << OCIE0A);                /* enable Compare Match A interrupt */
}
static void InitTimer1(void)
{
  TCCR1B = (1 << WGM12) | (1 << CS12) | (1 << CS10); // включен СТС режим а также настроен предделитель на 1024 
  OCR1A = 1562; // по формуле для того чтобы добится прерывания раз в 100 милисекунд нам нужно данное значение
  TIMSK1 = (1 << OCIE1A); // разрешение прерывания
}

/* Convert binary value (0..9999) to BCD digits in bcd_buffer[0..3]:
 * bcd_buffer[0] = least significant digit (units)
 * bcd_buffer[3] = most significant digit (thousands)
 */
static void Bin2Dec(uint16_t value)
{
  bcd_buffer[3] = (uint8_t)(value / 1000);
  value -= (uint16_t)bcd_buffer[3] * 1000;

  bcd_buffer[2] = (uint8_t)(value / 100);
  value -= (uint16_t)bcd_buffer[2] * 100;

  bcd_buffer[1] = (uint8_t)(value / 10);
  value -= (uint16_t)bcd_buffer[1] * 10;

  bcd_buffer[0] = (uint8_t)(value);
}
