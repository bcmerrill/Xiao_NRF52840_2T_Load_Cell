# Xiao NRF52840 2T Load Cell System

A wireless load cell measurement system using the Seeed Studio Xiao NRF52840 microcontroller with Bluetooth Low Energy (BLE) connectivity. This project enables real-time weight measurement with both serial and wireless interfaces.

## Overview

This project interfaces an HX711 analog-to-digital converter (ADC) with a 2-ton load cell to measure weight. Measurements are streamed via:
- **Serial communication** (115200 baud) for local monitoring
- **Bluetooth Low Energy (BLE)** for wireless remote monitoring

The system features:
- Real-time weight readings in kilograms and pounds
- Interactive calibration via serial commands
- BLE UART communication for wireless connectivity
- LED heartbeat indicator
- 80 samples-per-second measurement rate

## Hardware Requirements

### Microcontroller
- **Seeed Studio Xiao NRF52840** (BLE-enabled ARM Cortex-M4)

### Sensors & Peripherals
- **HX711 ADC** (analog-to-digital converter for load cells)
- **2-ton Load Cell** (analog sensor)
- **USB cable** for programming and serial communication

### Pin Connections
| Component | Pin | Purpose |
|-----------|-----|---------|
| HX711 Data | D7 | Serial data from ADC |
| HX711 Clock | D8 | Clock signal for ADC communication |
| LED | Built-in | Heartbeat indicator |

## Software Setup

### Prerequisites
- [PlatformIO](https://platformio.org/) (recommended) or Arduino IDE
- Board support for Seeed Xiao NRF52840
- Dependencies: HX711 library (bogde/HX711 @^0.7.5)

### Installation

1. **Clone or open the project in PlatformIO**
2. **Install dependencies** (automatic via platformio.ini):
   ```
   HX711@^0.7.5
   ```
3. **Configure the platform** (already set in platformio.ini):
   - Platform: maxgerhardt/platform-nordicnrf52
   - Board: xiaoble_adafruit
   - Framework: Arduino

4. **Build and upload**:
   ```bash
   pio run -t upload
   ```

## Calibration

The system requires calibration to accurately measure weight. The calibration factor relates raw ADC values to actual weight.

### Calibration Procedure

1. **Power on the device** and open the Serial Monitor (115200 baud)
2. **Tare the scale** (remove any load):
   - Send command: `t` (or `T`)
   - The system zeros its reference point
3. **Place a known weight** on the load cell:
   - Use a reference weight of known mass (e.g., 1 kg)
4. **Calibrate**:
   - Send command: `c` (or `C`)
   - The system prompts for the reference weight in kg
   - Enter the weight value (e.g., `1.0` for 1 kg)
5. **Record the scale factor**: The system outputs the calculated `scale_factor`
   - Update `scale_factor` in `src/main.cpp` line 17 with this value
6. **Recompile and upload** the updated code

## Interface

### Serial Communication

**Output Format** (via USB serial at 115200 baud):
```
Raw: 12345 | Weight: 2.500 kg | 5.512 lbs
```

**Input Commands**:
- `t` or `T`: Tare the scale (zero current reading)
- `c` or `C`: Calibrate with reference weight

### Bluetooth Low Energy (BLE)

**Service**: UART over BLE
- **Device Name**: HX711_LoadCell
- **TX Power**: 4 dBm
- **Advertising Interval**: 32-244 (0.625 ms units)

**Broadcast Format** (every 1 second):
```
W:2.50 kg (5.51 lbs)
```

**Features**:
- Device Information Service (DIS) - manufacturer and model
- Battery Level Service - reports 100% charge
- OTA DFU support - firmware updates over BLE
- Persistent advertising with reconnect on disconnect

### LED Indicator

- **Heartbeat blink**: Toggles every measurement cycle (~12.5 ms at 80 SPS)

## Measurement Specifications

| Parameter | Value |
|-----------|-------|
| Sample Rate | 80 SPS (samples per second) |
| Maximum Capacity | 2 tons (2000 kg) |
| Update Interval (Serial) | ~12.5 ms per sample |
| BLE Update Rate | 1 sample per second |
| Weight Units | Kilograms (kg) and Pounds (lbs) |
| Precision | 3 decimal places |

## File Structure

```
src/
├── main.cpp           # Main loop, HX711 interface, serial/BLE I/O
├── bluetooth.cpp      # Bluefruit52 BLE setup and callbacks
└── bluetooth.h        # BLE service declarations

include/
└── hx711.h            # HX711 class interface

platformio.ini         # Project configuration
```

## Key Functions

### main.cpp
- `setup()`: Initializes serial, HX711, and Bluetooth
- `loop()`: Reads measurements, handles commands, sends BLE updates

### bluetooth.cpp
- `bluetooth_setup()`: Initializes all BLE services and advertising
- `startAdv()`: Starts BLE advertising
- `connect_callback()`: Logs when a BLE device connects
- `disconnect_callback()`: Logs when a BLE device disconnects

### hx711.h (Class Interface)
- `HX711(data, clock)`: Constructor with pin assignments
- `begin()`: Initialize the ADC
- `tare()`: Zero the scale
- `getRawValue()`: Get raw ADC value
- `getWeight()`: Get calibrated weight in kg
- `setScale(factor)`: Set the scale factor
- `setOffset(value)`: Set the zero offset
- `calibrate(reference_weight)`: Calibrate with known weight

## Troubleshooting

### Scale doesn't read correctly
- **Check calibration**: Ensure `scale_factor` matches your load cell sensitivity
- **Verify connections**: Confirm D7 and D8 are connected correctly
- **Power cycle**: Unplug and reconnect the device

### No BLE signal
- **Check device name**: Look for "HX711_LoadCell" in available BLE devices
- **Re-pair**: Try removing and re-scanning for the device
- **Range**: Ensure the device is within 10+ meters (BLE range)

### Serial data garbled
- **Check baud rate**: Ensure Serial Monitor is set to 115200 baud
- **Reconnect**: Power cycle the microcontroller

## Future Enhancements

- Wireless data logging to cloud platforms
- Multiple load cell support (load balancing analysis)
- Graph visualization of weight over time
- Mobile app for weight tracking
- Temperature compensation for load cell drift

## License

This project is open source and available for personal and educational use.

## References

- [Seeed Studio Xiao NRF52840 Documentation](https://wiki.seeedstudio.com/XIAO_BLE/)
- [HX711 Load Cell Amplifier Datasheet](https://cdn.sparkfun.com/datasheets/Sensors/ForceFlex/hx711_english.pdf)
- [Adafruit Bluefruit52 Library](https://github.com/adafruit/Adafruit_nRF52_Arduino)
