// 1. LIBRARIES & SETTINGS
#include <Wire.h>
#include "MAX30105.h"
#include "spo2_algorithm.h"
MAX30105 sensor;

const int PUMP_PIN = 2, PUMP_ON = HIGH, PUMP_OFF = LOW;
const bool PUMP_ENABLED = false;
const long FINGER_THRESHOLD = 50000;

// 2. DATA & STATE VARIABLES
uint32_t red[100], ir[100];
int samples = 0, position = 0, count = 0;
int32_t BPM = 0, SpO2 = 0;
int8_t validBPM = 0, validSpO2 = 0;
float rates[5] = {0}, averageBPM = 0;
bool bpmOK = false, oxygenOK = false, lowBPM = false, lowOxygen = false;
bool triggered = false, cycleActive = false, pumpOn = false;
unsigned long lastSample = 0, lastPrint = 0, lastBPM = 0, lastOxygen = 0;
unsigned long bpmStart = 0, oxygenStart = 0, cycleStart = 0;

// 3. PUMP SCHEDULE (130-min cycle)
void updatePump() {
  unsigned long t = millis() - cycleStart, M = 60000UL;
  if (cycleActive && t >= 130UL * M) cycleActive = false;
  bool onTime = cycleActive && (t < 5*M || (t >= 8*M && t < 10*M) || (t >= 30*M && t < 31*M) || (t >= 60*M && t < 63*M) || (t >= 120*M && t < 123*M));
  pumpOn = PUMP_ENABLED && onTime;
  digitalWrite(PUMP_PIN, pumpOn ? PUMP_ON : PUMP_OFF);
}

// 4. CLEAR BAD OR MISSING DATA
void clearBPM(bool wipeAvg) {
  bpmOK = lowBPM = false;
  if (wipeAvg) { averageBPM = count = position = 0; }
}
void clearOxygen() { oxygenOK = lowOxygen = false; }
void clearAll() { samples = 0; clearBPM(true); clearOxygen(); }

// 5. CHECK VITALS & TRIGGER
void checkReadings() {
  unsigned long now = millis();
  if (validBPM && BPM > 0) {
    bpmOK = true; lastBPM = now;
    rates[position] = BPM; position = (position + 1) % 5;
    if (count < 5) count++;
    float total = 0;
    for (int j = 0; j < count; j++) total += rates[j];
    averageBPM = total / count;
    if (count == 5 && averageBPM < 60) { if (!lowBPM) bpmStart = now; lowBPM = true; }
    else lowBPM = false;
  } else clearBPM(false);

  if (validSpO2 && SpO2 > 0 && SpO2 <= 100) {
    oxygenOK = true; lastOxygen = now;
    if (SpO2 < 85) { if (!lowOxygen) oxygenStart = now; lowOxygen = true; }
    else lowOxygen = false;
  } else clearOxygen();

  if (!triggered && bpmOK && oxygenOK && lowBPM && lowOxygen && (now - bpmStart >= 20000UL) && (now - oxygenStart >= 180000UL)) {
    triggered = cycleActive = true; cycleStart = now;
    Serial.println("TEST TRIGGERED: schedule started.");
  }
}

// 6. START SENSOR
void setup() {
  digitalWrite(PUMP_PIN, PUMP_OFF); pinMode(PUMP_PIN, OUTPUT);
  Serial.begin(115200); Wire.begin();
  if (!sensor.begin(Wire, I2C_SPEED_STANDARD)) { Serial.println("Sensor not found."); while (1) delay(1000); }
  sensor.setup(60, 4, 2, 100, 411, 4096); // 100Hz / 4 = 25Hz
  sensor.setPulseAmplitudeRed(0x1F); sensor.setPulseAmplitudeIR(0x1F); sensor.setPulseAmplitudeGreen(0);
  lastSample = millis();
  Serial.println("First calculation takes about 4 seconds.");
}

// 7. MAIN LOOP & DISPLAY
void loop() {
  updatePump();
  if (millis() - lastSample > 500UL) clearAll();
  if (count > 0 && millis() - lastBPM > 2000UL) clearBPM(true);
  if (oxygenOK && millis() - lastOxygen > 2000UL) clearOxygen();

  sensor.check();
  while (sensor.available()) {
    updatePump();
    uint32_t r = sensor.getFIFORed(), i = sensor.getFIFOIR();
    sensor.nextSample(); lastSample = millis();
    if (i < FINGER_THRESHOLD) { clearAll(); continue; }
    red[samples] = r; ir[samples] = i; samples++;
    if (samples == 100) {
      maxim_heart_rate_and_oxygen_saturation(ir, 100, red, &SpO2, &validSpO2, &BPM, &validBPM);
      checkReadings();
      for (int j = 25; j < 100; j++) { red[j - 25] = red[j]; ir[j - 25] = ir[j]; }
      samples = 75;
    }
  }
  updatePump();

  if (millis() - lastPrint >= 500UL) {
    Serial.print("Avg BPM: ");
    if (bpmOK) { Serial.print(averageBPM, 1); Serial.print(" ("); Serial.print(count); Serial.print("/5)"); }
    else Serial.print("--");
    Serial.print(" | SpO2: ");
    if (oxygenOK) { Serial.print(SpO2); Serial.print("%"); }A
    else Serial.print("--");
    Serial.print(" | Low BPM seconds: "); Serial.print(lowBPM ? (millis() - bpmStart) / 1000UL : 0UL);
    Serial.print(" | Low oxygen seconds: "); Serial.print(lowOxygen ? (millis() - oxygenStart) / 1000UL : 0UL);
    Serial.print(" | Pump: "); Serial.print(pumpOn ? "ON" : "OFF");
    Serial.print(" | Triggered: "); Serial.print(triggered ? "YES" : "NO");
    Serial.print(" | Cycle minutes: ");
    unsigned long elapsed = triggered ? (millis() - cycleStart) / 60000UL : 0UL;
    Serial.println(elapsed > 130UL ? 130UL : elapsed);
    lastPrint = millis();
  }
}


if (i < FINGER_THRESHOLD) { clearAll(); 
continue; 
}
