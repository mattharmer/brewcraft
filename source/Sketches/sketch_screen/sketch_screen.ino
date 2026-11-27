#include <SoftwareSerial.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Define the connection pins for the Nextion and the temperature sensor
SoftwareSerial nextion(10, 11); // RX, TX for Nextion (connect Nextion TX to pin 10, RX to pin 11)
#define ONE_WIRE_BUS 2 // DS18B20 on pin 2

// Setup for the DS18B20 temperature sensor
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

void setup() {
  // Initialize communication with Nextion display
  nextion.begin(9600);
  
  // Initialize serial communication for debugging
  Serial.begin(9600);
  
  // Start the DS18B20 sensor
  sensors.begin();
}

void loop() {
  // Request the current page ID from the Nextion display
  nextion.print("sendme");
  nextion.write(0xff);
  nextion.write(0xff);
  nextion.write(0xff);
  
  delay(100); // Wait for the Nextion to respond
  
  if (nextion.available()) {
    // Read the response from Nextion (expecting 5 bytes)
    byte pageIdResponse[5];
    for (int i = 0; i < 5; i++) {
      pageIdResponse[i] = nextion.read();
    }
    
    // Check if the response is for a page ID and extract the ID
    if (pageIdResponse[0] == 0x66) {
      int currentPageId = pageIdResponse[1];
      int expectedPageId = 0; // Set the ID of the page where you want to show the temperature
      
      // If we are on the correct page, proceed with temperature measurement
      if (currentPageId == expectedPageId) {
        // Request temperature from DS18B20
        sensors.requestTemperatures();
        float temperatureC = sensors.getTempCByIndex(0); // Read temperature as Celsius
        
        // Check if the temperature reading was successful
        if (temperatureC != DEVICE_DISCONNECTED_C) {
          // Construct the command to update the Nextion display's text component
          String cmd = String("t1.txt=\"") + String(temperatureC, 2) + "°C\"";
          
          // Send the command to Nextion
          nextion.print(cmd);
          nextion.write(0xff);
          nextion.write(0xff);
          nextion.write(0xff); // Command termination sequence for Nextion
          
          // Also print the temperature to the Serial Monitor for debugging
          Serial.print("Sending to Nextion: ");
          Serial.println(cmd);
        } else {
          // Print an error message if temperature reading failed
          Serial.println("Error: Could not read temperature data");
        }
      }
    }
  }
  
  // Delay a bit before the next action
  delay(100); // Adjust based on your needs
}
