#include <OneWire.h>
#include <DallasTemperature.h>
#include <avr/wdt.h>

#define ONE_WIRE_BUS 4  // Pin where the DS18B20 is connected
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

void setup() {
  Serial3.begin(115200);  // Begin serial communication with ESP8266
  sensors.begin();        // Start the DS18B20 sensor
  wdt_enable(WDTO_4S);    // Enable the watchdog timer to trigger after 4 seconds
}

void loop() {
  wdt_reset();            // Reset the watchdog timer
  sensors.requestTemperatures(); // Request temperature reading
  float temperatureC = sensors.getTempCByIndex(0);

  if (temperatureC != DEVICE_DISCONNECTED_C) {
    Serial3.println(temperatureC);  // Send temperature to ESP8266
  } else {
    Serial3.println("Error: Sensor disconnected");
  }

  delay(1000);  // Delay between readings
}
