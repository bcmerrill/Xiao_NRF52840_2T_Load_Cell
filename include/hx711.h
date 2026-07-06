#ifndef HX711_H
#define HX711_H

#include <Arduino.h>

// HX711 Pin Definitions
#define HX711_DATA_PIN 10   // D10
#define HX711_CLOCK_PIN 9  // D9

// Sampling rate
#define HX711_SAMPLE_RATE 80  // SPS (samples per second)

#ifndef HX711_CLOCK_DELAY_ENABLE
#define HX711_CLOCK_DELAY_ENABLE 0
#endif

#ifndef HX711_CLOCK_DELAY_US
#define HX711_CLOCK_DELAY_US 1
#endif

class HX711 {
private:
  uint8_t data_pin;
  uint8_t clock_pin;
  long offset;
  float scale = -2347.79;

public:
  HX711(uint8_t data, uint8_t clock);
  void begin();
  void tare();
  long getRawValue();
  float getWeight();
  bool read(long &raw, float &weight_kg);
  float weightFromRaw(long raw) const;
  void setScale(float scale_factor);
  void setOffset(long offset_value);
  long getOffset() const;
  float getScale() const;
  void calibrate(float reference_weight);
};

#endif
