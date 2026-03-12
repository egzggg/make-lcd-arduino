#define F_CPU 16000000UL
#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>

#define TICK 15624
#define MAX_VALUE 9999
#define MIN_VALUE 0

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

void InitPorts(void);
void send_data(uint8_t data, uint8_t ind);

void Bin2Dec(uint16_t data);
void InitTimer1(void);
void StartTimer1(void);
void StopTimer1(void);

void DisplayData(uint16_t data);
volatile uint16_t cnt = 0;
volatile uint8_t switch_state = 0;
volatile uint8_t bcd_buffer[] = {0, 0, 0, 0};
int main(void)
{
    InitPorts();
    InitTimer1();
    EIMSK |= (1 << INT0);  // разрешить прерыва-
    EICRA |= (1 << ISC01); // Запуск по заднему
    sei();                 // Разрешение прерываний
    PORTB &= ~(1 << PB0);  // OE = low (active)
    //DisplayData(0);
    while (1)
    {
    }
}
//--------------------------------------------

ISR(TIMER1_COMPA_vect)
{
    DisplayData(cnt);
    if (cnt < MAX_VALUE)
    {
        cnt++;
    }
    else
    {
        cnt = MIN_VALUE;
    }
}

ISR(INT0_vect)
{
    if (switch_state == 0)
    {
        switch_state = 1;
        StartTimer1();
    }
    else
    {
        StopTimer1();
        DisplayData(cnt);
        switch_state = 0;
        cnt = 0;
    }
}
//--------------------------------------------
void InitPorts(void)
{
    DDRB = (1 << PB0 | 1 << PB1 | 1 << PB3 | 1 << PB5);
    DDRD &= ~(1 << PD2);
    PORTD |= (1 << PD2);
}

void InitTimer1(void)
{
    TCCR1A = 0;
    TCCR1B = (1 << CS11 | 1 << CS10 | 1 << WGM12);
    TCNT1 = 0;
    OCR1A = TICK;
}

void StartTimer1(void)
{
    TCNT1 = 0;
    TIMSK1 |= (1 << OCIE1A);
}

void StopTimer1(void)
{
    TIMSK1 &= ~(1 << OCIE1A);
}

void Bin2Dec(uint16_t data)
{
    bcd_buffer[3] = (uint8_t)(data / 1000);
    data = data % 1000;
    bcd_buffer[2] = (uint8_t)(data / 100);
    data = data % 100;
    bcd_buffer[1] = (uint8_t)(data / 10);
    data = data % 10;
    bcd_buffer[0] = (uint8_t)(data);
}

void SendData(uint8_t data)
{
    for (uint8_t i = 0; i < 8; i++)
    {
        PORTB &= ~(1 << PB5); // CLK low
        if (0x80 & (data << i))
        {
            PORTB |= 1 << PB3; // DAT high
        }
        else
        {
            PORTB &= ~(1 << PB3); // DAT low
        }
        PORTB |= (1 << PB5); // CLK high
    }
}

void DisplayData(uint16_t data)
{
    Bin2Dec(data);
    PORTB &= ~(1 << PB1); // clk_out = 0
    SendData(segments[bcd_buffer[0]]);
    SendData(segments[bcd_buffer[1]]);
    SendData(segments[bcd_buffer[2]]);
    SendData(segments[bcd_buffer[3]]);
    PORTB |= (1 << PB1); // clk_out = 1
}
