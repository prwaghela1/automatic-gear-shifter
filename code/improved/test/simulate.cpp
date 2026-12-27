// Runs the shift logic against a simple model of the rig, on a computer.
// Build and run:  g++ -std=c++17 simulate.cpp -o simulate && ./simulate
#include <cstdio>
#include <cmath>
#include "../gear_shifter/shift_logic.h"

struct Rig {
  int gear = 1;
  float rpm = 0, drill = 0;
  int failNext = 0;          // how many lever pushes will not catch
  uint32_t clutchSince = 0, pushSince = 0;
  bool clutchWas = false, pushed = false;
  int lever = 0, shifts = 0;
  bool leverMovedWithClutchClosed = false, pushedPastEnd = false;

  void step(uint32_t now, const Shifter &s) {
    if (s.clutchOpen && !clutchWas) clutchSince = now;
    clutchWas = s.clutchOpen;
    bool open = s.clutchOpen && now - clutchSince >= 250;      // the servo needs time to get there
    if (s.lever != lever) { lever = s.lever; pushSince = now; pushed = false; }
    if (lever != 0 && !open) leverMovedWithClutchClosed = true;
    if (lever != 0 && !pushed && now - pushSince >= 250) {
      pushed = true;
      int next = gear + lever;
      if (next < 1 || next > TOP_GEAR) pushedPastEnd = true;
      else if (failNext > 0) failNext--;
      else { gear = next; shifts++; }
    }
    float goal = s.cutDrive ? 0 : drill;
    rpm += (goal - rpm) * (s.cutDrive ? 0.0008f : 0.004f);     // spins down slowly, speeds up faster
  }
  float noisy(float v, int k) const { return v * (1 + 0.02f * sinf(k * 1.7f)); }   // 2 percent sensor noise
  float output() const { return rpm / RATIO[gear]; }
};

int failures = 0;
void check(bool ok, const char *what) { printf("  %s  %s\n", ok ? "pass" : "FAIL", what); if (!ok) failures++; }

struct Run {
  Rig rig; Shifter s; uint32_t now = 1000; bool print;
  explicit Run(int saved = 1, bool p = false) : print(p) { s.begin(saved); }
  void go(float drill, uint32_t ms) {
    rig.drill = drill;
    for (uint32_t end = now + ms; now < end; now++) {
      int before = s.gear;
      if (now % 5 == 0) s.update(now, rig.noisy(rig.rpm, now), rig.noisy(rig.output(), now + 3));
      rig.step(now, s);
      if (print && s.gear != before) printf("  %5.1f s  gear %d -> %d\n", (now - 1000) / 1000.0, before, s.gear);
    }
  }
};

int main() {
  puts("Full trigger, then let it slow down");
  Run a(1, true);
  a.go(2600, 15000);
  check(a.rig.gear == 4 && a.s.gear == 4, "goes up to 4th and stays there");
  a.go(800, 15000);
  check(a.rig.gear == 1 && a.s.gear == 1, "comes back down to 1st and stays there");
  check(a.rig.shifts == 6, "exactly six shifts");
  check(!a.rig.pushedPastEnd, "never pushes past 1st or 4th");
  check(!a.rig.leverMovedWithClutchClosed, "lever never moves before the clutch is open");

  puts("Steady speed between the limits");
  Run b; b.go(1500, 20000);
  check(b.rig.shifts == 0, "does not shift");

  puts("One push does not catch");
  Run c; c.rig.failNext = 1; c.go(2600, 20000);
  check(c.rig.gear == 4 && c.s.gear == 4, "notices, tries again and still reaches 4th");

  puts("The lever is jammed");
  Run d; d.rig.failNext = 100; d.go(2600, 20000);
  check(d.s.state == FAULT && d.s.gear == 1, "stops after two misses and still knows it is in 1st");
  check(!d.s.cutDrive && !d.s.clutchOpen, "leaves the drive on and the clutch closed");

  puts("The saved gear is wrong at power-up");
  Run e(1); e.rig.gear = 3; e.go(1500, 5000);
  check(e.s.gear == 3, "works out the real gear from the two speeds");

  puts("The drill is switched off in 4th");
  Run f(4); f.rig.gear = 4; f.go(1500, 5000); f.go(0, 8000);
  check(f.rig.gear == f.s.gear, "still agrees with the gearbox about the gear");

  printf("\n%s\n", failures ? "SOME CHECKS FAILED" : "All checks passed");
  return failures ? 1 : 0;
}
