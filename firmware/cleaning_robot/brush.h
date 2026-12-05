#pragma once
#include "pins.h"
#include "diag.h"
#include "wheels.h"

const int BRUSH_PWM_FREQ = 1000;
const int BRUSH_START = 50;
const int BRUSH_KICK = 153;
const unsigned long BRUSH_KICK_MS = 250;
const int BRUSH_MAX_PERCENT = 35;
const int BRUSH_MAX = BRUSH_MAX_PERCENT * 255 / 100;

int brushPwm = 0, brushTarget = 0;
unsigned long brushStopAt = 0, brushRampMs = 0, brushKickUntil = 0;
String brushAction = "idle";

bool brushOn() { return brushTarget > 0; }

void stopBrush() {
  brushPwm = brushTarget = 0;
  ledcWrite(PIN_BRUSH, 0);
  diagPwmBrush = 0;
  brushStopAt = 0;
  brushAction = "idle";
}

void setupBrush() {
  ledcAttach(PIN_BRUSH, BRUSH_PWM_FREQ, 8);
  stopBrush();
}

void runBrush(int percent, unsigned long ms) {
  percent = constrain(percent, 0, BRUSH_MAX_PERCENT);
  if (percent == 0) {
    stopBrush();
    return;
  }
  int target = percent * 255 / 100;
  brushStopAt = millis() + ms;
  if (target != brushTarget) {
    brushTarget = target;
    brushAction = "on " + String(percent) + "%";
    diagAction("brush " + String(percent) + "%");
  }
}

void writeBrush(int pwm) {
  brushPwm = pwm;
  ledcWrite(PIN_BRUSH, pwm);
  diagPwmBrush = pwm;
}

void updateBrush() {
  unsigned long t = millis();
  if (brushStopAt && (long)(t - brushStopAt) >= 0) stopBrush();

  int target = min(brushTarget, BRUSH_MAX);
  if (brushPwm == target || t - brushRampMs < 10) return;
  if (brushPwm < target && wheelsStarting()) return;

  if (brushPwm == 0 && target > 0 && !targetL && !targetR) {
    writeBrush(BRUSH_KICK);
    brushKickUntil = t + BRUSH_KICK_MS;
    brushRampMs = t;
    return;
  }
  if (brushKickUntil && (long)(t - brushKickUntil) < 0) return;
  brushKickUntil = 0;
  brushRampMs = t;

  if (target == 0) writeBrush(0);
  else if (brushPwm > target) writeBrush(target);
  else if (brushPwm < BRUSH_START) writeBrush(min(target, BRUSH_START));
  else writeBrush(min(target, brushPwm + 1));
}
