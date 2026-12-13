// Unit tests for logic.h, run on a PC:
//   g++ -std=c++11 -I firmware/smart_parking tests/test_logic.cpp -o test && ./test
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "logic.h"

static bool near(float a, float b) { return std::fabs(a - b) < 0.01f; }

int main() {
  // --- validity ---
  assert(!isValidDistance(-1.0f));
  assert(!isValidDistance(0.0f));
  assert(!isValidDistance(401.0f));
  assert(isValidDistance(2.0f));
  assert(isValidDistance(400.0f));

  // --- zones, including the exact borders ---
  assert(zoneFor(-1.0f) == ZONE_NONE);
  assert(zoneFor(5.0f) == ZONE_STOP);
  assert(zoneFor(8.0f) == ZONE_STOP);
  assert(zoneFor(8.1f) == ZONE_CLOSE);
  assert(zoneFor(19.9f) == ZONE_CLOSE);
  assert(zoneFor(20.0f) == ZONE_NEAR);
  assert(zoneFor(50.0f) == ZONE_NEAR);
  assert(zoneFor(50.1f) == ZONE_FAR);
  assert(zoneFor(300.0f) == ZONE_FAR);

  // --- beep interval ---
  assert(beepIntervalMs(100.0f) == -1);  // silent when far
  assert(beepIntervalMs(-1.0f) == -1);   // silent when no echo
  assert(beepIntervalMs(6.0f) == 0);     // continuous when stop
  assert(beepIntervalMs(50.0f) == 800);
  assert(beepIntervalMs(20.0f) == 250);
  assert(beepIntervalMs(8.1f) >= 80 && beepIntervalMs(8.1f) <= 82);
  // closer always means faster beeping
  int previous = 10000;
  for (float d = 50.0f; d > 8.0f; d -= 0.5f) {
    int interval = beepIntervalMs(d);
    assert(interval <= previous);
    previous = interval;
  }

  // --- median filter ---
  float odd[5] = {30.0f, 31.0f, 250.0f, 29.0f, 30.5f};  // one outlier
  assert(near(medianOfValid(odd, 5), 30.5f));
  float withInvalid[5] = {-1.0f, 40.0f, -1.0f, 42.0f, 500.0f};
  assert(near(medianOfValid(withInvalid, 5), 41.0f));
  float allInvalid[3] = {-1.0f, 0.0f, 999.0f};
  assert(near(medianOfValid(allInvalid, 3), -1.0f));

  // --- echo conversion ---
  assert(near(echoToCm(0), -1.0f));
  assert(near(echoToCm(583), 10.0f));     // ~583 us round trip = 10 cm
  assert(near(echoToCm(1749), 30.0f));

  // --- labels ---
  assert(std::strcmp(zoneLabel(ZONE_STOP), "STOP!") == 0);
  assert(std::strcmp(zoneLabel(ZONE_NONE), "NO ECHO") == 0);

  std::printf("All logic tests passed.\n");
  return 0;
}
