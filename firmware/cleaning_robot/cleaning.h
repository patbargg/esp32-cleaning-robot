#pragma once
#include "wheels.h"
#include "brush.h"
#include "sensors.h"

enum CleanState { CLEAN_OFF, CLEAN_START, CLEAN_STRAIGHT, CLEAN_BACKUP, CLEAN_TURN, CLEAN_SHIFT, CLEAN_PAUSE };
const char *CLEAN_STATE_NAMES[] = {"off", "starting", "driving", "backing up", "turning", "shifting", "pause"};

const int CLEAN_SPEED = 130;
const int CLEAN_SLOW = 118;
const int CLEAN_TURN_PWM = 128;
const int CLEAN_BRUSH_PERCENT = 35;
const int OBSTACLE_CM = 15;
const int SLOW_DOWN_CM = 35;
const unsigned long MAX_ROW_MS = 20000;
const unsigned long MAX_TURN_MS = 5000;
const unsigned long SHIFT_MS = 700;
const unsigned long SHORT_ROW_MS = 1500;
const unsigned long BOUNCE_MODE_MS = 30000;

CleanState cleanState = CLEAN_OFF;
unsigned long cleanStartMs = 0, cleanLimitMs = 0, stateSinceMs = 0, cleanTickMs = 0;
String cleanEndReason = "";
int obstacles = 0;

float holdHeading = 0;
float rowHeading = 0;
int gyroSign = -1;
int rowSide = 1;
int shortRows = 0;
unsigned long rowLengthMs = 0;
unsigned long bounceUntilMs = 0;

int turnDir = 1;
float turnAngle = 90, turnStartHeading = 0;
bool shiftAfterTurn = false;
bool randomTurn = false;

unsigned long backupUntilMs = 0, pauseUntilMs = 0;
void (*afterPause)() = nullptr;
int bumpsSeen = 0;
unsigned long tiltedSinceMs = 0;

bool bouncing() { return millis() < bounceUntilMs; }

float angleDiff(float a, float b) {
  float d = a - b;
  while (d > 180) d -= 360;
  while (d <= -180) d += 360;
  return d;
}

void setState(CleanState s) {
  cleanState = s;
  stateSinceMs = millis();
}

bool isCleaning() { return cleanState != CLEAN_OFF; }

void stopCleaning(const String &reason) {
  if (cleanState == CLEAN_OFF) return;
  cleanState = CLEAN_OFF;
  cleanEndReason = reason;
  stopWheels();
  stopBrush();
  diagAction("cleaning: " + reason);
}

void pauseThen(unsigned long ms, void (*next)()) {
  setWheelTarget(0, 0);
  pauseUntilMs = millis() + ms;
  afterPause = next;
  setState(CLEAN_PAUSE);
}

void driveStraight(float h) {
  holdHeading = h;
  setState(CLEAN_STRAIGHT);
}

void startTurn(int dir, float angle, bool shift, bool keepHeading) {
  turnDir = dir;
  turnAngle = angle;
  turnStartHeading = heading;
  shiftAfterTurn = shift;
  randomTurn = keepHeading;
  setState(CLEAN_TURN);
}

void backUp(unsigned long ms) {
  backupUntilMs = millis() + ms;
  setState(CLEAN_BACKUP);
}

void finishUTurn() { startTurn(rowSide, 90, false, false); }

void startShift() {
  holdHeading = heading;
  setState(CLEAN_SHIFT);
}

void newRandomRow() {
  rowHeading = heading;
  driveStraight(rowHeading);
}

void newReverseRow() {
  rowHeading = angleDiff(rowHeading + 180, 0);
  driveStraight(rowHeading);
}

void afterObstacle() {
  obstacles++;
  if (!bouncing()) {
    shortRows = rowLengthMs < SHORT_ROW_MS ? shortRows + 1 : 0;
    if (shortRows >= 3) {
      shortRows = 0;
      bounceUntilMs = millis() + BOUNCE_MODE_MS;
    }
  }
  if (bouncing()) startTurn(random(2) ? 1 : -1, random(100, 171), false, true);
  else startTurn(rowSide, 90, true, false);
}

bool newBump() {
  bool hit = bumps != bumpsSeen;
  bumpsSeen = bumps;
  return hit && millis() - stateSinceMs > 400;
}

bool sonarObstacle() { return sonarOk && distanceCm >= 0 && distanceCm < OBSTACLE_CM; }
bool sonarNear() { return sonarOk && distanceCm >= 0 && distanceCm < SLOW_DOWN_CM; }

void steer(int base) {
  float e = angleDiff(heading, holdHeading);
  int c = constrain((int)(-2.0f * e * gyroSign), -15, 15);
  setWheelTarget(base + c, base - c);
}

String startCleaning(int minutes) {
  if (!imuOk) return "Gyro not responding";
  if (tilted) return "Robot is tilted";
  cleanLimitMs = (unsigned long)constrain(minutes, 1, 60) * 60000UL;
  cleanStartMs = millis();
  cleanEndReason = "";
  obstacles = 0;
  shortRows = 0;
  bounceUntilMs = 0;
  rowSide = 1;
  bumpsSeen = bumps;
  tiltedSinceMs = 0;
  stopWheels();
  runBrush(CLEAN_BRUSH_PERCENT, 3000);
  setState(CLEAN_START);
  diagAction("cleaning: start " + String(minutes) + " min");
  return "Cleaning started";
}

String cleaningStatus() {
  if (cleanState == CLEAN_OFF) return cleanEndReason.length() ? "finished: " + cleanEndReason : "off";
  return String(bouncing() ? "bounce" : "rows") + " · " + CLEAN_STATE_NAMES[cleanState];
}

unsigned long cleaningSeconds() { return isCleaning() ? (millis() - cleanStartMs) / 1000 : 0; }

void updateCleaning() {
  if (cleanState == CLEAN_OFF) return;
  unsigned long t = millis();
  if (t - cleanTickMs < 20) return;
  cleanTickMs = t;
  smoothStop = true;
  kickMs = 300;
  runBrush(CLEAN_BRUSH_PERCENT, 3000);

  if (t - cleanStartMs >= cleanLimitMs) { stopCleaning("time is up"); return; }
  if (!imuOk) { stopCleaning("gyro lost"); return; }
  if (tilted) {
    if (!tiltedSinceMs) tiltedSinceMs = t;
    else if (t - tiltedSinceMs > 500) { stopCleaning("robot lifted"); return; }
  } else {
    tiltedSinceMs = 0;
  }

  bool bump = newBump();
  unsigned long inState = t - stateSinceMs;

  switch (cleanState) {
    case CLEAN_START:
      setWheelTarget(0, 0);
      if (inState > 800) newRandomRow();
      break;

    case CLEAN_STRAIGHT:
      if (bump) {
        rowLengthMs = inState;
        backUp(500);
      } else if (sonarObstacle() || inState > MAX_ROW_MS) {
        rowLengthMs = inState;
        backUp(200);
      } else {
        steer(sonarNear() ? CLEAN_SLOW : CLEAN_SPEED);
      }
      break;

    case CLEAN_BACKUP:
      if ((long)(t - backupUntilMs) >= 0) pauseThen(200, afterObstacle);
      else setWheelTarget(-CLEAN_SPEED, -CLEAN_SPEED);
      break;

    case CLEAN_PAUSE:
      setWheelTarget(0, 0);
      if ((long)(t - pauseUntilMs) >= 0 && afterPause) {
        void (*next)() = afterPause;
        afterPause = nullptr;
        next();
      }
      break;

    case CLEAN_TURN: {
      float d = angleDiff(heading, turnStartHeading);
      if (inState > 250 && fabsf(d) > 10) gyroSign = (d > 0 ? 1 : -1) * turnDir;
      if (fabsf(d) >= turnAngle - 8) {
        if (shiftAfterTurn) {
          pauseThen(150, startShift);
        } else if (randomTurn) {
          pauseThen(150, newRandomRow);
        } else {
          rowSide = -rowSide;
          pauseThen(150, newReverseRow);
        }
      } else if (inState > MAX_TURN_MS) {
        turnDir = -turnDir;
        rowSide = turnDir;
        rowLengthMs = 0;
        backUp(400);
      } else {
        setWheelTarget(turnDir * CLEAN_TURN_PWM, -turnDir * CLEAN_TURN_PWM);
      }
      break;
    }

    case CLEAN_SHIFT:
      if (bump || sonarObstacle() || inState > SHIFT_MS) pauseThen(150, finishUTurn);
      else steer(CLEAN_SLOW);
      break;

    default:
      break;
  }
}
