#ifndef CALIBRATION_STORE_H
#define CALIBRATION_STORE_H

#include <Arduino.h>

void calibrationBegin();
bool calibrationLoad(long &offset, float &scale);
bool calibrationSave(long offset, float scale);

#endif
