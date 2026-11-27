#include <WiFi.h>
#include <WebServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Number of valves
#define NUM_VALVES 2

// Relay pins for valves (2 per valve: Dir1 and Dir2) - Active LOW relays
int valvePins[NUM_VALVES][2] = {
  {13, 12},  // Valve 1
  {14, 27}   // Valve 2
};

// Track current state of each valve (0: deactivated, 1: Dir1, 2: Dir2)
int valveStates[NUM_VALVES] = {0};

// Pump relay pin - Active HIGH (HIGH = ON, LOW = OFF)
const int pumpPin = 15;

// Heating SSR pins - Active HIGH
const int heating1Pin = 22;  // Heating Element 1
const int heating2Pin = 21;  // Heating Element 2

// Temperature sensors
#define ONE_WIRE_BUS1 4
#define ONE_WIRE_BUS2 5

OneWire oneWire1(ONE_WIRE_BUS1);
OneWire oneWire2(ONE_WIRE_BUS2);
DallasTemperature sensor1(&oneWire1);  // Temp Sensor 1 → controls Heating 1
DallasTemperature sensor2(&oneWire2);  // Temp Sensor 2 → controls Heating 2

// Temperature thresholds for automatic control (default 60°C)
float thresholdHeating1 = 60.0;  // Heating 1 uses Temp Sensor 1
float thresholdHeating2 = 60.0;  // Heating 2 uses Temp Sensor 2

// Web server on port 80
WebServer server(80);

// WiFi Access Point
const char* ssid = "YOUR_AP_SSID";
const char* password = "YOUR_AP_PASSWORD";

void setup() {
  Serial.begin(115200);
  Serial.println("\nBrew System Starting...");

  // Initialize valve relays - start OFF (HIGH = off for active-LOW)
  for (int i = 0; i < NUM_VALVES; i++) {
    pinMode(valvePins[i][0], OUTPUT);
    pinMode(valvePins[i][1], OUTPUT);
    digitalWrite(valvePins[i][0], HIGH);
    digitalWrite(valvePins[i][1], HIGH);
  }

  // Pump relay - start OFF (LOW = off for active-HIGH)
  pinMode(pumpPin, OUTPUT);
  digitalWrite(pumpPin, LOW);  // OFF at startup

  // Heating SSRs - start OFF
  pinMode(heating1Pin, OUTPUT);
  pinMode(heating2Pin, OUTPUT);
  digitalWrite(heating1Pin, LOW);
  digitalWrite(heating2Pin, LOW);

  // Temperature sensors
  sensor1.begin();
  sensor2.begin();

  // Start WiFi AP
  WiFi.softAP(ssid, password);
  Serial.print("Access Point started: ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP());

  // Web routes
  server.on("/", handleRoot);

  // Pump handlers
  server.on("/pump_on", [](){ 
    digitalWrite(pumpPin, HIGH); 
    server.sendHeader("Location", "/?msg=Pump+turned+ON"); 
    server.send(303);
  });
  server.on("/pump_off", [](){ 
    digitalWrite(pumpPin, LOW); 
    server.sendHeader("Location", "/?msg=Pump+turned+OFF"); 
    server.send(303);
  });

  server.on("/set_thresh1", handleSetThresh1);
  server.on("/set_thresh2", handleSetThresh2);

  // Valve routes (only Dir1 and Dir2)
  for (int v = 0; v < NUM_VALVES; v++) {
    int valve = v;
    server.on("/valve" + String(valve+1) + "/dir1", [valve](){ 
      activateValve(valve, 1); 
      server.sendHeader("Location", "/?msg=Valve+" + String(valve+1) + "+Dir1+activated"); 
      server.send(303); 
    });
    server.on("/valve" + String(valve+1) + "/dir2", [valve](){ 
      activateValve(valve, 2); 
      server.sendHeader("Location", "/?msg=Valve+" + String(valve+1) + "+Dir2+activated"); 
      server.send(303); 
    });
  }

  server.begin();
  Serial.println("Web server started");
}

void loop() {
  server.handleClient();

  // Automatic heating control
  sensor1.requestTemperatures();
  sensor2.requestTemperatures();
  float temp1 = sensor1.getTempCByIndex(0);
  float temp2 = sensor2.getTempCByIndex(0);

  // Heating 1 controlled by Temp Sensor 1
  if (temp1 >= thresholdHeating1) digitalWrite(heating1Pin, LOW);
  else if (temp1 < thresholdHeating1 - 1.0) digitalWrite(heating1Pin, HIGH);

  // Heating 2 controlled by Temp Sensor 2
  if (temp2 >= thresholdHeating2) digitalWrite(heating2Pin, LOW);
  else if (temp2 < thresholdHeating2 - 1.0) digitalWrite(heating2Pin, HIGH);
}

// Valve movement (only Dir1/Dir2)
void activateValve(int valve, int dir) {
  if (valveStates[valve] == dir) return;
  Serial.print("Activating Valve ");
  Serial.print(valve + 1);
  Serial.print(" Direction ");
  Serial.println(dir);

  digitalWrite(valvePins[valve][dir-1], LOW);   // Activate
  delay(28000);                                 // Adjust if needed
  digitalWrite(valvePins[valve][0], HIGH);
  digitalWrite(valvePins[valve][1], HIGH);      // Deactivate both
  valveStates[valve] = dir;
}

// Web page handlers
String getStatus() {
  sensor1.requestTemperatures();
  sensor2.requestTemperatures();
  float t1 = sensor1.getTempCByIndex(0);
  float t2 = sensor2.getTempCByIndex(0);

  String status = "<p style='font-size:1.1em; margin:10px 0;'><b>Temp Sensor 1:</b> " + String(t1, 1) + " °C &nbsp;&nbsp; ";
  status += "<b>Temp Sensor 2:</b> " + String(t2, 1) + " °C</p>";

  status += "<p style='font-size:1.1em; margin:10px 0;'><b>Thresholds:</b> Heating 1: " + String(thresholdHeating1, 1) + " °C (uses Sensor 1) &nbsp; ";
  status += "Heating 2: " + String(thresholdHeating2, 1) + " °C (uses Sensor 2)</p>";

  status += "<p style='font-size:1.1em; margin:10px 0;'><b>Valve States:</b> ";
  for (int i = 0; i < NUM_VALVES; i++) {
    String state = (valveStates[i] == 0) ? "Stopped" : (valveStates[i] == 1) ? "Dir1" : "Dir2";
    status += "Valve " + String(i+1) + ": " + state + " &nbsp; ";
  }
  status += "</p>";
  return status;
}

String getHTML() {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>body{font-family:Arial,sans-serif;padding:15px;background:#f8f8f8;text-align:center;margin:0;}";
  html += "h1{color:#333;font-size:1.8em;margin:15px 0;} h2{font-size:1.4em;color:#444;margin:20px 0 10px;}";
  html += "button{font-size:1.1em;padding:10px 20px;margin:6px;border:none;border-radius:6px;cursor:pointer;min-width:100px;}";
  html += ".on{background:#4CAF50;color:white;} .off{background:#f44336;color:white;} .neutral{background:#2196F3;color:white;}";
  html += ".msg{background:#fff3cd;color:#856404;padding:10px;margin:10px 0;border-radius:6px;font-size:1.1em;}</style>";
  html += "<meta http-equiv='refresh' content='10'></head><body>";

  // Show feedback message if present in URL (?msg=...)
  String msg = server.arg("msg");
  if (msg != "") {
    html += "<div class='msg'>" + msg + "</div>";
  }

  html += "<h1>Brew System Control</h1>" + getStatus();

  html += "<h2>Pump</h2>";
  html += "<a href='/pump_on'><button class='on'>Pump ON</button></a>";
  html += "<a href='/pump_off'><button class='off'>Pump OFF</button></a><br><br>";

  html += "<h2>Set Thresholds</h2>";
  html += "<form action='/set_thresh1' style='margin:12px;'>";
  html += "Heating 1 Target (°C): <input type='number' step='0.5' name='val' style='font-size:1.1em;width:80px;padding:6px;'> ";
  html += "<input type='submit' value='Set' style='font-size:1.1em;padding:8px 16px;'></form>";

  html += "<form action='/set_thresh2' style='margin:12px;'>";
  html += "Heating 2 Target (°C): <input type='number' step='0.5' name='val' style='font-size:1.1em;width:80px;padding:6px;'> ";
  html += "<input type='submit' value='Set' style='font-size:1.1em;padding:8px 16px;'></form><br>";

  html += "<h2>Valves</h2>";
  for (int i = 1; i <= NUM_VALVES; i++) {
    html += "<p style='font-size:1.2em;margin:10px 0;'><b>Valve " + String(i) + ":</b> ";
    html += "<a href='/valve" + String(i) + "/dir1'><button class='neutral'>Dir1</button></a> ";
    html += "<a href='/valve" + String(i) + "/dir2'><button class='neutral'>Dir2</button></a></p>";
  }

  html += "<hr><small style='color:#666;'>Auto-refresh every 10s</small></body></html>";
  return html;
}

void handleRoot() {
  server.send(200, "text/html", getHTML());
}

void handleSetThresh1() {
  if (server.hasArg("val")) {
    thresholdHeating1 = server.arg("val").toFloat();
    Serial.println("Heating 1 threshold set to " + String(thresholdHeating1));
  }
  server.sendHeader("Location", "/?msg=Heating+1+threshold+updated");
  server.send(303);
}

void handleSetThresh2() {
  if (server.hasArg("val")) {
    thresholdHeating2 = server.arg("val").toFloat();
    Serial.println("Heating 2 threshold set to " + String(thresholdHeating2));
  }
  server.sendHeader("Location", "/?msg=Heating+2+threshold+updated");
  server.send(303);
}