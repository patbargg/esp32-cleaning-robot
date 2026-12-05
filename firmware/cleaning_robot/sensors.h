#pragma once
#include <Wire.h>
#include <Preferences.h>
#include "pins.h"

const unsigned long SONAR_PERIOD_MS = 60;
const unsigned long SONAR_MAX_US = 25000;

volatile unsigned long echoStartUs = 0, echoUs = 0;
volatile bool echoReady = false;
unsigned long pingMs = 0, lastEchoMs = 0;
int sonarHistory[3] = {-1, -1, -1};
int distanceCm = -1;
bool sonarOk = false;

void IRAM_ATTR onEcho() {
  if (digitalRead(PIN_ECHO)) {
    echoStartUs = micros();
  } else if (echoStartUs) {
    echoUs = micros() - echoStartUs;
    echoStartUs = 0;
    echoReady = true;
  }
}

int median3(int a, int b, int c) {
  if (a > b) { int t = a; a = b; b = t; }
  if (b > c) { int t = b; b = c; c = t; }
  return a > b ? a : b;
}

void pushDistance(int cm) {
  sonarHistory[0] = sonarHistory[1];
  sonarHistory[1] = sonarHistory[2];
  sonarHistory[2] = cm;
  int v[3];
  for (int i = 0; i < 3; i++) v[i] = sonarHistory[i] < 0 ? 9999 : sonarHistory[i];
  int m = median3(v[0], v[1], v[2]);
  distanceCm = m >= 9999 ? -1 : m;
}

void updateSonar() {
  unsigned long t = millis();
  if (echoReady) {
    noInterrupts();
    unsigned long us = echoUs;
    echoReady = false;
    interrupts();
    sonarOk = true;
    lastEchoMs = t;
    pushDistance(us > SONAR_MAX_US ? -1 : (int)(us / 58));
  }
  if (t - pingMs < SONAR_PERIOD_MS) return;
  if (pingMs && !echoReady && echoStartUs == 0 && t - lastEchoMs > 500) sonarOk = false;
  if (echoStartUs && micros() - echoStartUs > 40000) echoStartUs = 0;
  pingMs = t;
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
}

Preferences sensorPrefs;
float batteryCal = 1.0f;
float batteryV = 0;

float readBatteryRaw() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATTERY);
  return sum / 16.0f / 1000.0f * BATTERY_DIVIDER;
}

void updateBattery() {
  static unsigned long last = 0;
  if (millis() - last < 200) return;
  last = millis();
  float v = readBatteryRaw() * batteryCal;
  batteryV = (batteryV < 0.5f || fabsf(v - batteryV) > 1.0f) ? v : batteryV * 0.9f + v * 0.1f;
}

bool calibrateBattery(float measured) {
  float raw = readBatteryRaw();
  if (raw < 3.0f || measured < 5.0f || measured > 9.0f) return false;
  float k = measured / raw;
  if (k < 0.6f || k > 1.6f) return false;
  batteryCal = k;
  batteryV = measured;
  sensorPrefs.putFloat("batCal", batteryCal);
  return true;
}

const char *batteryState(float v) {
  if (v < 1.0f) return "no reading";
  if (v < 6.4f) return "empty";
  if (v < 7.0f) return "low";
  return "ok";
}

int batteryPercent(float v) {
  if (v < 1.0f) return -1;
  const float cell[] = {3.20f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
  const int level[] = {0, 8, 18, 38, 58, 72, 84, 94, 100};
  float c = v / 2.0f;
  if (c <= cell[0]) return 0;
  for (int i = 1; i < 9; i++)
    if (c < cell[i])
      return level[i - 1] + (int)((c - cell[i - 1]) / (cell[i] - cell[i - 1]) * (level[i] - level[i - 1]));
  return 100;
}

const uint8_t MPU_ADDR = 0x68;
const float GYRO_LSB = 65.5f;
const float ACCEL_LSB = 4096.0f;
const int GYRO_CAL_SAMPLES = 200;

bool imuOk = false;
unsigned long imuReadMs = 0, imuRetryMs = 0;
float gyroZ = 0, gyroBias = 0;
float heading = 0;
float ax = 0, ay = 0, az = 1;
float axAvg = 0, ayAvg = 0;
float bumpThreshold = 0.5f;
int bumps = 0;
unsigned long lastBumpMs = 0;
float lastBumpForce = 0;
bool tilted = false;
int calSamplesLeft = 0;
float calSum = 0;

bool mpuWrite(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

bool mpuBegin() {
  if (!mpuWrite(0x6B, 0x01)) return false;
  mpuWrite(0x1A, 0x03);
  mpuWrite(0x1B, 0x08);
  mpuWrite(0x1C, 0x10);
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, (uint8_t)1);
  uint8_t who = Wire.available() ? Wire.read() : 0;
  return who == 0x68 || who == 0x70 || who == 0x72 || who == 0x98;
}

void calibrateGyro() {
  calSamplesLeft = GYRO_CAL_SAMPLES;
  calSum = 0;
}

bool gyroCalibrating() { return calSamplesLeft > 0; }

void updateImu() {
  unsigned long t = millis();
  if (!imuOk) {
    if (t - imuRetryMs < 2000) return;
    imuRetryMs = t;
    imuOk = mpuBegin();
    if (imuOk) {
      imuReadMs = t;
      calibrateGyro();
    }
    return;
  }
  if (t - imuReadMs < 10) return;
  float dt = (t - imuReadMs) / 1000.0f;
  imuReadMs = t;

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(MPU_ADDR, (uint8_t)14) != 14) {
    imuOk = false;
    return;
  }
  int16_t d[7];
  for (int i = 0; i < 7; i++) d[i] = (Wire.read() << 8) | Wire.read();
  ax = d[0] / ACCEL_LSB;
  ay = d[1] / ACCEL_LSB;
  az = d[2] / ACCEL_LSB;
  float gz = d[6] / GYRO_LSB;

  if (calSamplesLeft > 0) {
    calSum += gz;
    if (--calSamplesLeft == 0) {
      gyroBias = calSum / GYRO_CAL_SAMPLES;
      heading = 0;
    }
    gyroZ = 0;
    return;
  }

  gyroZ = gz - gyroBias;
  if (fabsf(gyroZ) > 0.3f) heading += gyroZ * dt;
  if (heading > 180) heading -= 360;
  else if (heading < -180) heading += 360;

  float dx = ax - axAvg, dy = ay - ayAvg;
  float force = sqrtf(dx * dx + dy * dy);
  axAvg += dx * 0.05f;
  ayAvg += dy * 0.05f;
  if (force > bumpThreshold && t - lastBumpMs > 300) {
    bumps++;
    lastBumpMs = t;
    lastBumpForce = force;
  }
  tilted = fabsf(az) < 0.85f;
}

void setupSensors() {
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ECHO), onEcho, CHANGE);
  analogSetPinAttenuation(PIN_BATTERY, ADC_11db);

  sensorPrefs.begin("sensors", false);
  batteryCal = sensorPrefs.getFloat("batCal", 1.0f);
  bumpThreshold = sensorPrefs.getFloat("bump", 0.5f);

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.setTimeOut(20);
  imuOk = mpuBegin();
  if (imuOk) {
    imuReadMs = millis();
    calibrateGyro();
  }
  imuRetryMs = millis();
}

void setBumpThreshold(float g) {
  bumpThreshold = constrain(g, 0.2f, 2.0f);
  sensorPrefs.putFloat("bump", bumpThreshold);
}

void updateSensors() {
  updateSonar();
  updateBattery();
  updateImu();
}
