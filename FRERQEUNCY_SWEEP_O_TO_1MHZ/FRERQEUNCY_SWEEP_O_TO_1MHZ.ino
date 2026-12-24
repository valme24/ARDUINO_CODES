
/*
  Arduino Nano - ATmega328P - 16 MHz

  Frequency Sweep Generator
  Output: D9 (OC1A)
  Start: 0 Hz
  Stop: 1 MHz
  Sweep duration: 1 second
  Waveform: Square wave (~50% duty cycle)

  Serial commands:
  S = Start/restart sweep
*/

#include <Arduino.h>
#include <avr/interrupt.h>

#define OUTPUT_PIN 9

#define START_FREQ 0UL
#define MAX_FREQ   1000000UL

#define SWEEP_TIME_US 1000000UL
#define UPDATE_TIME_US 1000UL

uint32_t sweepStart;
uint32_t lastUpdate;

bool sweepActive = false;

// Stop output and hold D9 LOW
void outputOff() {
  uint8_t oldSREG = SREG;
  cli();

  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;

  PORTB &= ~_BV(PORTB1);

  SREG = oldSREG;
}

// Generate frequency using Timer1 hardware
void setFrequency(uint32_t freq) {

  if (freq == 0) {
    outputOff();
    return;
  }

  // Timer1 toggle frequency:
  // Fout = F_CPU / (2 * (OCR1A + 1))

  uint32_t counts = F_CPU / (2UL * freq);

  if (counts < 1) counts = 1;
  if (counts > 65536UL) counts = 65536UL;

  uint8_t oldSREG = SREG;
  cli();

  // Stop Timer1
  TCCR1A = 0;
  TCCR1B = 0;

  // Reset counter and output state
  TCNT1 = 0;
  PORTB &= ~_BV(PORTB1);

  // Set compare value
  OCR1A = (uint16_t)(counts - 1);

  // CTC mode, toggle OC1A (D9)
  TCCR1A = _BV(COM1A0);
  TCCR1B = _BV(WGM12) | _BV(CS10);

  SREG = oldSREG;
}

// Start/restart sweep
void startSweep() {

  outputOff();

  sweepStart = micros();
  lastUpdate = 0;

  sweepActive = true;

  Serial.println(F("Sweep started: 0 Hz -> 1 MHz"));
}

void setup() {

  Serial.begin(115200);

  pinMode(OUTPUT_PIN, OUTPUT);

  outputOff();

  Serial.println(F("Arduino Nano Frequency Sweep"));
  Serial.println(F("Output: D9"));
  Serial.println(F("Range: 0 Hz - 1 MHz"));
  Serial.println(F("Duration: 1 second"));
  Serial.println(F("Command S = Restart sweep"));

  startSweep();
}

void loop() {

  // Serial command
  if (Serial.available()) {

    char command = Serial.read();

    if (command == 'S' || command == 's') {
      startSweep();
    }
  }

  if (!sweepActive) return;

  uint32_t elapsed = micros() - sweepStart;

  // Finish sweep at exactly 1 second
  if (elapsed >= SWEEP_TIME_US) {

    setFrequency(MAX_FREQ);

    sweepActive = false;

    Serial.println(F("Sweep complete: 1 MHz"));
    return;
  }

  // Update frequency every 1 ms
  if ((uint32_t)(elapsed - lastUpdate) >= UPDATE_TIME_US) {

    lastUpdate = elapsed;

    // Linear frequency sweep:
    // 1 Hz increase per microsecond
    uint32_t frequency =
        (uint32_t)(((uint64_t)MAX_FREQ * elapsed)
                   / SWEEP_TIME_US);

    setFrequency(frequency);
  }
}
