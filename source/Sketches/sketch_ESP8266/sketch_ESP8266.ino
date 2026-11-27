#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* ssid = "YOUR_AP_SSID";
const char* password = "YOUR_AP_PASSWORD";
ESP8266WebServer server(80);

String temperature = "No data";  // Placeholder for temperature

void setup() {
  Serial.begin(115200);          // Begin serial communication at 115200 baud
  WiFi.softAP(ssid, password);   // Start the WiFi access point

  server.on("/", []() {          // Define root directory response
    server.sendHeader("Connection", "close");
    String webPage = "<html><head><title>Temperature</title></head><body><h1>Temperature: " + temperature + " &deg;C</h1></body></html>";
    server.send(200, "text/html", webPage);
  });

  server.begin();                // Start the server
  ESP.wdtEnable(10000);          // Enable the watchdog timer with a timeout of 10 seconds
  Serial.println("HTTP server started");
}

void loop() {
  ESP.wdtFeed();                 // Feed the watchdog timer
  server.handleClient();         // Handle incoming web requests

  if (Serial.available()) {
    temperature = Serial.readStringUntil('\n');  // Read the incoming temperature
    temperature.trim();  // Trim whitespace and newline characters
    if (temperature.isEmpty()) {
      temperature = "No data";
    }
  }
}