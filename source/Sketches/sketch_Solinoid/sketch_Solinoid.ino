#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// Set your access point network credentials
const char* ssid = "YOUR_AP_SSID";
const char* password = "YOUR_AP_PASSWORD";

ESP8266WebServer server(80);  // Server will run on port 80

void setup() {
  Serial.begin(115200);        // Start serial communication at 115200 baud
  WiFi.softAP(ssid, password); // Start the access point
  Serial.println("Access Point started");
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP()); // Print the IP address of the ESP8266

  // Handle root url ("/")
  server.on("/", []() {
    server.send(200, "text/html", "<h1>You are connected to ESP8266!</h1>");
  });

  server.begin();              // Start the server
  Serial.println("Server started");
}

void loop() {
  server.handleClient();       // Handle client requests
}