#ifndef SIGNAL_FILTER_H
#define SIGNAL_FILTER_H

#include <Arduino.h>

#ifndef MEDIAN_FILTER_ENABLE
#define MEDIAN_FILTER_ENABLE 0
#endif

#ifndef MEDIAN_FILTER_SIZE
#define MEDIAN_FILTER_SIZE 3
#endif

#ifndef RATE_OF_CHANGE_ENABLE
#define RATE_OF_CHANGE_ENABLE 0
#endif

#ifndef RATE_OF_CHANGE_MAX_KN
#define RATE_OF_CHANGE_MAX_KN 0.5f
#endif

void signalFilterReset();

#if MEDIAN_FILTER_ENABLE
bool signalFilterApplyRaw(long raw_in, long &raw_out);
#else
inline bool signalFilterApplyRaw(long raw_in, long &raw_out) {
  raw_out = raw_in;
  return true;
}
#endif

#if RATE_OF_CHANGE_ENABLE
bool signalFilterRateOfChange(float weight_kn);
#else
inline bool signalFilterRateOfChange(float weight_kn) {
  (void)weight_kn;
  return true;
}
#endif

#endif
