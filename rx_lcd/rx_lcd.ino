#include <SoftwareSerial.h>

SoftwareSerial LCD(10, 11);  // RX, TX (we only use TX=10)

unsigned long lastUpdate = 0;

void setup() {
  LCD.begin(9600);
  delay(500);

  clearLCD();
  LCD.print("SYSTEM READY");
  delay(1000);
}

void loop() {

  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    displayTime(millis() / 1000);
  }
}

void displayTime(unsigned long seconds) {

  clearLCD();

  LCD.print("RUN TIME");
  LCD.write(13);   // second line

  // Fixed width formatting (no leftover digits)
  if (seconds < 100) LCD.print(" ");
  if (seconds < 10)  LCD.print(" ");

  LCD.print(seconds);
  LCD.print(" sec");
}

void clearLCD() {
  LCD.write(12);   // clear command
  delay(5);
}