// NM-EPD-420 v1.0 without LoRa ONLY. Remove the DHT before running probe.
#include <Arduino.h>
#include <cmath>
constexpr int powerEnable = 47;
constexpr int dataPin = 14;
#ifndef PROBE_ONLY
#include <DHT.h>
DHT outdoor(dataPin, DHT22);
unsigned long attempts = 0, errors = 0;
#endif

void setup() {
  Serial.begin(115200);
  pinMode(dataPin, INPUT);
  pinMode(powerEnable, OUTPUT);
  digitalWrite(powerEnable, HIGH);
  delay(3000);
#ifdef PROBE_ONLY
  pinMode(dataPin, OUTPUT);
#else
  outdoor.begin();
#endif
}

void loop() {
#ifdef PROBE_ONLY
  // Keep power on for the whole test. Only the signal changes.
  digitalWrite(dataPin, LOW);
  Serial.println("GPIO47 HIGH | GPIO14 LOW  (3 s)");
  delay(3000);
  digitalWrite(dataPin, HIGH);
  Serial.println("GPIO47 HIGH | GPIO14 HIGH (3 s)");
  delay(3000);
#else
  const float h = outdoor.readHumidity();
  const float t = outdoor.readTemperature();
  ++attempts;
  if (!std::isfinite(h) || !std::isfinite(t) || h < 0 || h > 100 || t < -40 || t > 80) {
    ++errors;
    Serial.println("DHT22 ERROR");
  } else {
    Serial.printf("T=%.1f C RH=%.1f %%\n", t, h);
  }
  Serial.printf("samples=%lu errors=%lu\n", attempts, errors);
  delay(3000);
#endif
}
