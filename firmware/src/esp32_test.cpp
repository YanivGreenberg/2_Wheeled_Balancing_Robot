#include <Arduino.h>

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.printf("ESP32 alive | uptime %lu ms\n", millis());
  delay(1000);
}
