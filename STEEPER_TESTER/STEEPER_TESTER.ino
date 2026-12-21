
#define STEP_PIN 2
#define DIR_PIN  5

#define CW_BUTTON  7
#define CCW_BUTTON 8


// ================= MOTOR SETTINGS =================

// Higher delay = slower motor
const unsigned int START_DELAY = 800;  // Starting speed
const unsigned int MIN_DELAY   = 100;   // Maximum speed

// Acceleration increment
const unsigned int ACCEL_STEP = 2;

// Time between acceleration updates (microseconds)
const unsigned int ACCEL_INTERVAL = 1000;

// STEP pulse width
const unsigned int PULSE_WIDTH = 10;

// ===================================================

unsigned int currentDelay = START_DELAY;

unsigned long lastAccelTime = 0;

bool motorRunning = false;

void setup() {

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);

  pinMode(CW_BUTTON, INPUT_PULLUP);
  pinMode(CCW_BUTTON, INPUT_PULLUP);

  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, LOW);
}

void loop() {

  bool cwPressed  = (digitalRead(CW_BUTTON) == LOW);
  bool ccwPressed = (digitalRead(CCW_BUTTON) == LOW);

  int direction = 0;

  if (cwPressed && !ccwPressed) {
    direction = 1;
  }
  else if (ccwPressed && !cwPressed) {
    direction = -1;
  }

  // ================= MOTOR RUN =================

  if (direction != 0) {

    digitalWrite(DIR_PIN, (direction == 1) ? HIGH : LOW);

    delayMicroseconds(10);

    motorRunning = true;

    accelerate();

    generateStep();
  }

  // ================= MOTOR STOP =================

  else {

    if (motorRunning) {
      decelerate();

      generateStep();

      if (currentDelay >= START_DELAY) {
        motorRunning = false;
      }
    }

    else {
      digitalWrite(STEP_PIN, LOW);
    }
  }
}

// ================= ACCELERATION =================

void accelerate() {

  unsigned long now = micros();

  if (now - lastAccelTime >= ACCEL_INTERVAL) {

    lastAccelTime = now;

    if (currentDelay > MIN_DELAY + ACCEL_STEP) {
      currentDelay -= ACCEL_STEP;
    }
    else {
      currentDelay = MIN_DELAY;
    }
  }
}

// ================= DECELERATION =================

void decelerate() {

  unsigned long now = micros();

  if (now - lastAccelTime >= ACCEL_INTERVAL) {

    lastAccelTime = now;

    if (currentDelay < START_DELAY - ACCEL_STEP) {
      currentDelay += ACCEL_STEP;
    }
    else {
      currentDelay = START_DELAY;
    }
  }
}

// ================= STEP GENERATION =================

void generateStep() {

  digitalWrite(STEP_PIN, HIGH);
  delayMicroseconds(PULSE_WIDTH);

  digitalWrite(STEP_PIN, LOW);

  delayMicroseconds(currentDelay - PULSE_WIDTH);
}
