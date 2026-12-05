#pragma once
#include <Preferences.h>
#include <esp_system.h>

RTC_NOINIT_ATTR uint32_t diagMagic;
RTC_NOINIT_ATTR char diagLastAction[40];
RTC_NOINIT_ATTR uint32_t diagActionMs;
RTC_NOINIT_ATTR int16_t diagPwmBrush, diagPwmLeft, diagPwmRight;

const uint32_t DIAG_MAGIC = 0x524F424F;
const char *DIAG_OTA = "ota update";

Preferences diagPrefs;
String diagLog;
String bootReason;

const char *resetReasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "power on";
    case ESP_RST_BROWNOUT:  return "brownout";
    case ESP_RST_PANIC:     return "panic";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "watchdog";
    case ESP_RST_SW:        return "software restart";
    case ESP_RST_EXT:       return "reset button";
    case ESP_RST_DEEPSLEEP: return "deep sleep wake-up";
    default:                return "unknown";
  }
}

void diagAction(const String &what) {
  diagMagic = DIAG_MAGIC;
  snprintf(diagLastAction, sizeof(diagLastAction), "%s", what.c_str());
  diagActionMs = millis();
}

int pct(int pwm) { return abs(pwm) * 100 / 255; }

void diagBegin() {
  esp_reset_reason_t r = esp_reset_reason();
  String reason = resetReasonName(r);
  String last = "n/a";
  if (diagMagic == DIAG_MAGIC && r != ESP_RST_POWERON) {
    last = String(diagLastAction) + " at " + String(diagActionMs / 1000.0f, 1) + " s";
    if (r == ESP_RST_SW && strcmp(diagLastAction, DIAG_OTA) != 0)
      reason = "software restart without update, probably a voltage drop";
    last += ", brush " + String(pct(diagPwmBrush)) + "%, left " + String(pct(diagPwmLeft)) +
            "%, right " + String(pct(diagPwmRight)) + "%";
  }
  bootReason = reason + "; last action: " + last;

  diagPrefs.begin("diag", false);
  uint32_t n = diagPrefs.getUInt("n", 0) + 1;
  diagPrefs.putUInt("n", n);
  String log = "#" + String(n) + ": " + bootReason + "\n" + diagPrefs.getString("log", "");
  int pos = 0;
  for (int i = 0; i < 12 && pos >= 0; i++) {
    pos = log.indexOf('\n', pos);
    if (pos >= 0) pos++;
  }
  if (pos > 0) log = log.substring(0, pos);
  diagPrefs.putString("log", log);
  diagLog = log;

  diagMagic = DIAG_MAGIC;
  snprintf(diagLastAction, sizeof(diagLastAction), "idle");
  diagActionMs = 0;
  diagPwmBrush = diagPwmLeft = diagPwmRight = 0;
}

void diagClear() {
  diagPrefs.putUInt("n", 0);
  diagPrefs.putString("log", "");
  diagLog = "";
}
