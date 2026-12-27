// Automatic motorcycle gear shifter, improved version (December 2026).
// NOT TESTED ON THE RIG. It passes the simulation in ../test.
// Set the servo angles on the rig with the drive unplugged before using it.

#include <Arduino.h>
#include <ESP32Servo.h>
#include <EEPROM.h>
#include "shift_logic.h"

// Same pins as the original
const int LEVER_PIN  = 32;
const int CLUTCH_PIN = 33;
const int RELAY_PIN  = 27;           // HIGH cuts the drive
const int ENGINE_PIN = 12;           // the ESP32 reads pin 12 while it starts; if it won't boot, use 14
const int OUTPUT_PIN = 13;

// Servo angles, to be set on the rig
const int LEVER_MIDDLE = 90, LEVER_UP = 180, LEVER_DOWN = 0;
const int CLUTCH_CLOSED = 90, CLUTCH_OPEN = 180;

// One pulse per turn. A pulse that comes sooner than this is noise.
const uint32_t ENGINE_MIN_US = 14000;   // up to about 4,280 rpm
const uint32_t OUTPUT_MIN_US = 40000;   // up to 1,500 rpm (the original's 80,000 stopped at 750)
const uint32_t NO_PULSE_US   = 700000;  // no pulse for this long means stopped

struct SpeedSensor {
  volatile uint32_t last = 0;
  volatile uint32_t period = 0;
};
SpeedSensor engineSensor, outputSensor;

Servo leverServo, clutchServo;
Shifter shifter;
int savedGear = 0;

void IRAM_ATTR pulse(SpeedSensor &s, uint32_t minimum) {
  uint32_t now = micros();
  uint32_t gap = now - s.last;
  if (gap > minimum) { s.period = gap; s.last = now; }
}
void IRAM_ATTR enginePulse() { pulse(engineSensor, ENGINE_MIN_US); }
void IRAM_ATTR outputPulse() { pulse(outputSensor, OUTPUT_MIN_US); }

float readRpm(SpeedSensor &s) {
  noInterrupts();
  uint32_t last = s.last, period = s.period;
  interrupts();
  if (period == 0 || period > NO_PULSE_US || micros() - last > NO_PULSE_US) return 0;
  return 60000000.0f / period;
}

void applyOutputs() {
  digitalWrite(RELAY_PIN, shifter.cutDrive ? HIGH : LOW);
  clutchServo.write(shifter.clutchOpen ? CLUTCH_OPEN : CLUTCH_CLOSED);
  leverServo.write(shifter.lever > 0 ? LEVER_UP : shifter.lever < 0 ? LEVER_DOWN : LEVER_MIDDLE);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(ENGINE_PIN, INPUT_PULLDOWN);
  pinMode(OUTPUT_PIN, INPUT_PULLDOWN);
  leverServo.attach(LEVER_PIN);
  clutchServo.attach(CLUTCH_PIN);

  EEPROM.begin(64);
  savedGear = EEPROM.read(0);
  shifter.begin(savedGear);
  applyOutputs();

  attachInterrupt(digitalPinToInterrupt(ENGINE_PIN), enginePulse, RISING);
  attachInterrupt(digitalPinToInterrupt(OUTPUT_PIN), outputPulse, RISING);
}

void loop() {
  float engineRpm = readRpm(engineSensor);
  float outputRpm = readRpm(outputSensor);
  shifter.update(millis(), engineRpm, outputRpm);
  applyOutputs();

  if (shifter.state == DRIVING && shifter.gear != savedGear) {   // save only when the gear changes
    savedGear = shifter.gear;
    EEPROM.write(0, savedGear);
    EEPROM.commit();
  }

  static uint32_t lastPrint = 0;
  if (millis() - lastPrint >= 500) {
    lastPrint = millis();
    Serial.printf("engine %.0f rpm, output %.0f rpm, gear %d%s\n", engineRpm, outputRpm, shifter.gear,
                  shifter.state == FAULT ? ", FAULT: two missed shifts, restart to clear" : "");
  }
  delay(5);
}
