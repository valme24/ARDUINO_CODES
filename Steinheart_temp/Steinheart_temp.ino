#define RTD_NOMINAL 10000      // Thermistor nominal resistance (10k)
#define TEMPERATURE_NOMINAL 25 // Temp for nominal resistance (almost always 25 C)
#define BCOEFFICIENT 3455      // The beta coefficient of the thermistor (check datasheet)
#define SERIES_RESISTOR 10000  // Value of your fixed resistor (10k)
#define THERMISTOR_PIN A0      // Analog pin connected to voltage divider

void setup() {
  Serial.begin(9600);
}

void loop() {
  float adcReading;
  adcReading = analogRead(THERMISTOR_PIN);

  // Convert the ADC reading to resistance
  float resistance = ((1023 / adcReading) - 1);
  resistance = SERIES_RESISTOR / resistance;

  // Steinhart-Hart Equation to convert resistance to temperature
  float steinhart;
  steinhart = resistance / RTD_NOMINAL;     // (R/Ro)
  steinhart = log(steinhart);               // ln(R/Ro)
  steinhart /= BCOEFFICIENT;                // 1/B * ln(R/Ro)
  steinhart += 1.0 / (TEMPERATURE_NOMINAL + 273.15); // + (1/To)
  steinhart = 1.0 / steinhart;              // Invert
  steinhart -= 273.15;                      // Convert to Celsius

  Serial.print("Temperature: ");
  Serial.print(steinhart-6);
  Serial.println(" *C");
   
  delay(100);
}
