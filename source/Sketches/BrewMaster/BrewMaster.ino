#include <OneWire.h>
#include <DallasTemperature.h>

volatile int pulseCount;    // To hold the count of pulses from the flow sensor
int relayPin = 9;           // Relay control connected to digital pin 9

// OneWire bus connections for temperature sensors
#define ONE_WIRE_BUS1 4  // Data wire for temperature sensor 1
#define ONE_WIRE_BUS2 5  // Data wire for temperature sensor 2

OneWire oneWire1(ONE_WIRE_BUS1);
OneWire oneWire2(ONE_WIRE_BUS2);

DallasTemperature sensors1(&oneWire1);  // Temperature sensor 1
DallasTemperature sensors2(&oneWire2);  // Temperature sensor 2

void setup() {
  pinMode(relayPin, OUTPUT);        // Set the relay pin as output
  digitalWrite(relayPin, HIGH);     // Start with the pump turned OFF (assuming active HIGH for OFF)
  pinMode(2, INPUT);                // Set pin for flow sensor input
  attachInterrupt(digitalPinToInterrupt(2), pulseCounter, RISING);  // Set up the interrupt
  Serial.begin(9600);               // Start serial communication at 9600 baud

  // Start up the temperature sensor libraries
  sensors1.begin();
  sensors2.begin();

  Serial.println("Serial Command Menu:");
  Serial.println("1: Turn Pump OFF");
  Serial.println("2: Turn Pump ON");
  Serial.println("3: Read Flow Rate for 10 seconds");
  Serial.println("4: Read Temperature Sensor 1");
  Serial.println("5: Read Temperature Sensor 2");
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();
    flushSerial();  // Flush remaining characters like newline or carriage return

    switch (command) {
      case '1':
        digitalWrite(relayPin, HIGH); // Turn off the pump (active HIGH for OFF)
        Serial.println("Pump turned OFF");
        break;
      case '2':
        digitalWrite(relayPin, LOW); // Turn on the pump (active LOW for ON)
        Serial.println("Pump turned ON");
        break;
      case '3':
        readFlowRate(); // Read flow rate for 10 seconds
        break;
      case '4':
        readTemperatureSensor(1);
        break;
      case '5':
        readTemperatureSensor(2);
        break;
      default:
        Serial.println("-----------");
        Serial.println("1: Turn Pump OFF");
        Serial.println("2: Turn Pump ON");
        Serial.println("3: Read Flow Rate for 10 seconds");
        Serial.println("4: Read Temperature Sensor 1");
        Serial.println("5: Read Temperature Sensor 2");
        break;
    }
  }
}

void pulseCounter() {
  pulseCount++; // Increment the pulse counter whenever a pulse is detected
}

void readFlowRate() {
  Serial.println("Reading flow rate...");
  for (int i = 0; i < 10; i++) {   // Loop to read flow rate for 10 seconds
    pulseCount = 0;                // Reset the pulse counter
    sei();                         // Enable interrupts
    delay(1000);                   // Wait for 1 second
    cli();                         // Disable interrupts

    float flowRate = pulseCount / 11.0; // Calculate flow rate from pulse count

    Serial.print("Second ");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.print(flowRate, 2); // Print flow rate with two decimal places
    Serial.println(" L/min");
  }
  // Re-enable interrupts at the end
  sei();
}

void readTemperatureSensor(int sensorIndex) {
  DallasTemperature *selectedSensor = nullptr;

  if (sensorIndex == 1) {
    selectedSensor = &sensors1;
  } else if (sensorIndex == 2) {
    selectedSensor = &sensors2;
  } else {
    Serial.println("Error: Invalid temperature sensor index");
    return;
  }

  selectedSensor->requestTemperatures();
  float temperatureC = selectedSensor->getTempCByIndex(0);

  if (temperatureC != DEVICE_DISCONNECTED_C) {
    Serial.print("Temperature for sensor ");
    Serial.print(sensorIndex);
    Serial.print(" is: ");
    Serial.println(temperatureC);
  } else {
    Serial.print("Error: Could not read temperature data from sensor ");
    Serial.println(sensorIndex);
  }
}

void flushSerial() {
  while (Serial.available() > 0) {
    Serial.read(); // Read and discard any remaining characters
  }
}
