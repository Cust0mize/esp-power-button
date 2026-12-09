/***
  Remote power button (Wemos D1 mini / ESP8266)
  - Non-blocking short (300 ms) / long (6000 ms) power push
  - PROGMEM mobile Web UI + zero-heap JSON status (/api/status)
  - Background NAS TCP health probe (optional NAS_HOST / NAS_PORT in secrets.h)
  - Wi-Fi auto-reconnect, Modem Sleep, Wi-Fi OTA (/update & ArduinoOTA)
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ESP8266mDNS.h>
#include <ArduinoOTA.h>
#include "htmls.h"
#include "secrets.h" // WIFI_SSID, WIFI_PASS, optional OTA_PASS, NAS_HOST, NAS_PORT

// #define DEBUG

#ifdef DEBUG
  #define LED_PIN LED_BUILTIN
  #define STATE_ON LOW // LOW for LED_BUILTIN
  #define STATE_OFF HIGH
  #define TRACE(...) Serial.printf(__VA_ARGS__)
#else
  #define LED_PIN D5
  #define STATE_ON HIGH
  #define STATE_OFF LOW
  #define TRACE(...) do {} while (0)
#endif

#ifndef NAS_PORT
  #define NAS_PORT 22
#endif

static const char* HOSTNAME = "espkvm";
static const uint32_t PUSH_SHORT_MS = 300;
static const uint32_t PUSH_LONG_MS = 6000;
static const uint32_t WIFI_BOOT_TIMEOUT_MS = 90000;
static const uint32_t WIFI_LOST_RESTART_MS = 300000;
static const uint32_t NAS_POLL_IDLE_MS = 12000;
static const uint32_t NAS_POLL_FAST_MS = 3000;
static const uint32_t NAS_FAST_WINDOW_MS = 90000;
static const uint16_t NAS_CONNECT_TIMEOUT_MS = 400;

ESP8266WebServer server(80);
ESP8266HTTPUpdateServer httpUpdater;

// Non-blocking power button state
static bool pushActive = false;
static uint64_t pushEndMs = 0;
static uint32_t pushCount = 0;
static char lastPushType[8] = "none";

// Cached NAS probe state
static bool nasOnline = false;
static bool nasHasChecked = false;
static uint32_t nasLatencyMs = 0;
static uint64_t nasCheckedAtMs = 0;
static uint64_t fastPollUntilMs = 0;

// Wi-Fi reconnect tracking
static bool wifiWasConnected = false;
static uint64_t wifiLostAtMs = 0;

// Cached reset reason (safe ASCII, read once in setup to avoid heap churn)
static char resetReasonBuf[32] = "Unknown";

// Monotonic 64-bit millisecond clock immune to 49.7-day uint32 rollover
static uint64_t nowMs() {
  static uint32_t last = 0;
  static uint64_t high = 0;
  uint32_t cur = millis();
  if (cur < last) {
    high += 0x100000000ULL;
  }
  last = cur;
  return high | cur;
}

static void formatUptime(char* buf, size_t len) {
  uint64_t sec = nowMs() / 1000ULL;
  uint32_t days = (uint32_t)(sec / 86400ULL);
  uint32_t rem = (uint32_t)(sec % 86400ULL);
  uint32_t hr = rem / 3600U;
  uint32_t min = (rem % 3600U) / 60U;
  uint32_t s = rem % 60U;
  if (days > 0) {
    snprintf(buf, len, "%lu d, %02lu:%02lu:%02lu",
             (unsigned long)days, (unsigned long)hr, (unsigned long)min, (unsigned long)s);
  } else {
    snprintf(buf, len, "%02lu:%02lu:%02lu",
             (unsigned long)hr, (unsigned long)min, (unsigned long)s);
  }
}

static void releasePowerPin() {
  digitalWrite(LED_PIN, STATE_OFF);
  pushActive = false;
  pushEndMs = 0;
}

static bool startPush(uint32_t durationMs, const char* kind) {
  if (pushActive) {
    return false;
  }
  digitalWrite(LED_PIN, STATE_ON);
  pushActive = true;
  uint64_t now = nowMs();
  pushEndMs = now + durationMs;
  fastPollUntilMs = now + NAS_FAST_WINDOW_MS;
  pushCount++;
  strncpy(lastPushType, kind, sizeof(lastPushType) - 1);
  lastPushType[sizeof(lastPushType) - 1] = '\0';
  TRACE("Push started: %s (%lu ms)\n", kind, (unsigned long)durationMs);
  return true;
}

static void handlePushTick() {
  if (pushActive && nowMs() >= pushEndMs) {
    releasePowerPin();
    TRACE("Push released\n");
  }
}

static bool isCsrfSafePost() {
  // Browsers always attach Origin on cross-site POST/fetch; CLI tools (curl/MikroTik) do not.
  if (!server.hasHeader(F("Origin"))) {
    return true;
  }
  return server.header(F("X-Requested-With")) == F("espkvm");
}

static void setNoCacheHeaders() {
  server.sendHeader(F("Cache-Control"), F("no-store, no-cache, must-revalidate"));
}

static void handleRoot() {
  server.sendHeader(F("Cache-Control"), F("no-cache"));
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

static void handleHZ() {
  char up[32];
  char res[48];
  formatUptime(up, sizeof(up));
  snprintf(res, sizeof(res), "OK, %s", up);
  setNoCacheHeaders();
  server.send(200, F("text/plain"), res);
}

static void handleStatus() {
  uint64_t now = nowMs();
  char up[32];
  formatUptime(up, sizeof(up));

  IPAddress ip = WiFi.localIP();
  char ipBuf[20];
  snprintf(ipBuf, sizeof(ipBuf), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);

  uint32_t remMs = (pushActive && pushEndMs > now) ? (uint32_t)(pushEndMs - now) : 0;
  uint32_t nasAgeSec = nasHasChecked ? (uint32_t)((now - nasCheckedAtMs) / 1000ULL) : 0;

#ifdef NAS_HOST
  const bool nasCfg = (NAS_HOST[0] != '\0');
  const char* nasHostStr = NAS_HOST;
#else
  const bool nasCfg = false;
  const char* nasHostStr = "";
#endif

  char json[512];
  snprintf(
      json, sizeof(json),
      "{\"chipId\":\"%06X\",\"uptime\":\"%s\",\"uptimeSec\":%lu,"
      "\"rssi\":%d,\"ip\":\"%s\",\"freeHeap\":%lu,\"heapFrag\":%u,"
      "\"resetReason\":\"%s\",\"pushActive\":%s,\"pushRemainingMs\":%lu,"
      "\"pushCount\":%lu,\"lastPush\":\"%s\","
      "\"nasConfigured\":%s,\"nasHost\":\"%s\",\"nasPort\":%u,"
      "\"nasChecked\":%s,\"nasOnline\":%s,\"nasLatencyMs\":%lu,\"nasAgeSec\":%lu}",
      (unsigned int)ESP.getChipId(),
      up,
      (unsigned long)(now / 1000ULL),
      (int)WiFi.RSSI(),
      ipBuf,
      (unsigned long)ESP.getFreeHeap(),
      (unsigned int)ESP.getHeapFragmentation(),
      resetReasonBuf,
      pushActive ? "true" : "false",
      (unsigned long)remMs,
      (unsigned long)pushCount,
      lastPushType,
      nasCfg ? "true" : "false",
      nasHostStr,
      (unsigned int)NAS_PORT,
      nasHasChecked ? "true" : "false",
      nasOnline ? "true" : "false",
      (unsigned long)nasLatencyMs,
      (unsigned long)nasAgeSec);

  setNoCacheHeaders();
  server.send(200, F("application/json"), json);
}

enum PushType { PUSH_SHORT, PUSH_LONG, PUSH_UNKNOWN };

static void handlePush() {
  setNoCacheHeaders();
  if (!isCsrfSafePost()) {
    server.send(403, F("text/plain"), F("Forbidden"));
    return;
  }

  PushType pushType = PUSH_UNKNOWN;
  if (server.args() == 0) {
    pushType = PUSH_SHORT;
  } else if (server.args() == 1 && server.argName(0) == F("push")) {
    if (server.arg(0) == F("short")) pushType = PUSH_SHORT;
    else if (server.arg(0) == F("long")) pushType = PUSH_LONG;
  }

  if (pushType == PUSH_UNKNOWN) {
    server.send(422, F("text/plain"), F("Bad param"));
    return;
  }

  bool started = (pushType == PUSH_LONG)
      ? startPush(PUSH_LONG_MS, "long")
      : startPush(PUSH_SHORT_MS, "short");

  if (!started) {
    server.send(409, F("text/plain"), F("Busy"));
    return;
  }
  server.send(200, F("text/plain"), F("OK"));
}

static void handleNotFound() {
  setNoCacheHeaders();
  server.send(404, F("text/plain"), F("Not Found"));
}

static void pollNasStatus() {
#ifdef NAS_HOST
  if (NAS_HOST[0] == '\0' || pushActive || WiFi.status() != WL_CONNECTED) {
    return;
  }
  uint64_t now = nowMs();
  uint32_t interval = (now < fastPollUntilMs) ? NAS_POLL_FAST_MS : NAS_POLL_IDLE_MS;
  if (nasHasChecked && (now - nasCheckedAtMs) < interval) {
    return;
  }

  WiFiClient probe;
  probe.setTimeout(NAS_CONNECT_TIMEOUT_MS);
  uint32_t t0 = millis();
  bool ok = probe.connect(NAS_HOST, NAS_PORT);
  uint32_t dt = millis() - t0;
  probe.stop();

  nasOnline = ok;
  nasLatencyMs = ok ? dt : 0;
  nasCheckedAtMs = nowMs();
  nasHasChecked = true;
  TRACE("NAS probe %s:%u -> %s (%lu ms)\n", NAS_HOST, (unsigned)NAS_PORT, ok ? "UP" : "DOWN", (unsigned long)dt);
#endif
}

static void setup_io() {
  // Set safe OFF state before switching pin to OUTPUT to avoid boot glitch
  digitalWrite(LED_PIN, STATE_OFF);
  pinMode(LED_PIN, OUTPUT);

#ifndef DEBUG
  // Turn off built-in blue LED (active LOW on Wemos D1 mini) to save power
  digitalWrite(LED_BUILTIN, HIGH);
  pinMode(LED_BUILTIN, OUTPUT);
#else
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\nstart"));
#endif

  // Copy reset reason into static ASCII buffer once
  String reason = ESP.getResetReason();
  size_t j = 0;
  for (size_t i = 0; i < reason.length() && j < sizeof(resetReasonBuf) - 1; i++) {
    char c = reason[i];
    if (c >= 32 && c <= 126 && c != '"' && c != '\\') {
      resetReasonBuf[j++] = c;
    }
  }
  resetReasonBuf[j] = '\0';
}

static void setup_mdns() {
  MDNS.end();
  if (MDNS.begin(HOSTNAME)) {
    TRACE("mDNS responder started\n");
    MDNS.addService(F("http"), F("tcp"), 80);
#ifdef OTA_PASS
    MDNS.enableArduino(8266, true);
#else
    MDNS.enableArduino(8266, false);
#endif
  }
}

static void setup_wifi() {
  TRACE("Connecting to %s", WIFI_SSID);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_MODEM_SLEEP);
  WiFi.hostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t startMs = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    TRACE(".");
    if (millis() - startMs > WIFI_BOOT_TIMEOUT_MS) {
      TRACE("\nWi-Fi boot timeout, restarting...\n");
      ESP.restart();
    }
  }

  wifiWasConnected = true;
  wifiLostAtMs = 0;
  TRACE("\nWi-Fi connected: %s, IP: %s, RSSI: %d dBm\n",
        WIFI_SSID, WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
}

static void checkWifiHealth() {
  bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected) {
    if (!wifiWasConnected) {
      wifiWasConnected = true;
      wifiLostAtMs = 0;
      setup_mdns();
      TRACE("Wi-Fi reconnected, IP: %s\n", WiFi.localIP().toString().c_str());
    }
  } else {
    if (wifiWasConnected) {
      wifiWasConnected = false;
      wifiLostAtMs = nowMs();
      TRACE("Wi-Fi disconnected\n");
    } else if (!pushActive && wifiLostAtMs > 0 && (nowMs() - wifiLostAtMs) > WIFI_LOST_RESTART_MS) {
      TRACE("Wi-Fi lost for too long, restarting...\n");
      ESP.restart();
    }
  }
}

static void setup_ota() {
  ArduinoOTA.setHostname(HOSTNAME);
#ifdef OTA_PASS
  ArduinoOTA.setPassword(OTA_PASS);
#endif

  ArduinoOTA.onStart([]() {
    releasePowerPin();
    TRACE("OTA update started\n");
  });
  ArduinoOTA.onEnd([]() {
    TRACE("\nOTA update finished\n");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    (void)progress;
    (void)total;
    TRACE("OTA progress: %u%%\r", (progress * 100) / total);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    (void)error;
    TRACE("OTA error[%u]\n", error);
  });

  ArduinoOTA.begin(false);
  TRACE("ArduinoOTA ready\n");
}

static void setup_web_server() {
#ifdef DEBUG
  server.addHook([](const String& method, const String& url, WiFiClient* client,
                    ESP8266WebServer::ContentTypeFunction contentType) {
    (void)client;
    (void)contentType;
    TRACE("%s %s\n", method.c_str(), url.c_str());
    return ESP8266WebServer::CLIENT_REQUEST_CAN_CONTINUE;
  });
#endif

  server.collectHeaders("Origin", "X-Requested-With");

  server.on(F("/"), HTTP_GET, handleRoot);
  server.on(F("/hz"), HTTP_GET, handleHZ);
  server.on(F("/api/status"), HTTP_GET, handleStatus);
  server.on(F("/power"), HTTP_POST, handlePush);
  server.onNotFound(handleNotFound);

#ifdef OTA_PASS
  httpUpdater.setup(&server, F("/update"), F("admin"), OTA_PASS);
#else
  httpUpdater.setup(&server, F("/update"));
#endif

  server.begin();
}

void setup() {
  setup_io();
  setup_wifi();
  setup_ota();
  setup_mdns();
  setup_web_server();
}

void loop() {
  handlePushTick();
  ArduinoOTA.handle();
  MDNS.update();
  server.handleClient();
  checkWifiHealth();
  pollNasStatus();

  if (!pushActive) {
    delay(5);
  }
}
