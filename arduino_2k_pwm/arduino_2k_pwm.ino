// Improved 2 kHz PWM with clean serial control
// Board: Arduino Nano
// Output: D9 (OC1A)

int duty = 50;

void setup() {
  Serial.begin(9600);
  pinMode(9, OUTPUT);

  // Timer1 setup
  TCCR1A = 0;
  TCCR1B = 0;

  // Fast PWM, TOP = ICR1
  TCCR1A |= (1 << WGM11);
  TCCR1B |= (1 << WGM12) | (1 << WGM13);

  // Non-inverting mode
  TCCR1A |= (1 << COM1A1);

  // Prescaler = 8
  TCCR1B |= (1 << CS11);

  // 2 kHz
  ICR1 = 999;

  setDuty(duty);

  Serial.println("Enter duty cycle (0-100):");
}

void loop() {
  if (Serial.available()) {
    String inputStr = Serial.readStringUntil('\n');
    inputStr.trim();

    int input = inputStr.toInt();

    if (input >= 0 && input <= 100) {
      duty = input;
      setDuty(duty);

      Serial.print("Duty set to: ");
      Serial.print(duty);
      Serial.println("%");
    } else {
      Serial.println("Invalid! Enter 0-100");
    }

    Serial.println("Enter duty cycle (0-100):");
  }
}

void setDuty(int percent) {
  if (percent <= 0) {
    OCR1A = 0;
  }
  else if (percent >= 100) {
    OCR1A = ICR1;
  }
  else {
    OCR1A = (ICR1 * percent) / 100;
  }
}