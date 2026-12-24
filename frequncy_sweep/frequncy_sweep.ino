/*
 * High Frequency Generator with Output Select + Serial Log
 * Board   : Arduino Nano (ATmega328P @16MHz)
 * Frequency: ~1 kHz – ~515 kHz
 * Outputs : D9 (OC1A) OR D10 (OC1B)
 * Control : Potentiometer on A0
 * Button  : D2 (toggle output)
 * Serial  : 115200 baud
 */

#define F_CPU 16000000UL
#define BAUD 115200
#define UBRR_VALUE ((F_CPU / (8UL * BAUD)) - 1)

#include <avr/io.h>
#include <util/delay.h>

// ---------------- Pin definitions ----------------
#define BUTTON_PIN PD2   // Arduino D2

// 0 = D9 (OC1A), 1 = D10 (OC1B)
volatile uint8_t output_select = 0;

// =================================================
// UART
// =================================================
void uart_init(void)
{
    UCSR0A = (1 << U2X0);               // double speed
    UBRR0H = (uint8_t)(UBRR_VALUE >> 8);
    UBRR0L = (uint8_t)(UBRR_VALUE);

    UCSR0B = (1 << TXEN0);              // TX enable
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00); // 8N1
}

void uart_tx(char c)
{
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = c;
}

void uart_print(const char *s)
{
    while (*s)
        uart_tx(*s++);
}

// Print unsigned long number
void uart_print_ul(uint32_t val)
{
    char buf[11];
    uint8_t i = 10;
    buf[i--] = '\0';

    if (val == 0)
    {
        uart_tx('0');
        return;
    }

    while (val && i < 255)
    {
        buf[i--] = (val % 10) + '0';
        val /= 10;
    }

    uart_print(&buf[i + 1]);
}

// =================================================
// TIMER1
// =================================================
void timer1_init(void)
{
    DDRB |= (1 << PB1) | (1 << PB2); // D9 & D10 outputs

    TCCR1A = 0;
    TCCR1B = (1 << WGM12) | (1 << CS10); // CTC, prescaler = 1

    OCR1A = 1000; // initial value

    // Start with D9
    TCCR1A |= (1 << COM1A0);
}

void select_output(uint8_t sel)
{
    if (sel == 0)
    {
        TCCR1A |=  (1 << COM1A0);
        TCCR1A &= ~(1 << COM1B0);
    }
    else
    {
        TCCR1A |=  (1 << COM1B0);
        TCCR1A &= ~(1 << COM1A0);
    }
}

// =================================================
// ADC
// =================================================
void adc_init(void)
{
    ADMUX  = (1 << REFS0); // AVcc, ADC0
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1);
}

uint16_t read_adc(void)
{
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}

uint16_t map_pot_to_ocr(uint16_t pot)
{
    uint16_t ocr_min = 14;     // ~515 kHz
    uint16_t ocr_max = 7999;   // ~1 kHz

    return ocr_max - ((uint32_t)pot * (ocr_max - ocr_min)) / 1023;
}

// =================================================
// BUTTON
// =================================================
void button_init(void)
{
    DDRD  &= ~(1 << BUTTON_PIN);
    PORTD |=  (1 << BUTTON_PIN); // pull-up
}

// =================================================
// MAIN
// =================================================
int main(void)
{
    uart_init();
    adc_init();
    timer1_init();
    button_init();

    uint8_t last_button = 1;

    uart_print("HF Generator Ready\r\n");
    uart_print("Active output: D9 (OC1A)\r\n");

    while (1)
    {
        uint16_t ocr = map_pot_to_ocr(read_adc());
        OCR1A = ocr;

        uint8_t button = (PIND & (1 << BUTTON_PIN));

        // Button pressed (HIGH → LOW)
        if (last_button && !button)
        {
            output_select ^= 1;
            select_output(output_select);

            // Calculate frequency
            uint32_t freq = F_CPU / (2UL * (ocr + 1));

            if (output_select == 0)
                uart_print("Output: D9 (OC1A), ");
            else
                uart_print("Output: D10 (OC1B), ");

            uart_print("Frequency: ");
            uart_print_ul(freq);
            uart_print(" Hz\r\n");

            _delay_ms(200); // debounce
        }

        last_button = button;
    }
}
