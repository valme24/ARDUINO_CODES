// ================= LCD =================
#define LCD Serial1

// ================= SPEED SCREEN BUTTONS =================
#define SPEED_UP_PIN     10
#define SPEED_DOWN_PIN   11
#define CONFIRM_PIN      41

// ================= MANUAL BUTTONS =================
#define BTN_UP_PIN       39
#define BTN_DOWN_PIN     37
#define BTN_SAVE_PIN     35

// ================= PEDAL =================
#define PEDAL_PIN        34

// ================= Z AXIS =================
#define Z_STEP_PIN 48
#define Z_DIR_PIN  46
#define Z_MAX_PIN  3
#define Z_MIN_PIN  2
#define Z_DIR_REVERSED false

// ================= X AXIS =================
#define X_STEP_PIN 6
#define X_DIR_PIN  7

// ================= SPEED RANGE =================
#define Z_MIN_FREQ  500
#define Z_MAX_FREQ  8000

// ================= VARIABLES =================
int speedValue = 10;

long currentSteps = 0;        // 0 = HOME
long savedLimitSteps = 0;

bool autoMode = false;
bool limitActionDone = false;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 180;

// ===================================================
// ================= SETUP ===========================
// ===================================================
void setup() {

  pinMode(Z_STEP_PIN, OUTPUT);
  pinMode(Z_DIR_PIN, OUTPUT);
  pinMode(X_STEP_PIN, OUTPUT);
  pinMode(X_DIR_PIN, OUTPUT);

  pinMode(Z_MAX_PIN, INPUT_PULLUP);
  pinMode(Z_MIN_PIN, INPUT_PULLUP);

  pinMode(SPEED_UP_PIN, INPUT_PULLUP);
  pinMode(SPEED_DOWN_PIN, INPUT_PULLUP);
  pinMode(CONFIRM_PIN, INPUT_PULLUP);

  pinMode(BTN_UP_PIN, INPUT_PULLUP);
  pinMode(BTN_DOWN_PIN, INPUT_PULLUP);
  pinMode(BTN_SAVE_PIN, INPUT_PULLUP);

  pinMode(PEDAL_PIN, INPUT_PULLUP);
  Serial2.begin(9600);
  LCD.begin(9600);
  delay(500);
  clearLCD();
  displaySpeed(speedValue);

  homeZAxis();
}

// ===================================================
// ================= MAIN LOOP =======================
// ===================================================
void loop() {

  handleSpeedButtons();

  if (!autoMode) {
    handleManualControl();
  } else {
    handleAutoCycle();
  }
}

// ===================================================
// ================= SPEED CONTROL ===================
// ===================================================
void handleSpeedButtons() {

  if (digitalRead(SPEED_UP_PIN) == LOW &&
      millis() - lastDebounceTime > debounceDelay) {

    if (speedValue < 100) speedValue++;
    displaySpeed(speedValue);
    lastDebounceTime = millis();
  }

  if (digitalRead(SPEED_DOWN_PIN) == LOW &&
      millis() - lastDebounceTime > debounceDelay) {

    if (speedValue > 1) speedValue--;
    displaySpeed(speedValue);
    lastDebounceTime = millis();
  }

  if (digitalRead(CONFIRM_PIN) == LOW &&
      millis() - lastDebounceTime > debounceDelay) {

    showConfirmed(speedValue);
    lastDebounceTime = millis();
  }
}

// ===================================================
// ================= MANUAL MODE =====================
// ===================================================
void handleManualControl() {

  bool up   = (digitalRead(BTN_UP_PIN) == LOW);
  bool down = (digitalRead(BTN_DOWN_PIN) == LOW);
  bool save = (digitalRead(BTN_SAVE_PIN) == LOW);

  if (up && currentSteps > 0) {
    stepUp();
  }

  if (down) {
    stepDown();
  }

  if (save) {
    savedLimitSteps = currentSteps;
    autoMode = true;
    limitActionDone = false;
  }
}

// ===================================================
// ================= AUTO MODE =======================
// ===================================================
void handleAutoCycle() {

  bool pedalPressed = (digitalRead(PEDAL_PIN) == LOW);

  // 🔥 Move UP (toward home)
  if (pedalPressed) {
    if (currentSteps > 0) {
      stepUp();
    }
  }

  // 🔥 Move DOWN (toward saved position)
  else {
    if (currentSteps < savedLimitSteps) {
      stepDown();
    }
  }

  // 🔥 Trigger X exactly at saved position
  if (currentSteps == savedLimitSteps && !limitActionDone) {
    moveXSequenceOnce();
    limitActionDone = true;
  }

  if (currentSteps < savedLimitSteps - 5) {
    limitActionDone = false;
  }
}

// ===================================================
// ================= STEP FUNCTIONS ==================
// ===================================================
int getStepDelay() {
  int freq = map(speedValue, 1, 100, Z_MIN_FREQ, Z_MAX_FREQ);
  return 1000000L / freq / 2;   // microseconds
}

void stepUp() {

  if (currentSteps <= 0) return;   // HARD HOME LIMIT

  digitalWrite(Z_DIR_PIN, Z_DIR_REVERSED ? LOW : HIGH);

  int delayMicros = getStepDelay();

  digitalWrite(Z_STEP_PIN, HIGH);
  delayMicroseconds(delayMicros);
  digitalWrite(Z_STEP_PIN, LOW);
  delayMicroseconds(delayMicros);

  currentSteps--;
}

void stepDown() {

  if (autoMode && currentSteps >= savedLimitSteps) return;  // HARD LOCK

  digitalWrite(Z_DIR_PIN, Z_DIR_REVERSED ? HIGH : LOW);

  int delayMicros = getStepDelay();

  digitalWrite(Z_STEP_PIN, HIGH);
  delayMicroseconds(delayMicros);
  digitalWrite(Z_STEP_PIN, LOW);
  delayMicroseconds(delayMicros);

  currentSteps++;
}

// ===================================================
// ================= HOME FUNCTION ===================
// ===================================================
void homeZAxis() {

  digitalWrite(Z_DIR_PIN, Z_DIR_REVERSED ? LOW : HIGH);

  while (digitalRead(Z_MAX_PIN) == HIGH) {

    digitalWrite(Z_STEP_PIN, HIGH);
    delayMicroseconds(800);
    digitalWrite(Z_STEP_PIN, LOW);
    delayMicroseconds(800);
  }

  currentSteps = 0;
}

// ===================================================
// ================= X SEQUENCE ======================
// ===================================================
void moveXSequenceOnce() {

  digitalWrite(X_DIR_PIN, LOW);

  delay(1000);

  tone(X_STEP_PIN, 600);
  delay(1200);
  noTone(X_STEP_PIN);
}

// ===================================================
// ================= LCD =============================
// ===================================================
void displaySpeed(int value) {
  clearLCD();
  LCD.print("SPEED = ");
  LCD.print(value);
  LCD.print("%");
}

void showConfirmed(int value) {
  clearLCD();
  LCD.print("CONFIRMED");
  LCD.write(13);
  LCD.print("SPEED=");
  LCD.print(value);
  LCD.print("%");
  delay(800);
  displaySpeed(value);


}


void clearLCD() {
  LCD.write(12);
  delay(10);
}
