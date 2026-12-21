
/*
  Arduino Nano (ATmega328P, 16 MHz)
  Two square-wave outputs:
  OUT1 = D9  (Timer1 / OC1A)
  OUT2 = D11 (Timer2 / OC2A)

  Commands in Serial Monitor:
  F1 100000  -> Output 1 = 100 kHz
  F2 50000   -> Output 2 = 50 kHz
  F1 0       -> Output 1 OFF
  F2 0       -> Output 2 OFF
*/

#include <Arduino.h>
#include <avr/interrupt.h>

const byte OUT1 = 9;
const byte OUT2 = 11;

void setFrequency1(unsigned long freq) {
  pinMode(OUT1, OUTPUT);

  uint8_t oldSREG = SREG;
  cli();

  // Disconnect output compare and stop Timer1
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  digitalWrite(OUT1, LOW);

  if (freq == 0) {
    SREG = oldSREG;
    return;
  }

  // Find a prescaler that fits the 16-bit timer
  const uint16_t prescalers[] = {1, 8, 64, 256, 1024};
  const uint8_t clockBits[] = {
    _BV(CS10),
    _BV(CS11),
    _BV(CS11) | _BV(CS10),
    _BV(CS12),
    _BV(CS12) | _BV(CS10)
  };

  for (byte i = 0; i < 5; i++) {
    unsigned long counts =
      F_CPU / (2UL * prescalers[i] * freq);

    if (counts >= 1 && counts <= 65536UL) {
      OCR1A = counts - 1;
      TCCR1A = _BV(COM1A0); // Toggle D9 on compare match
      TCCR1B = _BV(WGM12) | clockBits[i]; // CTC mode
      break;
    }
  }

  SREG = oldSREG;
}

void setFrequency2(unsigned long freq) {
  pinMode(OUT2, OUTPUT);

  uint8_t oldSREG = SREG;
  cli();

  // Stop Timer2 and disconnect output
  TCCR2A = 0;
  TCCR2B = 0;
  TCNT2 = 0;
  digitalWrite(OUT2, LOW);

  if (freq == 0) {
    SREG = oldSREG;
    return;
  }

  // Timer2 is 8-bit; choose a suitable prescaler
  const uint16_t prescalers[] = {1, 8, 32, 64, 128, 256, 1024};
  const uint8_t clockBits[] = {
    _BV(CS20),
    _BV(CS21),
    _BV(CS21) | _BV(CS20),
    _BV(CS22),
    _BV(CS22) | _BV(CS20),
    _BV(CS22) | _BV(CS21),
    _BV(CS22) | _BV(CS21) | _BV(CS20)
  };

  for (byte i = 0; i < 7; i++) {
    unsigned long counts =
      F_CPU / (2UL * prescalers[i] * freq);

    if (counts >= 1 && counts <= 256UL) {
      OCR2A = counts - 1;
      TCCR2A = _BV(WGM21) | _BV(COM2A0); // CTC, toggle D11
      TCCR2B = clockBits[i];
      break;
    }
  }

  SREG = oldSREG;
}

void setup() {
  Serial.begin(115200);

  pinMode(OUT1, OUTPUT);
  pinMode(OUT2, OUTPUT);

  setFrequency1(1000);
  setFrequency2(1000);

  Serial.println(F("Dual Frequency Generator"));
  Serial.println(F("Commands: F1 <Hz> or F2 <Hz>"));
  Serial.println(F("Example: F1 100000"));
  Serial.println(F("Range: F1 approximately 1-100000 Hz"));
  Serial.println(F("F2 approximately 31-100000 Hz"));
  Serial.println(F("Use 0 to switch an output OFF."));
}

void loop() {
  if (Serial.available()) {
    char line[32];
    size_t n = Serial.readBytesUntil('\n', line, sizeof(line) - 1);
    line[n] = '\0';

    char *end;
    unsigned long freq;

    if (line[0] == 'F' && (line[1] == '1' || line[1] == '2')) {
      byte channel = line[1] - '0';

      char *p = line + 2;
      while (*p == ' ' || *p == '\t') p++;

      if (*p == '\0' || *p == '-') {
        Serial.println(F("Invalid frequency"));
        return;
      }

      freq = strtoul(p, &end, 10);

      while (*end == ' ' || *end == '\t' || *end == '\r') end++;

      if (end == p || *end != '\0' || freq > 100000UL) {
        Serial.println(F("Invalid frequency: use 0-100000"));
        return;
      }

      if (channel == 1) {
        setFrequency1(freq);
      } else {
        setFrequency2(freq);
      }

      Serial.print(F("Output "));
      Serial.print(channel);
      Serial.print(F(": "));
      Serial.print(freq);
      Serial.println(F(" Hz"));
    } else {
      Serial.println(F("Use F1 100000 or F2 50000"));
    }
  }
}
