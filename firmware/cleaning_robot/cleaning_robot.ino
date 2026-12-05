#include <WiFi.h>
#include <esp_wifi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <WebServer.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

#include "pins.h"
#include "diag.h"
#include "wheels.h"
#include "brush.h"
#include "sensors.h"
#include "cleaning.h"
#include "web_page.h"

const char *HOSTNAME = "cleaning-robot";
const char *VERSION = "1.0.0";

WebServer server(80);
bool apMode = false;
volatile bool otaRunning = false;
volatile uint8_t disconnectReason = 0;

void outputsLow() {
  const int pins[] = {PIN_ENA, PIN_IN1, PIN_IN2, PIN_ENB, PIN_IN3, PIN_IN4, PIN_BRUSH, PIN_TRIG};
  for (int p : pins) {
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
}

const char *reasonText(uint8_t r) {
  switch (r) {
    case 0: return "no info";
    case 2: case 15: case 202: case 204: case 205: return "wrong password";
    case 17: return "WPA2/WPA3 mismatch";
    case 201: return "network not found";
    case 203: return "association refused";
    default: return "other";
  }
}

IPAddress localIp() { return apMode ? WiFi.softAPIP() : WiFi.localIP(); }

void startAccessPoint() {
  apMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("Access point \"%s\" at %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

void connectWiFi() {
  WiFi.setHostname(HOSTNAME);
  if (strlen(WIFI_SSID) == 0) {
    startAccessPoint();
    return;
  }

  WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t info) {
    disconnectReason = info.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 0, NULL, false);
  wifi_config_t cfg;
  esp_wifi_get_config(WIFI_IF_STA, &cfg);
  cfg.sta.disable_wpa3_compatible_mode = 1;
  esp_wifi_set_config(WIFI_IF_STA, &cfg);
  esp_wifi_connect();

  Serial.printf("Connecting to \"%s\"", WIFI_SSID);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) {
    delay(300);
    Serial.print(".");
    digitalWrite(PIN_LED, !digitalRead(PIN_LED));
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Connected, IP %s, RSSI %d dBm\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
    WiFi.setSleep(false);
    return;
  }
  Serial.printf("WiFi failed (%u: %s)\n", disconnectReason, reasonText(disconnectReason));
  WiFi.disconnect(true);
  startAccessPoint();
}

void setupOta() {
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    otaRunning = true;
    stopCleaning("firmware update");
    stopWheels();
    stopBrush();
    Serial.println("OTA start");
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    digitalWrite(PIN_LED, (done / 4096) % 2);
  });
  ArduinoOTA.onEnd([]() {
    diagAction(DIAG_OTA);
    Serial.println("OTA done");
  });
  ArduinoOTA.onError([](ota_error_t e) {
    otaRunning = false;
    Serial.printf("OTA error %u\n", e);
  });
  ArduinoOTA.begin();
}

String jsonString(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  s.replace("\n", " ");
  return "\"" + s + "\"";
}

String stateJson() {
  String s;
  s.reserve(560);
  s += "{\"dist\":" + String(distanceCm) + ",\"sonar\":" + String(sonarOk ? 1 : 0);
  s += ",\"vbat\":" + String(batteryV, 2) + ",\"batPct\":" + String(batteryPercent(batteryV));
  s += ",\"batCal\":" + String(batteryCal, 3);
  s += ",\"imu\":" + String(imuOk ? 1 : 0) + ",\"calibrating\":" + String(gyroCalibrating() ? 1 : 0);
  s += ",\"heading\":" + String(heading, 1) + ",\"gz\":" + String(gyroZ, 1);
  s += ",\"ax\":" + String(ax, 2) + ",\"ay\":" + String(ay, 2) + ",\"az\":" + String(az, 2);
  s += ",\"bumps\":" + String(bumps) + ",\"bumpForce\":" + String(lastBumpForce, 2);
  s += ",\"bumpThr\":" + String(bumpThreshold, 2) + ",\"tilted\":" + String(tilted ? 1 : 0);
  s += ",\"brush\":" + String(brushOn() ? 1 : 0) + ",\"brushPct\":" + String(brushPwm * 100 / 255);
  s += ",\"wl\":" + String(wheelL * 100 / 255) + ",\"wr\":" + String(wheelR * 100 / 255);
  s += ",\"trim\":" + String(trimPct) + ",\"dropouts\":" + String(controlDropouts);
  s += ",\"cleaning\":" + String(isCleaning() ? 1 : 0) + ",\"cleanStatus\":" + jsonString(cleaningStatus());
  s += ",\"cleanTime\":" + String(cleaningSeconds()) + ",\"cleanLimit\":" + String(cleanLimitMs / 1000);
  s += ",\"obstacles\":" + String(obstacles);
  s += ",\"rssi\":" + String(apMode ? 0 : WiFi.RSSI()) + ",\"uptime\":" + String(millis() / 1000) + "}";
  return s;
}

String infoJson() {
  return "{\"version\":" + jsonString(VERSION) +
         ",\"wifi\":" + jsonString(apMode ? String("access point ") + AP_SSID : String(WIFI_SSID)) +
         ",\"ip\":\"" + localIp().toString() + "\"" +
         ",\"heap\":" + String(ESP.getFreeHeap() / 1024) +
         ",\"boot\":" + jsonString(bootReason) + "}";
}

void sendText(int code, const String &text) { server.send(code, "text/plain; charset=utf-8", text); }

void handleControl() {
  if (server.hasArg("d") || server.hasArg("t")) {
    stopCleaning("manual control");
    int maxPct = server.hasArg("m") ? server.arg("m").toInt() : 70;
    joystickDrive(server.arg("d").toInt(), server.arg("t").toInt(), maxPct);
  }
  if (server.hasArg("b")) {
    if (server.arg("b") == "1") runBrush(BRUSH_MAX_PERCENT, 3000);
    else stopBrush();
  }
  server.send(200, "application/json", stateJson());
}

void handleClean() {
  if (server.hasArg("start")) {
    sendText(200, startCleaning(server.arg("start").toInt()));
  } else if (server.hasArg("stop")) {
    stopCleaning("stopped by user");
    sendText(200, "Cleaning stopped");
  } else {
    sendText(400, "use ?start=minutes or ?stop=1");
  }
}

void handleSettings() {
  String reply = "?";
  if (server.hasArg("trim")) {
    setTrim(server.arg("trim").toInt());
    reply = "Trim " + String(trimPct) + "% saved";
  } else if (server.hasArg("bump")) {
    setBumpThreshold(server.arg("bump").toFloat());
    reply = "Bump threshold " + String(bumpThreshold, 2) + " g saved";
  } else if (server.hasArg("battery")) {
    reply = calibrateBattery(server.arg("battery").toFloat()) ? "Battery calibration saved" : "Value out of range";
  } else if (server.hasArg("calibrate")) {
    calibrateGyro();
    reply = "Calibrating gyro, keep still for 2 s";
  } else if (server.hasArg("zero")) {
    heading = 0;
    reply = "Heading reset";
  }
  sendText(200, reply);
}

void handleDiag() {
  if (server.hasArg("clear")) diagClear();
  sendText(200, "Uptime " + String(millis() / 1000) + " s\n\nResets, newest first:\n" + diagLog);
}

void handleBrush() {
  int v = server.hasArg("pct") ? server.arg("pct").toInt() : BRUSH_MAX_PERCENT;
  unsigned long ms = server.hasArg("ms") ? constrain(server.arg("ms").toInt(), 200, 10000) : 1500;
  runBrush(v, ms);
  sendText(200, brushAction);
}

void handleDrive() {
  int v = server.hasArg("pct") ? server.arg("pct").toInt() : 60;
  unsigned long ms = server.hasArg("ms") ? constrain(server.arg("ms").toInt(), 200, 10000) : 1500;
  stopCleaning("manual control");
  bool ok = timedDrive(server.arg("cmd"), v, ms);
  sendText(ok ? 200 : 400, ok ? wheelAction : String("unknown command"));
}

void setupServer() {
  server.on("/", []() { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/state.json", []() { server.send(200, "application/json", stateJson()); });
  server.on("/info.json", []() { server.send(200, "application/json", infoJson()); });
  server.on("/control", handleControl);
  server.on("/clean", handleClean);
  server.on("/settings", handleSettings);
  server.on("/diag", handleDiag);
  server.on("/brush", handleBrush);
  server.on("/drive", handleDrive);
  server.begin();
  MDNS.addService("http", "tcp", 80);
}

void setup() {
  outputsLow();
  diagBegin();
  setupWheels();
  setupBrush();
  pinMode(PIN_LED, OUTPUT);
  setupSensors();

  Serial.begin(115200);
  delay(300);
  Serial.printf("\nCleaning robot %s\nBoot: %s\n", VERSION, bootReason.c_str());

  connectWiFi();
  setupOta();
  MDNS.begin(HOSTNAME);
  setupServer();
  Serial.printf("Open http://%s.local or http://%s\n", HOSTNAME, localIp().toString().c_str());
}

void loop() {
  ArduinoOTA.handle();
  if (otaRunning) return;
  server.handleClient();
  updateCleaning();
  updateWheels();
  updateBrush();
  updateSensors();

  static unsigned long ledMs = 0, logMs = 0;
  unsigned long t = millis();
  if (t - ledMs >= 500) {
    ledMs = t;
    digitalWrite(PIN_LED, !digitalRead(PIN_LED));
  }
  if (t - logMs >= 2000) {
    logMs = t;
    Serial.printf("[%lus] battery %.2f V (%s), sonar %d cm, heading %.0f, %s\n", t / 1000, batteryV,
                  batteryState(batteryV), distanceCm, heading, cleaningStatus().c_str());
  }
}
