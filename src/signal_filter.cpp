#include "signal_filter.h"

#include <math.h>

#if MEDIAN_FILTER_ENABLE

#if MEDIAN_FILTER_SIZE != 3 && MEDIAN_FILTER_SIZE != 5
#error "MEDIAN_FILTER_SIZE must be 3 or 5"
#endif

static long raw_buffer[MEDIAN_FILTER_SIZE];
static uint8_t raw_count = 0;
static uint8_t raw_index = 0;

static long median3(long a, long b, long c) {
  if (a > b) {
    long tmp = a;
    a = b;
    b = tmp;
  }
  if (b > c) {
    long tmp = b;
    b = c;
    c = tmp;
  }
  if (a > b) {
    long tmp = a;
    a = b;
    b = tmp;
  }
  return b;
}

#if MEDIAN_FILTER_SIZE == 5
static long median5(long values[5]) {
  for (int i = 0; i < 4; i++) {
    for (int j = i + 1; j < 5; j++) {
      if (values[i] > values[j]) {
        long tmp = values[i];
        values[i] = values[j];
        values[j] = tmp;
      }
    }
  }
  return values[2];
}
#endif

static long medianFromBuffer() {
#if MEDIAN_FILTER_SIZE == 3
  return median3(raw_buffer[0], raw_buffer[1], raw_buffer[2]);
#else
  long values[5];
  for (int i = 0; i < 5; i++) {
    values[i] = raw_buffer[i];
  }
  return median5(values);
#endif
}

#endif  // MEDIAN_FILTER_ENABLE

#if RATE_OF_CHANGE_ENABLE
static float last_accepted_kn = 0.0f;
static bool roc_has_last = false;
#endif

void signalFilterReset() {
#if MEDIAN_FILTER_ENABLE
  raw_count = 0;
  raw_index = 0;
#endif
#if RATE_OF_CHANGE_ENABLE
  roc_has_last = false;
#endif
}

#if MEDIAN_FILTER_ENABLE
bool signalFilterApplyRaw(long raw_in, long &raw_out) {
  raw_buffer[raw_index] = raw_in;
  raw_index = (raw_index + 1) % MEDIAN_FILTER_SIZE;
  if (raw_count < MEDIAN_FILTER_SIZE) {
    raw_count++;
  }

  if (raw_count < MEDIAN_FILTER_SIZE) {
    return false;
  }

  raw_out = medianFromBuffer();
  return true;
}
#endif

#if RATE_OF_CHANGE_ENABLE
bool signalFilterRateOfChange(float weight_kn) {
  if (!roc_has_last) {
    last_accepted_kn = weight_kn;
    roc_has_last = true;
    return true;
  }

  if (fabsf(weight_kn - last_accepted_kn) > (float)RATE_OF_CHANGE_MAX_KN) {
    return false;
  }

  last_accepted_kn = weight_kn;
  return true;
}
#endif
