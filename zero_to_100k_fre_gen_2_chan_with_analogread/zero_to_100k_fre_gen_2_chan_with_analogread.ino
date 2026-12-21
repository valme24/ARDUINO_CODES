
#include <Arduino.h>
#include <avr/interrupt.h>
#include <stdlib.h>

const byte OUT1 = 9;       // Timer1 OC1A
const byte OUT2 = 11;      // Timer2 OC2A
const byte ADC_PIN = A3;

// Heater settings
unsigned long freq1 = 1000;
uint8_t duty1 = 50;

// Second frequency output
unsigned long freq2 = 1000;

// Timer1 information
uint16_t timer1Prescaler = 1;
bool timer1PwmActive = false;

// ADC
unsigned int adcValue = 0;
const unsigned long sampleIntervalMs = 50;
unsigned long lastSampleTime = 0;


// ======================================
// TIMER1 - HEATER PWM
// ======================================

void setFrequency1(unsigned long freq, uint8_t duty) {

  pinMode(OUT1, OUTPUT);

  uint8_t oldSREG = SREG;
  cli();

  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;

  timer1PwmActive = false;

  digitalWrite(OUT1, LOW);

  if (freq == 0 || duty == 0) {
    SREG = oldSREG;
    return;
  }

  // Constant HIGH for 100% duty
  if (duty >= 100) {
    digitalWrite(OUT1, HIGH);
    SREG = oldSREG;
    return;
  }

  const uint16_t prescalers[] = {
    1, 8, 64, 256, 1024
  };

  const uint8_t clockBits[] = {
    _BV(CS10),
    _BV(CS11),
    _BV(CS11) | _BV(CS10),
    _BV(CS12),
    _BV(CS12) | _BV(CS10)
  };

  bool configured = false;

  for (byte i = 0; i < 5; i++) {

    unsigned long counts =
      F_CPU / (prescalers[i] * freq);

    if (counts >= 2 && counts <= 65536UL) {

      ICR1 = counts - 1;

      OCR1A = ((counts * duty) / 100) - 1;

      timer1Prescaler = prescalers[i];

      TCCR1A = _BV(COM1A1) | _BV(WGM11);

      TCCR1B = _BV(WGM13) |
               _BV(WGM12) |
               clockBits[i];

      timer1PwmActive = true;
      configured = true;

      break;
    }
  }

  if (!configured) {
    digitalWrite(OUT1, LOW);
  }

  SREG = oldSREG;
}


// ======================================
// TIMER2 - SECOND FREQUENCY OUTPUT
// ======================================

void setFrequency2(unsigned long freq) {

  pinMode(OUT2, OUTPUT);

  uint8_t oldSREG = SREG;
  cli();

  TCCR2A = 0;
  TCCR2B = 0;
  TCNT2 = 0;

  digitalWrite(OUT2, LOW);

  if (freq == 0) {
    SREG = oldSREG;
    return;
  }

  const uint16_t prescalers[] = {
    1, 8, 32, 64, 128, 256, 1024
  };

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

      TCCR2A = _BV(WGM21) | _BV(COM2A0);
      TCCR2B = clockBits[i];

      break;
    }
  }

  SREG = oldSREG;
}


// ======================================
// SYNCHRONIZED ADC MEASUREMENT
// ======================================

bool measureAnalog() {

  // If heater is constant ON or OFF,
  // no PWM synchronization is necessary.

  if (!timer1PwmActive) {

    adcValue = analogRead(ADC_PIN);
    return true;
  }

  uint16_t top = ICR1;
  uint16_t compare = OCR1A;

  // Calculate available PWM OFF time.
  unsigned long offCycles =
    (unsigned long)(top - compare) * timer1Prescaler;

  // Require at least 250 us of OFF time.
  // 250 us = F_CPU / 4000 clock cycles.

  if (offCycles < (F_CPU / 4000UL)) {
    return false;
  }

  // Sample near the middle of the OFF period.
  uint16_t samplePoint =
    compare + (top - compare) / 2;

  // Wait for the next PWM cycle.
  while (TCNT1 > 100) {
    // Wait for counter to wrap to BOTTOM
  }

  // Wait for the selected sampling point.
  while (TCNT1 < samplePoint) {
    // PWM continues running
  }

  // ADC conversion during the quiet interval.
  adcValue = analogRead(ADC_PIN);

  return true;
}


// ======================================
// SERIAL COMMANDS
// ======================================

void processSerial() {

  if (!Serial.available()) return;

  char line[32];

  size_t n = Serial.readBytesUntil(
    '\n', line, sizeof(line) - 1
  );

  line[n] = '\0';

  char *end;
  unsigned long value;

  if (line[0] == 'F' &&
      (line[1] == '1' || line[1] == '2')) {

    byte channel = line[1] - '0';

    value = strtoul(line + 2, &end, 10);

    if (end == line + 2 || value > 100000UL) return;

    if (channel == 1) {
      freq1 = value;
      setFrequency1(freq1, duty1);
    }
    else {
      freq2 = value;
      setFrequency2(freq2);
    }
  }

  else if (line[0] == 'D') {

    value = strtoul(line + 1, &end, 10);

    if (end != line + 1 && value <= 100) {
      duty1 = value;
      setFrequency1(freq1, duty1);
    }
  }
}


// ======================================
// SETUP
// ======================================

void setup() {

  Serial.begin(115200);

  pinMode(OUT1, OUTPUT);
  pinMode(OUT2, OUTPUT);
  pinMode(ADC_PIN, INPUT);

  setFrequency1(freq1, duty1);
  setFrequency2(freq2);

  // Initialize ADC before synchronized sampling.
  analogRead(ADC_PIN);
}


// ======================================
// LOOP
// ======================================

void loop() {

  unsigned long now = millis();

  if (now - lastSampleTime >= sampleIntervalMs) {

    lastSampleTime = now;

    if (measureAnalog()) {

      // Serial Plotter compatible output
      Serial.print(adcValue);
      Serial.print('\t');

      Serial.println(
        adcValue * (5.0 / 1023.0), 4
      );
    }
  }

  processSerial();
}
