// Automatic motorcycle gear shifter, original code from the final project report (April 2025).
// Written mostly by the other three members of the team: Gautam Mishra, Uday Rathi and Digvijay Bagal.
// The logic is unchanged. Only the line breaks, which the report had squeezed, are restored.
// Pins: 32 = gear lever servo, 33 = clutch servo, 27 = relay, 12 and 13 = speed sensors.

#include <Arduino.h>
#include <ESP32Servo.h>
#include <EEPROM.h>

// === Servo Setup ===
Servo myServo1;
Servo myServo2;
const int servopin1 = 32;
const int servopin2 = 33;
const int relay = 27;

// === RPM Sensor Setup ===
const int rpmPin1 = 12;
const int rpmPin2 = 13;
const int pulsesPerRevolution = 1;
volatile int pulseCount = 0;
volatile int pulseCount1 = 0;
volatile unsigned long lastPulseTime1 = 0;
volatile unsigned long lastPulseTime2 = 0;
const unsigned long debounceMicros1 = 14000;
const unsigned long debounceMicros2 = 80000;
int counter1 = 0;
int counter2 = 0;
unsigned long lastMicros = 0;
const unsigned long interval = 1000000; // 1 second
bool servoTriggered = false;
bool running = false;

// === Gear EEPROM Setup ===
#define EEPROM_SIZE 64
#define GEAR_ADDR 0
int gear = 0;
int a=0;

// === Function Prototypes ===
void moveServoCycle();
void moverevServoCycle();
void IRAM_ATTR countPulse1();
void IRAM_ATTR countPulse2();
void saveGearToEEPROM(int g);

// === Setup ===
void setup() {
  Serial.begin(115200);
  myServo1.attach(servopin1);
  myServo2.attach(servopin2);
  myServo1.write(90); // Neutral
  myServo2.write(90);
  pinMode(rpmPin1, INPUT_PULLDOWN);
  pinMode(rpmPin2, INPUT_PULLDOWN);
  pinMode(relay, OUTPUT);
  //digitalWrite(relay, LOW);
  // EEPROM initialization
  EEPROM.begin(EEPROM_SIZE);
  gear = EEPROM.read(GEAR_ADDR);
  Serial.print("Stored Gear: ");
  Serial.println(gear);
  attachInterrupt(digitalPinToInterrupt(rpmPin1), countPulse1, RISING);
  attachInterrupt(digitalPinToInterrupt(rpmPin2), countPulse2, RISING);
  Serial.println("System Ready");
}

// === Main Loop ===
void loop() {
  unsigned long now = micros();
  if (now - lastMicros >= interval) {
    lastMicros = now;
    noInterrupts();
    int count = pulseCount;
    int count1 = pulseCount1;
    pulseCount = 0;
    pulseCount1 = 0;
    interrupts();
    float rpm = (count * 60.0) / pulsesPerRevolution;
    float rpm1 = (count1 * 60.0) / pulsesPerRevolution;
    int tcount = counter1-counter2;
    saveGearToEEPROM(tcount);
    Serial.print("RPM1: ");
    Serial.println(rpm);
    Serial.print("RPM2: ");
    Serial.println(rpm1);
    Serial.print("gear position: ");
    Serial.println(gear);
    Serial.print("counter1: ");
    Serial.println(counter1);
    Serial.print("counter2: ");
    Serial.println(counter2);
    // Example trigger logic
    if ((rpm > 2000) && !servoTriggered) {
      moveServoCycle();
      servoTriggered = true;
    }
    else if ((rpm<1000 && running)) {
      moverevServoCycle();
      //ESP.restart(); // Reboot the ESP32
    }
    else if ((rpm > 1000) && (rpm < 2000)){
      servoTriggered = false;
      running = true;
    }
    //ESP.restart();
  }
}

// === Interrupt Service Routines ===
void IRAM_ATTR countPulse1() {
  unsigned long now = micros();
  if (now - lastPulseTime1 > debounceMicros1) {
    pulseCount++;
    lastPulseTime1 = now;
  }
}

void IRAM_ATTR countPulse2() {
  unsigned long now = micros();
  if (now - lastPulseTime2 > debounceMicros2) {
    pulseCount1++;
    lastPulseTime2= now;
  }
}

// === Save gear to EEPROM ===
void saveGearToEEPROM(int g) {
  if (EEPROM.read(GEAR_ADDR) != g) {
    EEPROM.write(GEAR_ADDR, g);
    EEPROM.commit();
    Serial.print("Gear saved: ");
    Serial.println(g);
  }
}

// === Servo + Relay Action Functions ===
void moveServoCycle() {
  Serial.println("Activating moveServoCycle");
  myServo1.attach(servopin1);
  digitalWrite(relay, HIGH); // Turn on relay
  myServo1.write(180);
  myServo2.write(180);
  delay(700); // Adjust timing if needed
  myServo1.write(0);
  myServo2.write(0);
  delay(700);
  myServo1.write(90);
  myServo2.write(90);
  digitalWrite(relay, LOW); // Turn off relay
  counter1++;
  myServo1.release();
  ESP.restart(); // Reboot the ESP32
  running = true;
}

void moverevServoCycle() {
  Serial.println("Activating moverevServoCycle");
  myServo1.attach(servopin1);
  digitalWrite(relay, HIGH); // Turn on relay
  myServo1.write(0);
  myServo2.write(0);
  delay(700);
  myServo1.write(180);
  myServo2.write(180);
  delay(700);
  myServo1.write(90);
  myServo2.write(90);
  digitalWrite(relay, LOW); // Turn off relay
  counter2++;
  myServo1.release();
  ESP.restart(); // Reboot the ESP32
}
