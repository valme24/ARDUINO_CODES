
void setup() {
  Serial.begin(9600);
  pinMode(9, OUTPUT);
}

int duty = 128; // 50% (0–255)

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();  

    int value = input.toInt();

    if (value >= 0 && value <= 255) {
      duty = value;
      analogWrite(9, duty);

      Serial.print("Duty (0-255): ");
      Serial.println(duty);
    } else {
      Serial.println("Enter value 0–255");
    }
  }
}