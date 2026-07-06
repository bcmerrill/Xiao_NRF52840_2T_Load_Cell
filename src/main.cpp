#include <Arduino.h>
#include <math.h>
#include "hx711.h"
#include "bluetooth.h"
#include "calibration_store.h"
#include "signal_filter.h"

// #define HX711_DATA_PIN 7   // D7
// #define HX711_CLOCK_PIN 8  // D8

HX711 loadcell(HX711_DATA_PIN, HX711_CLOCK_PIN);

float weight_kg = 0.0f;
float weight_kn = 0.0f;
float weight_lbs = 0.0f;
long raw_value = 0;
int sample_count = 0;

// Conversion constants
const float KG_TO_KN = 0.00980665f;  // 1 kg = 0.00980665 kN
const float KG_TO_LBS = 2.20462f;    // 1 kg = 2.20462 lbs
const float MAX_WEIGHT_KN = 25.0f;   // Max acceptable weight (kN)

// Placeholder scale factor - user must calibrate
// Formula: scale_factor = (raw_value_at_calibration - offset) / reference_weight_kg
float scale_factor = 1.0f;  // Update this after calibration

// Output control flags
bool serial_enabled = true;
bool bluetooth_enabled = true;
const int SERIAL_EVERY_N_SAMPLES = 80;  // 1 Hz at 80 SPS

static char ble_cmd_buffer[32];
static uint8_t ble_cmd_len = 0;

void doTare(bool reply_ble) {
  loadcell.tare();
  signalFilterReset();
  if (calibrationSave(loadcell.getOffset(), loadcell.getScale())) {
    if (reply_ble) {
      bleuart.println("Tare complete (saved)");
    } else {
      Serial.println("Tare complete (saved to flash)");
    }
  } else if (reply_ble) {
    bleuart.println("Tare complete (save failed)");
  } else {
    Serial.println("Tare complete (save failed)");
  }
  delay(5000);
}

void doCalibrate(float ref_weight_kg, bool reply_ble) {
  if (ref_weight_kg <= 0.0f) {
    if (reply_ble) {
      bleuart.println("Invalid weight");
    } else {
      Serial.println("Invalid weight");
    }
    delay(2000);
    return;
  }

  if (reply_ble) {
    bleuart.println("Calibrating... keep reference weight on load cell");
  }

  loadcell.calibrate(ref_weight_kg);
  scale_factor = loadcell.getScale();
  signalFilterReset();

  if (calibrationSave(loadcell.getOffset(), scale_factor)) {
    if (reply_ble) {
      bleuart.print("Scale factor: ");
      bleuart.print(scale_factor, 6);
      bleuart.println(" (saved)");
    } else {
      Serial.print("Scale factor: ");
      Serial.print(scale_factor, 6);
      Serial.println(" (saved to flash)");
    }
  } else if (reply_ble) {
    bleuart.print("Scale factor: ");
    bleuart.print(scale_factor, 6);
    bleuart.println(" (save failed)");
  } else {
    Serial.print("Scale factor: ");
    Serial.print(scale_factor, 6);
    Serial.println(" (save failed)");
  }
  delay(5000);
}

void processBleCommand(const char *line) {
  if (line[0] == '\0') {
    return;
  }

  char cmd = line[0];
  switch (cmd) {
    case 't':
    case 'T':
      doTare(true);
      break;
    case 'c':
    case 'C': {
      const char *weight_str = line + 1;
      while (*weight_str == ' ' || *weight_str == ',') {
        weight_str++;
      }
      if (*weight_str == '\0') {
        bleuart.println("Usage: c,<kg>  e.g. c,1.0");
        break;
      }
      doCalibrate(atof(weight_str), true);
      break;
    }
    case 's':
    case 'S':
      serial_enabled = !serial_enabled;
      bleuart.print("Serial: ");
      bleuart.println(serial_enabled ? "ON" : "OFF");
      break;
    case 'b':
    case 'B':
      bluetooth_enabled = !bluetooth_enabled;
      bleuart.print("Bluetooth: ");
      bleuart.println(bluetooth_enabled ? "ON" : "OFF");
      break;
    default:
      bleuart.println("Unknown command");
      break;
  }
}

void handleBleInput() {
  while (bleuart.available()) {
    char ch = (char)bleuart.read();

    if (ch == '\n' || ch == '\r') {
      if (ble_cmd_len > 0) {
        ble_cmd_buffer[ble_cmd_len] = '\0';
        processBleCommand(ble_cmd_buffer);
        ble_cmd_len = 0;
      }
      continue;
    }

    if (ble_cmd_len < sizeof(ble_cmd_buffer) - 1) {
      ble_cmd_buffer[ble_cmd_len++] = ch;

      if (ble_cmd_len == 1 &&
          (ch == 't' || ch == 'T' || ch == 's' || ch == 'S' || ch == 'b' || ch == 'B') &&
          !bleuart.available()) {
        ble_cmd_buffer[ble_cmd_len] = '\0';
        processBleCommand(ble_cmd_buffer);
        ble_cmd_len = 0;
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  
#if CFG_DEBUG
  while (!Serial) yield();
#endif

  Serial.println("\n\nHX711 Load Cell Initialization");
  Serial.println("================================");
  Serial.println("Data pin (D7): "); Serial.println(HX711_DATA_PIN);
  Serial.println("Clock pin (D8): "); Serial.println(HX711_CLOCK_PIN);
  Serial.println("Sample rate: "); Serial.print(HX711_SAMPLE_RATE); Serial.println(" SPS");
#if MEDIAN_FILTER_ENABLE
  Serial.print("Median filter: ON (size ");
  Serial.print(MEDIAN_FILTER_SIZE);
  Serial.println(")");
#else
  Serial.println("Median filter: OFF");
#endif
#if RATE_OF_CHANGE_ENABLE
  Serial.print("Rate-of-change gate: ON (max ");
  Serial.print((float)RATE_OF_CHANGE_MAX_KN, 3);
  Serial.println(" kN/sample)");
#else
  Serial.println("Rate-of-change gate: OFF");
#endif
#if HX711_CLOCK_DELAY_ENABLE
  Serial.print("HX711 clock delay: ON (");
  Serial.print(HX711_CLOCK_DELAY_US);
  Serial.println(" us)");
#else
  Serial.println("HX711 clock delay: OFF");
#endif
  Serial.println();

  loadcell.begin();
  delay(500);

  calibrationBegin();

  long saved_offset = 0;
  float saved_scale = 1.0f;
  if (calibrationLoad(saved_offset, saved_scale)) {
    loadcell.setOffset(saved_offset);
    loadcell.setScale(saved_scale);
    scale_factor = saved_scale;
    Serial.print("Loaded calibration from flash: offset=");
    Serial.print(saved_offset);
    Serial.print(" scale=");
    Serial.println(saved_scale, 6);
  } else {
    Serial.println("No saved calibration, taring load cell...");
    loadcell.tare();
  }
  
  Serial.println("Load cell ready!");
  Serial.println("Commands: 't' = tare, 'c' = calibrate (serial prompts for kg)");
  Serial.println("  BLE: t = tare, c,<kg> = calibrate (e.g. c,1.0)");
  Serial.println("  's' = toggle serial, 'b' = toggle bluetooth");
  Serial.println();
  delay(5000);

  signalFilterReset();
  bluetooth_setup();
}

void loop() {
  // Toggle LED for heartbeat every 10 samples
  if (sample_count % 10 == 0) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  }
  
  loadcell.read(raw_value, weight_kg);

#if MEDIAN_FILTER_ENABLE
  long filtered_raw = raw_value;
  if (!signalFilterApplyRaw(raw_value, filtered_raw)) {
    sample_count++;
    return;
  }
  raw_value = filtered_raw;
  weight_kg = loadcell.weightFromRaw(filtered_raw);
#endif

  weight_kn = weight_kg * KG_TO_KN;
  weight_lbs = weight_kg * KG_TO_LBS;

  // Range check - reject if above rated capacity
  if (fabsf(weight_kn) > MAX_WEIGHT_KN) {
    sample_count++;
    return;
  }

#if RATE_OF_CHANGE_ENABLE
  if (!signalFilterRateOfChange(weight_kn)) {
    sample_count++;
    return;
  }
#endif
  
  // Serial debug at 1 Hz so it does not limit sample rate
  if (serial_enabled) {
    // Serial.print(sample_count);
    // Serial.print(",");
    Serial.println(weight_kn, 3);
  }

  // BLE output at 80 SPS - single write per sample
  if (bluetooth_enabled) {
    char ble_buffer[24];
    int len = snprintf(ble_buffer, sizeof(ble_buffer), "%.3f\n", weight_kn);
    bleuart.write((uint8_t*)ble_buffer, len);
  }
  
  // Handle serial commands
  if (Serial.available()) {
    char cmd = Serial.read();
    switch (cmd) {
      case 't':
      case 'T': {
        doTare(false);
        break;
      }
      case 'c':
      case 'C': {
        Serial.println("Enter reference weight in kg (e.g., 1.0): ");
        while (!Serial.available()) delay(10);
        doCalibrate(Serial.parseFloat(), false);
        break;
      }
      case 's':
      case 'S': {
        serial_enabled = !serial_enabled;
        Serial.print("Serial output: ");
        Serial.println(serial_enabled ? "ENABLED" : "DISABLED");
        break;
      }
      case 'b':
      case 'B': {
        bluetooth_enabled = !bluetooth_enabled;
        Serial.print("Bluetooth output: ");
        Serial.println(bluetooth_enabled ? "ENABLED" : "DISABLED");
        break;
      }
      default: {
        Serial.println("Unknown command");
        break;
      }
    }
  }
  
  handleBleInput();
  
  sample_count++;
}
