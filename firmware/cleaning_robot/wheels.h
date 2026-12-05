#pragma once
#include <Preferences.h>
#include "pins.h"
#include "diag.h"

const bool RIGHT_ON_CHANNEL_A = true;
const bool INVERT_LEFT = false;
const bool INVERT_RIGHT = true;

const int PWM_FREQ = 1000;
const int PWM_BITS = 8;

const int RAMP_START = 60;
const int RAMP_STEP = 6;
const int RAMP_DOWN = 15;
const int KICK_PWM = 140;
const unsigned long KICK_MS = 400;
const unsigned long BRAKE_MS = 300;

const int MIN_DRIVE_PWM = 110;
const unsigned long CONTROL_TIMEOUT_MS = 1000;

const int LIMIT_DRIVE_WITH_BRUSH = 140;
const int LIMIT_SPIN_WITH_BRUSH = 128;

bool brushOn();

int wheelL = 0, wheelR = 0;
int targetL = 0, targetR = 0;
unsigned long wheelStartMs = 0, wheelRampMs = 0, wheelsStopAt = 0;
unsigned long kickMs = KICK_MS;
bool smoothStop = false;
int controlDropouts = 0;
int trimPct = 0;
String wheelAction = "idle";

bool braking = false;
unsigned long brakeSince = 0;

Preferences wheelPrefs;

void loadTrim() {
  wheelPrefs.begin("wheels", false);
  trimPct = constrain(wheelPrefs.getInt("trim", 0), -25, 25);
}

void setTrim(int t) {
  trimPct = constrain(t, -25, 25);
  wheelPrefs.putInt("trim", trimPct);
}

int wheelLimit() {
  if (!brushOn()) return 255;
  return ((long)targetL * targetR < 0) ? LIMIT_SPIN_WITH_BRUSH : LIMIT_DRIVE_WITH_BRUSH;
}

void setMotor(int en, int inA, int inB, bool invert, int speed) {
  if (invert) speed = -speed;
  if (speed == 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, HIGH);
    ledcWrite(en, 255);
    braking = true;
    return;
  }
  digitalWrite(inA, speed > 0 ? HIGH : LOW);
  digitalWrite(inB, speed > 0 ? LOW : HIGH);
  ledcWrite(en, abs(speed));
}

void driveRaw(int left, int right) {
  if (trimPct > 0) right = (long)right * (100 + trimPct) / 100;
  else if (trimPct < 0) left = (long)left * (100 - trimPct) / 100;
  int m = max(abs(left), abs(right));
  if (m > 255) {
    left = (long)left * 255 / m;
    right = (long)right * 255 / m;
  }

  int a = RIGHT_ON_CHANNEL_A ? right : left;
  int b = RIGHT_ON_CHANNEL_A ? left : right;
  setMotor(PIN_ENA, PIN_IN1, PIN_IN2, RIGHT_ON_CHANNEL_A ? INVERT_RIGHT : INVERT_LEFT, a);
  setMotor(PIN_ENB, PIN_IN3, PIN_IN4, RIGHT_ON_CHANNEL_A ? INVERT_LEFT : INVERT_RIGHT, b);
  diagPwmLeft = left;
  diagPwmRight = right;
}

void driveSmooth(int left, int right) {
  if ((long)wheelL * left < 0) wheelL = 0;
  if ((long)wheelR * right < 0) wheelR = 0;
  targetL = left;
  targetR = right;
  wheelStartMs = millis();
  wheelRampMs = 0;
  driveRaw(wheelL, wheelR);
}

int rampStep(int now, int target, bool kick, int limit) {
  if (target == 0) {
    if (!smoothStop) return 0;
    int a = abs(now) - RAMP_DOWN;
    if (a < RAMP_START) return 0;
    return now > 0 ? a : -a;
  }
  int sign = target > 0 ? 1 : -1;
  int goal = abs(target);
  if (kick && goal < KICK_PWM) goal = KICK_PWM;
  goal = min(goal, limit);
  int a = ((long)now * sign > 0) ? abs(now) : 0;
  if (a < RAMP_START) a = RAMP_START;
  else if (a < goal) a = min(goal, a + RAMP_STEP);
  else if (a > goal) a = max(goal, a - RAMP_STEP);
  return sign * a;
}

bool wheelsStarting() {
  if (!targetL && !targetR) return false;
  if (smoothStop) return millis() - wheelStartMs < kickMs + 150;
  int lim = wheelLimit();
  return millis() - wheelStartMs < kickMs ||
         abs(wheelL) < min(abs(targetL), lim) ||
         abs(wheelR) < min(abs(targetR), lim);
}

void stopWheels() {
  wheelL = wheelR = targetL = targetR = 0;
  driveRaw(0, 0);
  wheelsStopAt = 0;
  wheelAction = "idle";
  diagAction(wheelAction);
}

void setupWheels() {
  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);
  ledcAttach(PIN_ENA, PWM_FREQ, PWM_BITS);
  ledcAttach(PIN_ENB, PWM_FREQ, PWM_BITS);
  loadTrim();
  stopWheels();
}

bool timedDrive(const String &cmd, int percent, unsigned long ms) {
  smoothStop = false;
  kickMs = KICK_MS;
  int v = constrain(percent, 0, 100) * 255 / 100;
  if (cmd == "forward")    driveSmooth(v, v);
  else if (cmd == "back")  driveSmooth(-v, -v);
  else if (cmd == "left")  driveSmooth(-v, v);
  else if (cmd == "right") driveSmooth(v, -v);
  else if (cmd == "L")     driveSmooth(v, 0);
  else if (cmd == "R")     driveSmooth(0, v);
  else {
    stopWheels();
    return cmd == "stop";
  }
  wheelAction = cmd + " " + String(percent) + "%";
  diagAction(wheelAction);
  wheelsStopAt = millis() + ms;
  return true;
}

void setWheelTarget(int left, int right) {
  if (!left && !right) {
    if (targetL || targetR) {
      targetL = targetR = 0;
      wheelsStopAt = 0;
    }
    return;
  }
  bool start = (!targetL && left) || (!targetR && right) ||
               (long)targetL * left < 0 || (long)targetR * right < 0;
  if ((long)wheelL * left < 0) wheelL = 0;
  if ((long)wheelR * right < 0) wheelR = 0;
  targetL = left;
  targetR = right;
  if (start) {
    wheelStartMs = millis();
    wheelRampMs = 0;
  }
  wheelsStopAt = millis() + CONTROL_TIMEOUT_MS;
}

int percentToPwm(int p) {
  if (p == 0) return 0;
  int a = MIN_DRIVE_PWM + (long)abs(p) * (255 - MIN_DRIVE_PWM) / 100;
  return p > 0 ? a : -a;
}

int stickCurve(int x) { return (x + x * abs(x) / 100) / 2; }

void joystickDrive(int throttle, int turn, int maxPercent) {
  smoothStop = true;
  kickMs = 200;
  throttle = constrain(throttle, -100, 100);
  turn = constrain(turn, -100, 100);
  maxPercent = constrain(maxPercent, 20, 100);
  if (abs(throttle) < 6) throttle = 0;
  if (abs(turn) < 6) turn = 0;

  throttle = stickCurve(throttle);
  turn = stickCurve(turn);
  int l = throttle + turn, r = throttle - turn;
  int m = max(abs(l), abs(r));
  if (m > 100) {
    l = l * 100 / m;
    r = r * 100 / m;
  }
  int L = percentToPwm(l * maxPercent / 100);
  int R = percentToPwm(r * maxPercent / 100);
  setWheelTarget(L, R);

  String a = (L || R) ? "drive " + String(throttle) + "%, turn " + String(turn) + "%" : String("idle");
  if (a != wheelAction) {
    wheelAction = a;
    diagAction(a);
  }
}

void releaseBrake() {
  ledcWrite(PIN_ENA, 0);
  ledcWrite(PIN_ENB, 0);
  digitalWrite(PIN_IN1, LOW);
  digitalWrite(PIN_IN2, LOW);
  digitalWrite(PIN_IN3, LOW);
  digitalWrite(PIN_IN4, LOW);
  braking = false;
  brakeSince = 0;
}

void updateWheels() {
  unsigned long t = millis();
  if ((targetL || targetR || wheelL || wheelR) && t - wheelRampMs >= 10) {
    wheelRampMs = t;
    bool kick = t - wheelStartMs < kickMs;
    int lim = wheelLimit();
    int l = rampStep(wheelL, targetL, kick, lim);
    int r = rampStep(wheelR, targetR, kick, lim);
    if (l != wheelL || r != wheelR) {
      wheelL = l;
      wheelR = r;
      driveRaw(l, r);
    }
  }

  if (wheelsStopAt && (long)(t - wheelsStopAt) >= 0) {
    if (smoothStop) controlDropouts++;
    stopWheels();
  }

  if (braking && !wheelL && !wheelR && !targetL && !targetR) {
    if (!brakeSince) brakeSince = t;
    else if (t - brakeSince >= BRAKE_MS) releaseBrake();
  } else {
    brakeSince = 0;
  }
}
