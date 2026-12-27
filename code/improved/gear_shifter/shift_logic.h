// Decides when to shift and runs one shift step by step.
// No Arduino code in here, so the same file runs on the ESP32 and in the test on a computer.
#pragma once
#include <stdint.h>

const int TOP_GEAR = 4;

// Engine speed divided by output speed, measured on the rig at 1,700 rpm (output: 210, 380, 545, 705 rpm)
const float RATIO[TOP_GEAR + 1] = {0, 8.10f, 4.47f, 3.12f, 2.41f};

const float UPSHIFT_RPM   = 2000;
const float DOWNSHIFT_RPM = 1000;
const float STOPPED_RPM   = 300;   // below this the engine is stopping, so leave the gear alone

// Times in milliseconds. An MG995 servo needs about 300 ms for 90 degrees.
const uint32_t HOLD_MS       = 200;  // the speed must stay past the limit this long
const uint32_t CLUTCH_MS     = 300;  // clutch opens before the lever moves
const uint32_t LEVER_MS      = 350;  // lever is pushed
const uint32_t RETURN_MS     = 300;  // lever goes back to the middle, clutch still open
const uint32_t SETTLE_MS     = 1000; // drive is back on, speeds settle before the check
const uint32_t RELEARN_MS    = 1000; // a different gear must be seen this long before we believe it

enum State { DRIVING, CLUTCH_OPENING, LEVER_PUSHING, LEVER_RETURNING, CHECKING, FAULT };

// Which gear do the two speeds point to? 0 = can't tell.
inline int gearFromSpeeds(float engineRpm, float outputRpm) {
  if (engineRpm < STOPPED_RPM || outputRpm < 30) return 0;
  float r = engineRpm / outputRpm;
  int best = 0;
  float bestError = 0.12f;           // accept up to 12 percent away from a known ratio
  for (int g = 1; g <= TOP_GEAR; g++) {
    float e = r / RATIO[g] - 1;
    if (e < 0) e = -e;
    if (e < bestError) { bestError = e; best = g; }
  }
  return best;
}

struct Shifter {
  State state = DRIVING;
  int gear = 1;
  int target = 1;
  int misses = 0;                    // shifts in a row that did not happen

  // What the hardware should do right now
  bool cutDrive = false;
  bool clutchOpen = false;
  int lever = 0;                     // +1 = up, -1 = down, 0 = middle

  void begin(int savedGear) {
    gear = (savedGear >= 1 && savedGear <= TOP_GEAR) ? savedGear : 1;
    target = gear;
  }

  void update(uint32_t now, float engineRpm, float outputRpm) {
    uint32_t t = now - since;
    switch (state) {
      case DRIVING: {
        relearn(now, gearFromSpeeds(engineRpm, outputRpm));
        int want = 0;
        if (engineRpm > UPSHIFT_RPM && gear < TOP_GEAR) want = 1;
        else if (engineRpm < DOWNSHIFT_RPM && engineRpm > STOPPED_RPM && gear > 1) want = -1;
        if (want != wanted) { wanted = want; wantedSince = now; }
        if (want != 0 && now - wantedSince >= HOLD_MS) {
          target = gear + want;
          cutDrive = true;
          clutchOpen = true;
          go(CLUTCH_OPENING, now);
        }
        break;
      }
      case CLUTCH_OPENING:
        if (t >= CLUTCH_MS) { lever = target > gear ? 1 : -1; go(LEVER_PUSHING, now); }
        break;
      case LEVER_PUSHING:
        if (t >= LEVER_MS) { lever = 0; go(LEVER_RETURNING, now); }
        break;
      case LEVER_RETURNING:
        if (t >= RETURN_MS) { clutchOpen = false; cutDrive = false; go(CHECKING, now); }
        break;
      case CHECKING:
        if (t >= SETTLE_MS) {
          int seen = gearFromSpeeds(engineRpm, outputRpm);
          if (seen == 0 || seen == target) { gear = target; misses = 0; }  // 0: too slow to tell, trust the count
          else { gear = seen; misses++; }
          wanted = 0;
          seenGear = 0;
          go(misses >= 2 ? FAULT : DRIVING, now);
        }
        break;
      case FAULT:                    // two misses in a row: stop shifting, keep the drive on
        break;
    }
  }

 private:
  uint32_t since = 0, wantedSince = 0, seenSince = 0;
  int wanted = 0, seenGear = 0;

  void go(State s, uint32_t now) { state = s; since = now; }

  // If someone moved the lever by hand, the speeds show it.
  void relearn(uint32_t now, int seen) {
    if (seen == 0 || seen == gear) { seenGear = 0; return; }
    if (seen != seenGear) { seenGear = seen; seenSince = now; return; }
    if (now - seenSince >= RELEARN_MS) { gear = seen; seenGear = 0; }
  }
};
