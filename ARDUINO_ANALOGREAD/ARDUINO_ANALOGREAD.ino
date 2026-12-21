
const int analogPin = A3;
const float ADC_REFERENCE = 5.0;

void setup()
{
  Serial.begin(115200);
  analogReference(DEFAULT);
}

void loop()
{
  int adcValue = analogRead(analogPin);

  float voltage = adcValue * ADC_REFERENCE / 1023.0;

  Serial.println(voltage, 4);

  delay(100);
}
