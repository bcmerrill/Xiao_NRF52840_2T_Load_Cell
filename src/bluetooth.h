#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include <bluefruit.h>

// BLE Service declarations
extern BLEDfu bledfu;  // OTA DFU service
extern BLEDis bledis;  // device information
extern BLEUart bleuart; // uart over ble
extern BLEBas blebas;  // battery

void bluetooth_setup();
void startAdv(void);
void connect_callback(uint16_t conn_handle);
void disconnect_callback(uint16_t conn_handle, uint8_t reason);

#endif