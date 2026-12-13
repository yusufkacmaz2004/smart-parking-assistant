// Pure logic for the Smart Parking Assistant.
// Kept free of Arduino-specific types so it can be unit-tested on a PC.
#ifndef SMART_PARKING_LOGIC_H
#define SMART_PARKING_LOGIC_H

// Distance thresholds in centimetres.
const float FAR_LIMIT_CM = 50.0f;    // above this: safe, no sound
const float CLOSE_LIMIT_CM = 20.0f;  // below this: close, fast beeps
const float STOP_LIMIT_CM = 8.0f;    // at or below this: stop, continuous tone
const float MAX_RANGE_CM = 400.0f;   // HC-SR04 datasheet maximum

enum Zone { ZONE_NONE, ZONE_FAR, ZONE_NEAR, ZONE_CLOSE, ZONE_STOP };

// A reading is valid if the sensor returned an echo inside its working range.
inline bool isValidDistance(float cm) {
  return cm > 0.0f && cm <= MAX_RANGE_CM;
}

inline Zone zoneFor(float cm) {
  if (!isValidDistance(cm)) return ZONE_NONE;
  if (cm <= STOP_LIMIT_CM) return ZONE_STOP;
  if (cm < CLOSE_LIMIT_CM) return ZONE_CLOSE;
  if (cm <= FAR_LIMIT_CM) return ZONE_NEAR;
  return ZONE_FAR;
}

// Beep period in milliseconds:
//  -1 = silent, 0 = continuous tone, >0 = time between beeps.
// The closer the object, the shorter the period (like a car parking sensor).
inline int beepIntervalMs(float cm) {
  switch (zoneFor(cm)) {
    case ZONE_STOP:
      return 0;
    case ZONE_CLOSE:
      // 20 cm -> 250 ms, 8 cm -> 80 ms
      return (int)(80.0f + (cm - STOP_LIMIT_CM) * (250.0f - 80.0f) /
                               (CLOSE_LIMIT_CM - STOP_LIMIT_CM));
    case ZONE_NEAR:
      // 50 cm -> 800 ms, 20 cm -> 250 ms
      return (int)(250.0f + (cm - CLOSE_LIMIT_CM) * (800.0f - 250.0f) /
                                (FAR_LIMIT_CM - CLOSE_LIMIT_CM));
    default:
      return -1;
  }
}

// Median of the valid values in an array of `n` readings (n <= 9).
// Returns -1 if none of the readings is valid. Median filtering removes
// single wrong echoes, which are common with ultrasonic sensors.
inline float medianOfValid(const float *readings, int n) {
  float valid[9];
  int count = 0;
  for (int i = 0; i < n && i < 9; i++) {
    if (isValidDistance(readings[i])) valid[count++] = readings[i];
  }
  if (count == 0) return -1.0f;
  // insertion sort (tiny array)
  for (int i = 1; i < count; i++) {
    float key = valid[i];
    int j = i - 1;
    while (j >= 0 && valid[j] > key) {
      valid[j + 1] = valid[j];
      j--;
    }
    valid[j + 1] = key;
  }
  if (count % 2 == 1) return valid[count / 2];
  return (valid[count / 2 - 1] + valid[count / 2]) / 2.0f;
}

// Converts an echo pulse length (microseconds) to distance in cm.
// Sound travels ~0.0343 cm/us; the pulse covers the way there and back.
inline float echoToCm(unsigned long echoUs) {
  if (echoUs == 0) return -1.0f;
  return echoUs * 0.0343f / 2.0f;
}

inline const char *zoneLabel(Zone z) {
  switch (z) {
    case ZONE_FAR:   return "SAFE";
    case ZONE_NEAR:  return "SLOW DOWN";
    case ZONE_CLOSE: return "CLOSE";
    case ZONE_STOP:  return "STOP!";
    default:         return "NO ECHO";
  }
}

#endif
