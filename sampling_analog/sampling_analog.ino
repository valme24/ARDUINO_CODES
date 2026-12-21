const int analogPin = 21;
const unsigned long sampleIntervalMicros = 1000; // 1 kHz sampling
unsigned long lastSampleTime = 0;

void setup() {
  Serial.begin(115200);
}

void loop() {
  unsigned long currentMicros = micros();
  if (currentMicros - lastSampleTime >= sampleIntervalMicros) {
    lastSampleTime = currentMicros;
    int analogValue = analogRead(analogPin);
    Serial.println(analogValue);
   
}
