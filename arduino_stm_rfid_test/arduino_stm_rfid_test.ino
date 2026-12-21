#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN PA4
#define RST_PIN PB0

MFRC522 rfid(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(9600);
  SPI.begin();  // SPI1 (PA5, PA6, PA7)
  
  rfid.PCD_Init();
  Serial.println("Scan RFID Card...");
}

void loop() {
  // Check for new card
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  Serial.print("UID: ");
  
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  rfid.PICC_HaltA();
}