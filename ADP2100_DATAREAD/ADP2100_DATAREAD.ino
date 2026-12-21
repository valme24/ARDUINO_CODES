#include <Wire.h>
#define SENSOR_ADDR 0x25

float pressure_offset = 0;

//  Sampling control
unsigned long lastSampleTime = 0;
const unsigned long sampleInterval = 1000; // 100 ms = 10 Hz

void setup() {
  Wire.begin();
  Wire.setClock(90000);
  Serial.begin(115200);

  delay(50); // sensor power-up

  // Start continuous measurement
  Wire.beginTransmission(SENSOR_ADDR);
  Wire.write(0x36);
  Wire.write(0x1E);
  Wire.endTransmission();

  delay(10);

  // Calibrate offset at startup
  calibrateOffset();
  delay(10000);
}

void loop() {
  unsigned long currentTime = millis();

  // ⏱️ Check if it's time to sample
  if (currentTime - lastSampleTime >= sampleInterval) {
    lastSampleTime = currentTime;

    Wire.requestFrom(SENSOR_ADDR, 6);

    if (Wire.available() == 6) {
      //Serial.println("raw pressure");

      int16_t pressure_raw = (Wire.read() << 8) | Wire.read();
    //  Serial.println(pressure_raw);
      Wire.read(); // skip CRC

      int16_t temp_raw = (Wire.read() << 8) | Wire.read();
      Wire.read(); // skip CRC

      float pressure = (pressure_raw / 60.0) - pressure_offset;
      float temperature = temp_raw / 200.0;
      Serial.print(millis());   // time in ms (or use RTC for real time)
      Serial.print(",");  
     // Serial.print("Pressure (Pa): ");
      Serial.println(pressure);

     // Serial.print(" | Temp (C): ");
      //Serial.println(temperature);
    }
  }
}

// 🔧 Offset calibration function
void calibrateOffset() {
  long sum = 0;
  int samples = 50;

  Serial.println("Calibrating... Keep sensor at zero pressure");

  for (int i = 0; i < samples; i++) {
    Wire.requestFrom(SENSOR_ADDR, 6);

    if (Wire.available() == 6) {
      int16_t pressure_raw = (Wire.read() << 8) | Wire.read();
      Wire.read(); // skip CRC

      // skip temperature completely
      Wire.read(); Wire.read(); Wire.read();

      sum += pressure_raw;
    }

    delay(20); // OK here (only runs once during calibration)
  }

  // Calculate average offset
  pressure_offset = (sum / (float)samples) / 60.0;


  Serial.print("Offset calculated: ");
  Serial.println(pressure_offset);

  Serial.println("Calibration done ✅");
}