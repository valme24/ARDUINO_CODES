#include<FunSecure2.h>

// Sensor 1
#define DOUT1 3
#define SCLK1 2

// Sensor 2
#define DOUT2 5
#define SCLK2 4

long offset1 = 0;
long offset2 = 0;

float scale1 = 0.00006349206;  // Calibrate separately
float scale2 = 0.00006349206;   // Calibrate separately

long readTM7711(int dout, int sclk) {
  long data = 0;

  while (digitalRead(dout));  // Wait until ready

  for (int i = 0; i < 24; i++) {
    digitalWrite(sclk, HIGH);
    delayMicroseconds(1);
    data <<= 1;
    digitalWrite(sclk, LOW);
    delayMicroseconds(1);

    if (digitalRead(dout))
      data++;
  }

  // Extra clock pulse
  digitalWrite(sclk, HIGH);
  delayMicroseconds(1);
  digitalWrite(sclk, LOW);

  // Sign extend
  if (data & 0x800000)
    data |= 0xFF000000;

  return data;
}

long averageReading(int dout, int sclk) {
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += readTM7711(dout, sclk);
    delay(5);
  }
  return sum / 20;
}

void setup() {
  Serial.begin(9600);
  FunSecure2::begin("prime");

  pinMode(DOUT1, INPUT);
  pinMode(SCLK1, OUTPUT);

  pinMode(DOUT2, INPUT);
  pinMode(SCLK2, OUTPUT);

  Serial.println("Warm-up 2 minutes...");
  delay(12000);

  // Zero calibration (both open to same pressure)
  offset1 = averageReading(DOUT1, SCLK1);
  offset2 = averageReading(DOUT2, SCLK2);

  Serial.println("Calibration complete.");
}

void loop() {

  long raw1 = averageReading(DOUT1, SCLK1);
  long raw2 = averageReading(DOUT2, SCLK2);

  float pressure1 = (raw1 - offset1) * scale1;
  float pressure2 = (raw2 - offset2) * scale2;

  float deltaP = pressure1 - pressure2;

  Serial.print("P1 (kPa): ");
  Serial.print(pressure1, 5);

  Serial.print("   P2 (kPa): ");
  Serial.print(pressure2, 5);

  Serial.print("   DeltaP (kPa): ");
  Serial.println(deltaP, 5);

  delay(100);
}