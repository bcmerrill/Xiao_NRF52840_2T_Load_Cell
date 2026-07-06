#include "hx711.h"

#if HX711_CLOCK_DELAY_ENABLE
static inline void hx711ClockDelay() {
  delayMicroseconds(HX711_CLOCK_DELAY_US);
}
#else
static inline void hx711ClockDelay() {}
#endif

HX711::HX711(uint8_t data, uint8_t clock) 
  : data_pin(data), clock_pin(clock), offset(0), scale(1.0f) {
}

void HX711::begin() {
  pinMode(data_pin, INPUT);
  pinMode(clock_pin, OUTPUT);
  digitalWrite(clock_pin, LOW);
  delay(100);
}

long HX711::getRawValue() {
  long value = 0;
  
  // Wait for data ready (DATA pin goes LOW)
  while (digitalRead(data_pin) == HIGH);
  
  // Read 24 bits
  for (int i = 0; i < 24; i++) {
    digitalWrite(clock_pin, HIGH);
    hx711ClockDelay();

    value = (value << 1);
    if (digitalRead(data_pin) == HIGH) {
      value++;
    }

    digitalWrite(clock_pin, LOW);
    hx711ClockDelay();
  }

  // 25th pulse for next conversion (gain=128)
  digitalWrite(clock_pin, HIGH);
  hx711ClockDelay();
  digitalWrite(clock_pin, LOW);
  hx711ClockDelay();
  
  // Convert from 24-bit two's complement to signed 32-bit
  if (value & 0x800000) {
    value |= 0xFF000000;
  }
  
  return value;
}

void HX711::tare() {
  long sum = 0;
  const int samples = 10;
  
  for (int i = 0; i < samples; i++) {
    sum += getRawValue();
    delay(50);
  }
  
  offset = sum / samples;
  Serial.print("Tare offset: ");
  Serial.println(offset);
  //delay(5000);
}

void HX711::setScale(float scale_factor) {
  scale = scale_factor;
}

void HX711::setOffset(long offset_value) {
  offset = offset_value;
}

float HX711::getWeight() {
  long raw = getRawValue();
  return (float)(raw - offset) / scale;
}

bool HX711::read(long &raw, float &weight_kg) {
  raw = getRawValue();
  weight_kg = weightFromRaw(raw);
  return true;
}

float HX711::weightFromRaw(long raw) const {
  return (float)(raw - offset) / scale;
}

float HX711::getScale() const {
  return scale;
}

long HX711::getOffset() const {
  return offset;
}

void HX711::calibrate(float reference_weight) {
  Serial.println("Starting calibration...");
  Serial.println("Place reference weight on load cell");
  delay(2000);
  
  long sum = 0;
  const int samples = 400;
  
  for (int i = 0; i < samples; i++) {
    sum += getRawValue();
    //delay(50);
  }
  
  long calibration_value = sum / samples;
  scale = (float)(calibration_value - offset) / reference_weight;
  
  Serial.print("Calibration complete. Scale factor: ");
  Serial.println(scale);
  //delay(5000);
}
