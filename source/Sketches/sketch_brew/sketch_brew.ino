#include <SoftwareSerial.h>
#include <OneWire.h>
#include <DallasTemperature.h>

SoftwareSerial nextion(10, 11); // RX, TX for Nextion
#define ONE_WIRE_BUS 2 // DS18B20 on pin 2

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

bool tempDisplayed = false; // Flag to control the display of temperature
int currentPageId = -1; // Store the current page ID, -1 means uninitialized

// Relay pins for multiple solenoids
#define RELAY1_PIN 7  // Solenoid 1 Direction 1
#define RELAY2_PIN 8  // Solenoid 1 Direction 2
#define RELAY3_PIN 5  // Solenoid 2 Direction 1
#define RELAY4_PIN 6  // Solenoid 2 Direction 2
// Initialize last direction for both solenoids
int lastDirection[2] = {0, 0}; // 0: None, 1: Direction 1, 2: Direction 2, 3: Closed for each solenoid

void setup() {
  nextion.begin(9600);
  Serial.begin(9600);
  sensors.begin();
  
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(RELAY3_PIN, OUTPUT);
  pinMode(RELAY4_PIN, OUTPUT);

  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  digitalWrite(RELAY3_PIN, HIGH);
  digitalWrite(RELAY4_PIN, HIGH);
}

void loop() {
  if (nextion.available() > 0) {
    processNextionResponse();
  }
  
  if (currentPageId == 4 && !tempDisplayed) {
    displayTemperature();
    tempDisplayed = true;
  }
  
  static unsigned long lastPageRequestTime = 0;
  if (millis() - lastPageRequestTime > 1000) {
    requestCurrentPageId();
    lastPageRequestTime = millis();
  }
}

void displayTemperature() {
  sensors.requestTemperatures();
  float temperatureC = sensors.getTempCByIndex(0);
  if (temperatureC != DEVICE_DISCONNECTED_C) {
    String cmd = String("t1.txt=\"") + String(temperatureC, 2) + "°C\"";
    nextion.print(cmd);
    sendNextionCommand();
    Serial.print("Sending to Nextion: ");
    Serial.println(cmd);
  } else {
    Serial.println("Error: Could not read temperature data");
  }
}

void requestCurrentPageId() {
  nextion.print("sendme");
  sendNextionCommand();
}

void sendNextionCommand() {
  nextion.write(0xff);
  nextion.write(0xff);
  nextion.write(0xff);
}

void processNextionResponse() {
  static String response = "";
  while (nextion.available()) {
    char c = nextion.read();
    response += c;
    if (c == '\xff') {
      if (response.startsWith("\x66")) {
        currentPageId = response[1] - '0';
        tempDisplayed = false;
      } else if (currentPageId == 4) {
        // Handling button presses for solenoid control on page 4
        if (response.startsWith("\x01")) activateSolenoidDirection(1, 3); // b1 for Closed
        else if (response.startsWith("\x02")) activateSolenoidDirection(1, 1); // b2 for Direction 1
        else if (response.startsWith("\x03")) activateSolenoidDirection(1, 2); // b3 for Direction 2
        else if (response.startsWith("\x04")) activateSolenoidDirection(2, 3); // b4 for Closed
        else if (response.startsWith("\x05")) activateSolenoidDirection(2, 1); // b5 for Direction 1
        else if (response.startsWith("\x06")) activateSolenoidDirection(2, 2); // b6 for Direction 2
      }
      response = ""; // Clear after processing
    }
  }
}

void activateSolenoidDirection(int solenoid, int direction) {
  // Determine the correct relay pins based on solenoid number
  int relay1Pin = (solenoid == 1) ? RELAY1_PIN : RELAY3_PIN;
  int relay2Pin = (solenoid == 1) ? RELAY2_PIN : RELAY4_PIN;

  if (lastDirection[solenoid - 1] == direction) {
    Serial.println("Solenoid is already in the requested direction. Doing nothing.");
    return;
  }

  int movementDuration = 30000; // Default duration for full movement
  if (direction == 3) { // Closed position requires half the time
    movementDuration = 14000;
  }

  Serial.print("Activating Solenoid ");
  Serial.print(solenoid);
  Serial.print(" Direction ");
  Serial.println(direction);

  if (direction == 1) {
    digitalWrite(relay1Pin, LOW); // Activate Direction 1
    digitalWrite(relay2Pin, HIGH); // Ensure the other direction is deactivated
  } else if (direction == 2) {
    digitalWrite(relay1Pin, HIGH); // Deactivate Direction 1
    digitalWrite(relay2Pin, LOW); // Activate Direction 2
  } else if (direction == 3) {
    // Movement to Closed position depends on the last direction
    if (lastDirection[solenoid - 1] == 1 || lastDirection[solenoid - 1] == 0) {
      // If moving from Direction 1 or from a deactivated state
      digitalWrite(relay1Pin, HIGH);
      digitalWrite(relay2Pin, LOW); // Activate Direction 2 to close
    } else if (lastDirection[solenoid - 1] == 2) {
      // If moving from Direction 2
      digitalWrite(relay1Pin, LOW); // Activate Direction 1 to close
      digitalWrite(relay2Pin, HIGH);
    }
  }

  delay(movementDuration); // Wait for the movement to complete

  // After movement, deactivate the solenoid to stop in the new position
  digitalWrite(relay1Pin, HIGH);
  digitalWrite(relay2Pin, HIGH);
  lastDirection[solenoid - 1] = direction;
}
