// Include necessary libraries for temperature sensors
#include <OneWire.h>
#include <DallasTemperature.h>

// Define the number of solenoids you want to control
#define NUM_SOLENOIDS 6

// Relay pin definitions for each solenoid
int solenoidPins[NUM_SOLENOIDS][2] = {
  {7, 8},    // Solenoid 1
  {10, 11},  // Solenoid 2
  {12, 13},  // Solenoid 3
  {A0, A1},  // Solenoid 4
  {A2, A3},  // Solenoid 5
  {A4, A5}   // Solenoid 6
};

// Solenoid State Tracking
int solenoidDirections[NUM_SOLENOIDS] = {0}; // Initialize with zero (inactive)

// Flow sensor and relay pins
volatile int pulseCount1 = 0;
volatile int pulseCount2 = 0;
int relayPin = 9; // Pump relay control
int flowSensorPin1 = 2; // Flow sensor 1
int flowSensorPin2 = 3; // Flow sensor 2

#define HEATING_ELEMENT_1_PIN 22
#define HEATING_ELEMENT_2_PIN 23

// OneWire bus connections for temperature sensors
#define ONE_WIRE_BUS1 4 // Data wire for temperature sensor 1
#define ONE_WIRE_BUS2 5 // Data wire for temperature sensor 2

OneWire oneWire1(ONE_WIRE_BUS1);
OneWire oneWire2(ONE_WIRE_BUS2);

DallasTemperature sensors1(&oneWire1); // Temperature sensor 1
DallasTemperature sensors2(&oneWire2); // Temperature sensor 2

float threshold1 = 0.0;
float threshold2 = 0.0;

void setup() {
  // Initialize the solenoid pins as outputs
  for (int i = 0; i < NUM_SOLENOIDS; i++) {
    pinMode(solenoidPins[i][0], OUTPUT);
    pinMode(solenoidPins[i][1], OUTPUT);
    deactivateSolenoid(i); // Start with all solenoids deactivated
  }

  // Initialize relay control and flow sensors
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, HIGH); // Start with the pump OFF
  pinMode(flowSensorPin1, INPUT);
  pinMode(flowSensorPin2, INPUT);
  attachInterrupt(digitalPinToInterrupt(flowSensorPin1), pulseCounter1, RISING); // Flow sensor 1 on interrupt pin
  attachInterrupt(digitalPinToInterrupt(flowSensorPin2), pulseCounter2, RISING); // Flow sensor 2 on interrupt pin

  // Initialize heating element pins as outputs
  pinMode(HEATING_ELEMENT_1_PIN, OUTPUT);
  pinMode(HEATING_ELEMENT_2_PIN, OUTPUT);
  digitalWrite(HEATING_ELEMENT_1_PIN, LOW); // Start with Heating Element 1 OFF
  digitalWrite(HEATING_ELEMENT_2_PIN, LOW); // Start with Heating Element 2 OFF

  // Start serial communication and temperature sensors
  Serial.begin(9600);
  sensors1.begin();
  sensors2.begin();

  Serial.println("Serial Command Menu:");
  Serial.println("SXY: Control solenoids (X = solenoid number, Y = action)");
  Serial.println("1-Direction 1 / 2-Direction 2 / 3-Closed / 4-Calibrate / 0-Deactivate");
  Serial.println("1: Turn Pump OFF");
  Serial.println("2: Turn Pump ON");
  Serial.println("3: Read Flow Rate from Sensor 1 for 10 seconds");
  Serial.println("4: Read Flow Rate from Sensor 2 for 10 seconds");
  Serial.println("5: Read Temperature Sensor 1");
  Serial.println("6: Read Temperature Sensor 2");
  Serial.println("7: Turn Heating Element 1 OFF");
  Serial.println("8: Turn Heating Element 1 ON");
  Serial.println("9: Turn Heating Element 2 OFF");
  Serial.println("A: Turn Heating Element 2 ON");
  Serial.println("B: Set Heating Element 1 Temperature Threshold");
  Serial.println("C: Set Heating Element 2 Temperature Threshold");
}

void loop() {
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n'); // Read command until newline
    processCommand(command);
  }

  // Read temperature sensors and control heating elements
  sensors1.requestTemperatures();
  sensors2.requestTemperatures();
  
  float temperature1 = sensors1.getTempCByIndex(0);
  float temperature2 = sensors2.getTempCByIndex(0);

  if (temperature2 >= threshold1) {
    digitalWrite(HEATING_ELEMENT_1_PIN, LOW); // Turn off Heating Element 1
  } else if (temperature2 < threshold1 - 1.0) {
    // Adding a small hysteresis of 1 degree to avoid frequent switching
    digitalWrite(HEATING_ELEMENT_1_PIN, HIGH); // Turn on Heating Element 1
  }

  if (temperature1 >= threshold2) {
    digitalWrite(HEATING_ELEMENT_2_PIN, LOW); // Turn off Heating Element 2
  } else if (temperature1 < threshold2 - 1.0) {
    // Adding a small hysteresis of 1 degree to avoid frequent switching
    digitalWrite(HEATING_ELEMENT_2_PIN, HIGH); // Turn on Heating Element 2
  }
}

void processCommand(String command) {
  command.trim(); // Remove any leading/trailing whitespace characters

  if (command.startsWith("S")) {
    handleSolenoidCommand(command.substring(1)); // Extract command after "S"
  } else {
    char action = command.charAt(0);
    switch (action) {
      case '1':
        digitalWrite(relayPin, HIGH);
        Serial.println("Pump turned OFF");
        break;
      case '2':
        digitalWrite(relayPin, LOW);
        Serial.println("Pump turned ON");
        break;
      case '3':
        readFlowRate(1);
        break;
      case '4':
        readFlowRate(2);
        break;
      case '5':
        readTemperatureSensor(1);
        break;
      case '6':
        readTemperatureSensor(2);
        break;
      case '7':
        digitalWrite(HEATING_ELEMENT_1_PIN, LOW);
        Serial.println("Heating Element 1 turned OFF");
        break;
      case '8':
        digitalWrite(HEATING_ELEMENT_1_PIN, HIGH);
        Serial.println("Heating Element 1 turned ON");
        break;
      case '9':
        digitalWrite(HEATING_ELEMENT_2_PIN, LOW);
        Serial.println("Heating Element 2 turned OFF");
        break;
      case 'A':
        digitalWrite(HEATING_ELEMENT_2_PIN, HIGH);
        Serial.println("Heating Element 2 turned ON");
        break;
      case 'B':
        setTemperatureThreshold(1);
        break;
      case 'C':
        setTemperatureThreshold(2);
        break;
      default:
        Serial.println("Invalid command.");
        break;
    }
  }
}

void handleSolenoidCommand(String solCommand) {
  if (solCommand.length() < 2) {
    Serial.println("Error: Incomplete solenoid command.");
    return;
  }

  int solenoid = solCommand.charAt(0) - '0';
  int direction = solCommand.charAt(1) - '0';

  if (solenoid < 1 || solenoid > NUM_SOLENOIDS) {
    Serial.println("Error: Invalid solenoid number.");
    return;
  }
  solenoid -= 1;

  switch (direction) {
    case 0:
      deactivateSolenoid(solenoid);
      Serial.print("Deactivated Solenoid ");
      Serial.println(solenoid + 1);
      break;
    case 1:
    case 2:
      activateDirection(solenoid, direction);
      break;
    case 3:
      moveToClosedPosition(solenoid);
      break;
    case 4:
      calibrateSolenoid(solenoid);
      break;
    default:
      Serial.println("Error: Invalid solenoid action.");
      break;
  }
}

void activateDirection(int solenoid, int direction) {
  if (solenoidDirections[solenoid] == direction) {
    Serial.println("Solenoid is already in the requested direction. No action taken.");
    return;
  }
  Serial.print("Activating Solenoid ");
  Serial.print(solenoid + 1);
  Serial.print(", Direction ");
  Serial.println(direction);

  digitalWrite(solenoidPins[solenoid][0], (direction == 1) ? LOW : HIGH);
  digitalWrite(solenoidPins[solenoid][1], (direction == 2) ? LOW : HIGH);

  delay(28000); // Assumed movement time
  deactivateSolenoid(solenoid);
  solenoidDirections[solenoid] = direction;
}

void moveToClosedPosition(int solenoid) {
  if (solenoidDirections[solenoid] == 3) {
    Serial.println("Already in Closed position.");
    return;
  }
  Serial.print("Moving Solenoid ");
  Serial.print(solenoid + 1);
  Serial.println(" to Closed position...");

  digitalWrite(solenoidPins[solenoid][solenoidDirections[solenoid] == 1 ? 1 : 0], LOW);
  delay(14000); // Halfway to close
  deactivateSolenoid(solenoid);
  solenoidDirections[solenoid] = 3;
}

void deactivateSolenoid(int solenoid) {
  digitalWrite(solenoidPins[solenoid][0], HIGH);
  digitalWrite(solenoidPins[solenoid][1], HIGH);
  Serial.print("Solenoid ");
  Serial.print(solenoid + 1);
  Serial.println(" deactivated.");
}

void calibrateSolenoid(int solenoid) {
  Serial.print("Calibrating Solenoid ");
  Serial.print(solenoid + 1);
  Serial.println(" to Direction 1...");
  digitalWrite(solenoidPins[solenoid][0], LOW);
  digitalWrite(solenoidPins[solenoid][1], HIGH);
  delay(31000);
  deactivateSolenoid(solenoid);
  solenoidDirections[solenoid] = 1;
  Serial.println("Calibration complete.");
}

void pulseCounter1() {
  pulseCount1++;
}

void pulseCounter2() {
  pulseCount2++;
}

void readFlowRate(int sensorNumber) {
  volatile int *pulseCount = (sensorNumber == 1) ? &pulseCount1 : &pulseCount2;
  Serial.print("Reading flow rate from Sensor ");
  Serial.print(sensorNumber);
  Serial.println("...");

  for (int i = 0; i < 10; i++) {
    *pulseCount = 0;
    sei();
    delay(1000);
    cli();
    float flowRate = *pulseCount / 11.0;
    Serial.print("Second ");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.print(flowRate, 2);
    Serial.println(" L/min");
  }
  sei();
}

void readTemperatureSensor(int sensorIndex) {
  DallasTemperature *selectedSensor = (sensorIndex == 1) ? &sensors1 : &sensors2;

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

void setTemperatureThreshold(int sensorIndex) {
  Serial.print("Enter the temperature threshold for Heating Element ");
  Serial.print(sensorIndex);
  Serial.println(": ");
  
  while (!Serial.available()); // Wait for user input

  float threshold = Serial.parseFloat();
  
  if (sensorIndex == 1) {
    threshold1 = threshold;
  } else if (sensorIndex == 2) {
    threshold2 = threshold;
  }
  
  Serial.print("Threshold for Heating Element ");
  Serial.print(sensorIndex);
  Serial.print(" set to: ");
  Serial.println(threshold);
}
