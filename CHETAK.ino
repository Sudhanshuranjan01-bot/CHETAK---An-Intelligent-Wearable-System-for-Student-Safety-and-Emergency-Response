/*
  CHETAK Smart Student ID, ESP32 DevKit V1 (30-pin), with TIMETABLE MODES
  Arduino-ESP32 core 3.x (uses ledcAttach / ledcWriteTone(pin, ...))

  OLED / MPU6050 / MAX30102 / MLX90614 (/ DS3231): SDA=GPIO21, SCL=GPIO22
  GPS NEO-6M: GPS TX -> GPIO16; GPS RX <- GPIO17 (optional)
  ESP32-CAM UART: Camera TX(U0T) -> GPIO13; Camera RX(U0R) <- GPIO14
  SOS button: GPIO25 -> button -> GND
  REPORT button: GPIO26 -> button -> GND
  LOW-CURRENT PASSIVE PIEZO: + -> GPIO27; - -> GND
  RED LED: GPIO32 -> resistor -> LED anode; cathode -> GND
  GREEN LED: GPIO33 -> resistor -> LED anode; cathode -> GND

  CLOCK SOURCES (tried in this order): DS3231 RTC (optional) -> Wi-Fi NTP -> GPS time.
  If you enable the DS3231 (USE_DS3231 = 1), tie the MPU6050 AD0 pin to 3.3V so the
  MPU moves to address 0x69 (the DS3231 uses 0x68). Needs the "RTClib" library.

  The camera must be powered separately from a regulated supply, common grounds.
  UART sends commands/status, NOT video data.
  0x57 devices marked MAX30100 are NOT supported by MAX30105.h.
  Pulse and infrared surface temperature are for demonstrations, not diagnosis.
  The fall alert is a DEMO, not a validated safety device.
*/

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include <math.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <MAX30105.h>
#include <heartRate.h>
#include <Adafruit_MLX90614.h>
#include <TinyGPSPlus.h>

#define USE_DS3231 0   // set to 1 if a DS3231 RTC module is connected
#if USE_DS3231
#include <RTClib.h>
#endif

// ------------------ HARDWARE / SETTINGS ------------------
constexpr uint8_t SDA_PIN = 21, SCL_PIN = 22;
constexpr uint8_t GPS_RX = 16, GPS_TX = 17;
constexpr uint8_t CAM_RX = 13, CAM_TX = 14;
constexpr uint8_t SOS_PIN = 25, REPORT_PIN = 26;
constexpr uint8_t PIEZO_PIN = 27, RED_PIN = 32, GREEN_PIN = 33;

const char* STUDENT_ID = "CHETAK-001";
const char* WIFI_SSID = "";       // Optional Wi-Fi SSID
const char* WIFI_PASSWORD = "";   // Optional Wi-Fi password
const char* EVENT_ENDPOINT = "";  // Optional HTTP(S) endpoint accepting JSON POST
const char* HTTPS_ROOT_CA = "";   // PEM certificate required for HTTPS

constexpr int TZ_OFFSET_MIN = 330;   // India IST = UTC+5:30

// false: low-current 3.3V PASSIVE piezo; true: low-current ACTIVE buzzer.
constexpr bool ACTIVE_BUZZER = false;
constexpr bool ENABLE_DEMO_FALL_ALERT = true;
constexpr uint32_t OLED_REFRESH_MS = 650;

// ------------------ TIMETABLE ------------------
enum Mode : uint8_t { MODE_CLASS, MODE_GAMES, MODE_BREAK, MODE_OFF };

struct Period {
  uint8_t sh, sm, eh, em;   // start / end time (24h, local)
  Mode mode;
  const char* name;
};

// Same timetable Monday-Friday. EDIT TO MATCH YOUR SCHOOL.
const Period TIMETABLE[] = {
  { 8, 30,  9, 10, MODE_CLASS, "Period 1" },
  { 9, 10,  9, 50, MODE_CLASS, "Period 2" },
  { 9, 50, 10, 10, MODE_BREAK, "Break"    },
  {10, 10, 10, 50, MODE_CLASS, "Period 3" },
  {10, 50, 11, 30, MODE_GAMES, "Games"    },
  {11, 30, 12, 10, MODE_CLASS, "Period 5" },
};

// ------------------ MODE PROFILES ------------------
struct Profile {
  bool     fallEnabled;
  float    freeFallG;      // below this = free-fall
  float    impactG;        // above this = impact
  uint32_t stillAfterMs;   // must stay still this long after impact
  int      bpmMax;         // highest BPM accepted as valid
  bool     trackActivity;
};

//                                  fall   freeG  impG  still  bpmMax activity
const Profile PROFILE_CLASS = { true,  0.55f, 2.7f,    0, 180, false };
const Profile PROFILE_GAMES = { true,  0.35f, 4.5f, 5000, 210, true  };
const Profile PROFILE_BREAK = { true,  0.45f, 3.5f, 3000, 200, true  };
const Profile PROFILE_OFF   = { false, 0.00f, 0.0f,    0, 180, false };

Mode currentMode = MODE_OFF;
const char* currentPeriodName = "No class";
const char* clockSource = "NONE";
const Profile* prof = &PROFILE_OFF;
float activityLevel = 0;     // smoothed movement intensity (deviation from 1 g)

// ------------------ OBJECTS / STATE ------------------
HardwareSerial gpsPort(2);
HardwareSerial camPort(1);
TinyGPSPlus gps;
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Adafruit_MPU6050 mpu;
MAX30105 pulse; // Library supports MAX30102 / MAX30105, NOT MAX30100.
Adafruit_MLX90614 irTemp;
#if USE_DS3231
RTC_DS3231 rtc;
bool hasRtc = false;
#endif

bool hasOled = false, hasMpu = false, hasPulse = false, hasTemp = false;
uint8_t oledAddress = 0;
float temperatureC = NAN;
float accelerationG = NAN;
int pulseBpm = 0;
bool fingerPresent = false;
uint32_t lastBeatMs = 0;
uint32_t lastSensorMs = 0, lastTempMs = 0, lastOledMs = 0;
uint32_t lastLogMs = 0, lastWiFiMs = 0, lastOledRetryMs = 0;
uint32_t freeFallStartMs = 0, lastFallAlertMs = 0, impactAtMs = 0;
uint32_t alertEndMs = 0;
uint32_t buzzerStopMs = 0;
bool buzzerIsOn = false;
String lastEvent = "";
String deliveryStatus = "LOCAL ONLY";
bool eventPending = false;
uint32_t eventUptimeMs = 0;
String cameraBuffer = "";
bool ntpStarted = false;

// ------------------ HELPER FUNCTIONS ------------------

bool i2cFound(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool freshGps() {
  return gps.location.isValid() && gps.location.age() < 15000;
}

struct DebouncedButton {
  uint8_t pin;
  bool stable = HIGH;
  bool lastRaw = HIGH;
  uint32_t changedAt = 0;

  bool wasPressed() {
    bool raw = digitalRead(pin);
    if (raw != lastRaw) {
      lastRaw = raw;
      changedAt = millis();
    }
    if (millis() - changedAt >= 45 && stable != raw) {
      stable = raw;
      return stable == LOW; // trigger once, on a debounced press
    }
    return false;
  }
};
DebouncedButton sos = {SOS_PIN};
DebouncedButton reportButton = {REPORT_PIN};

void buzzerOff() {
  if (ACTIVE_BUZZER) digitalWrite(PIEZO_PIN, LOW);
  else ledcWriteTone(PIEZO_PIN, 0); // v3: FIRST argument is PIN, not channel
  buzzerIsOn = false;
}

void buzzerOnFor(uint32_t durationMs, uint32_t frequencyHz = 2300) {
  if (ACTIVE_BUZZER) digitalWrite(PIEZO_PIN, HIGH);
  else ledcWriteTone(PIEZO_PIN, frequencyHz);
  buzzerIsOn = true;
  buzzerStopMs = millis() + durationMs;
}

void updateBuzzer() {
  if (buzzerIsOn && (int32_t)(millis() - buzzerStopMs) >= 0) {
    buzzerOff();
  }
}

void updateLeds() {
  bool alertNow = lastEvent.length() && (int32_t)(millis() - alertEndMs) < 0;
  digitalWrite(RED_PIN, alertNow ? HIGH : LOW);
  digitalWrite(GREEN_PIN, alertNow ? LOW : HIGH);
}

String escapeJson(const String& text) {
  String out;
  for (size_t i = 0; i < text.length(); i++) {
    char ch = text[i];
    if (ch == '"' || ch == '\\') { out += '\\'; out += ch; }
    else if (ch == '\n') out += "\\n";
    else if ((uint8_t)ch >= 32) out += ch;
  }
  return out;
}

String eventJson() {
  String json = "{\"student_id\":\"" + escapeJson(String(STUDENT_ID));
  json += "\",\"event\":\"" + escapeJson(lastEvent) + "\"";
  json += ",\"period\":\"" + escapeJson(String(currentPeriodName)) + "\"";
  json += ",\"uptime_ms\":" + String(eventUptimeMs);
  if (freshGps()) {
    json += ",\"latitude\":" + String(gps.location.lat(), 6);
    json += ",\"longitude\":" + String(gps.location.lng(), 6);
  }
  if (isfinite(temperatureC)) json += ",\"surface_temp_c\":" + String(temperatureC, 1);
  if (fingerPresent && pulseBpm > 0) json += ",\"pulse_bpm_estimate\":" + String(pulseBpm);
  if (prof->trackActivity) json += ",\"activity_level\":" + String(activityLevel, 2);
  json += "}";
  return json;
}

void triggerEvent(const String& kind) {
  lastEvent = kind;
  eventUptimeMs = millis();
  alertEndMs = millis() + (kind == "REPORT" ? 3500 : 12000);
  deliveryStatus = "LOCAL ONLY";
  eventPending = strlen(EVENT_ENDPOINT) > 0;
  if (eventPending) deliveryStatus = "QUEUED";
  updateLeds();
  buzzerOnFor(kind == "REPORT" ? 100 : 350);
  // ESP32-CAM must be running compatible firmware that recognizes CAPTURE.
  camPort.println("CAPTURE");
  Serial.print("CHETAK EVENT: "); Serial.println(kind);
  Serial.println(eventJson());
}

void wifiMaintain() {
  if (!strlen(WIFI_SSID)) return;
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) {   // start NTP once Wi-Fi is up
      configTime(TZ_OFFSET_MIN * 60, 0, "pool.ntp.org", "time.google.com");
      ntpStarted = true;
    }
    return;
  }
  if (lastWiFiMs && millis() - lastWiFiMs < 15000) return;
  lastWiFiMs = millis();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Wi-Fi connecting (optional)...");
}

void transmitPendingEvent() {
  if (!eventPending) return;
  if (WiFi.status() != WL_CONNECTED) {
    deliveryStatus = "WAITING WIFI";
    return; // keep queued; attempt again after Wi-Fi reconnects
  }
  if (buzzerIsOn) return; // show/sound local alert before network operation

  String endpoint = String(EVENT_ENDPOINT);
  bool https = endpoint.startsWith("https://");
  if (!https && !endpoint.startsWith("http://")) {
    deliveryStatus = "BAD URL";
    eventPending = false;
    return;
  }
  if (https && strlen(HTTPS_ROOT_CA) == 0) {
    deliveryStatus = "NEED TLS CA";
    Serial.println("HTTPS requires a trusted root CA certificate in HTTPS_ROOT_CA");
    eventPending = false;
    return;
  }

  HTTPClient http;
  http.setConnectTimeout(1500);
  http.setTimeout(2500);
  int responseCode = -1;
  bool started = false;
  String body = eventJson();

  if (https) {
    WiFiClientSecure client;
    client.setCACert(HTTPS_ROOT_CA);
    started = http.begin(client, endpoint);
    if (started) {
      http.addHeader("Content-Type", "application/json");
      responseCode = http.POST(body);
      http.end();
    }
  } else {
    // Plain HTTP is for a private, isolated demonstration network only.
    WiFiClient client;
    started = http.begin(client, endpoint);
    if (started) {
      http.addHeader("Content-Type", "application/json");
      responseCode = http.POST(body);
      http.end();
    }
  }

  deliveryStatus = !started ? "HTTP START ERR"
                 : (responseCode >= 200 && responseCode < 300) ? "DELIVERED"
                 : "SEND FAILED";
  Serial.printf("Event network response: %d (%s)\n", responseCode, deliveryStatus.c_str());
  eventPending = false; // no persistent queue: retry manually if send fails
}

// ------------------ CLOCK + TIMETABLE ------------------

int weekdayFromDate(int y, int m, int d) {          // 0 = Sunday
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y--;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

// Returns true if a trustworthy local time is available.
bool getLocalMinutes(int &minuteOfDay, int &weekday) {
#if USE_DS3231
  if (hasRtc && !rtc.lostPower()) {
    DateTime n = rtc.now();            // RTC stores LOCAL time
    minuteOfDay = n.hour() * 60 + n.minute();
    weekday = n.dayOfTheWeek();        // 0 = Sunday
    clockSource = "RTC";
    return true;
  }
#endif
  struct tm ti;
  if (ntpStarted && getLocalTime(&ti, 0)) {   // NTP, already local time
    minuteOfDay = ti.tm_hour * 60 + ti.tm_min;
    weekday = ti.tm_wday;
    clockSource = "NTP";
    return true;
  }
  if (gps.time.isValid() && gps.date.isValid() && gps.time.age() < 5000 &&
      gps.date.year() >= 2024) {              // GPS gives UTC
    int total = gps.time.hour() * 60 + gps.time.minute() + TZ_OFFSET_MIN;
    int dayShift = total / 1440;
    minuteOfDay = total % 1440;
    weekday = (weekdayFromDate(gps.date.year(), gps.date.month(), gps.date.day())
               + dayShift) % 7;
    clockSource = "GPS";
    return true;
  }
  clockSource = "NONE";
  return false;
}

void updateSchedule(bool force = false) {
  static uint32_t last = 0;
  if (!force && last && millis() - last < 5000) return;
  last = millis();

  int mod = 0, wd = 0;
  if (!getLocalMinutes(mod, wd)) {
    // Clock unknown: use the safe CLASS profile so alerts still work.
    currentMode = MODE_CLASS;
    currentPeriodName = "No clock";
    prof = &PROFILE_CLASS;
    return;
  }

  currentMode = MODE_OFF;
  currentPeriodName = "No class";
  prof = &PROFILE_OFF;
  if (wd == 0 || wd == 6) { currentPeriodName = "Weekend"; return; }

  for (const Period& p : TIMETABLE) {
    int s = p.sh * 60 + p.sm, e = p.eh * 60 + p.em;
    if (mod >= s && mod < e) {
      currentMode = p.mode;
      currentPeriodName = p.name;
      prof = (p.mode == MODE_GAMES) ? &PROFILE_GAMES
           : (p.mode == MODE_BREAK) ? &PROFILE_BREAK
                                    : &PROFILE_CLASS;
      return;
    }
  }
}

const char* modeText() {
  switch (currentMode) {
    case MODE_CLASS: return "CLASS";
    case MODE_GAMES: return "GAMES";
    case MODE_BREAK: return "BREAK";
    default:         return "OFF";
  }
}

// ------------------ OLED ------------------

void printOledHeader() {
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.print("CHETAK");
  oled.setTextSize(1);
  oled.setCursor(100, 7);
  oled.print("ID");
  oled.drawLine(0, 20, 127, 20, SSD1306_WHITE);
  oled.setCursor(0, 24);
}

void drawOled() {
  if (!hasOled) return;
  oled.clearDisplay();
  printOledHeader();

  if (millis() < 1800) {
    oled.println("SMART STUDENT CARD");
    oled.println("System starting...");
    oled.println(String(STUDENT_ID));
  } else if (lastEvent.length() && (int32_t)(millis() - alertEndMs) < 0) {
    oled.println("ALERT: " + lastEvent);
    oled.println("Send: " + deliveryStatus);
    oled.println(freshGps() ? "GPS: FIX AVAILABLE" : "GPS: NO FIX");
    oled.println("CAM: REQUEST SENT");
  } else {
    uint8_t page = (millis() / 6000UL) % 5;
    if (page == 0) {
      oled.println(String(STUDENT_ID));
      oled.println(WiFi.status() == WL_CONNECTED ? "WiFi: CONNECTED" : "WiFi: OFFLINE");
      oled.println(freshGps() ? "GPS: FIX READY" : "GPS: SEARCHING");
      oled.println(String("NOW: ") + currentPeriodName);
    } else if (page == 1) {
      oled.println("SENSOR READINGS");
      oled.println(String("Surface: ") + (isfinite(temperatureC) ? String(temperatureC, 1) + " C" : "N/A"));
      oled.println(String("Pulse: ") + (fingerPresent && pulseBpm > 0 ? String(pulseBpm) + " BPM" : "N/A"));
      oled.println(String("Motion: ") + (isfinite(accelerationG) ? String(accelerationG, 2) + " g" : "N/A"));
    } else if (page == 2) {
      oled.println("GPS LOCATION");
      if (freshGps()) {
        oled.println("Lat: " + String(gps.location.lat(), 5));
        oled.println("Lon: " + String(gps.location.lng(), 5));
      } else {
        oled.println("Waiting for GPS fix");
        oled.println("Check outdoors");
      }
      oled.println("Sat: " + String(gps.satellites.isValid() ? String(gps.satellites.value()) : "N/A"));
    } else if (page == 3) {
      oled.println("SCHEDULE");
      oled.println(String("Period: ") + currentPeriodName);
      oled.println(String("Mode: ") + modeText());
      oled.println(String("Clock: ") + clockSource);
    } else {
      oled.println("SENSOR CONNECTIONS");
      oled.println(String("MPU6050: ") + (hasMpu ? "OK" : "OFFLINE"));
      oled.println(String("Pulse:   ") + (hasPulse ? "OK" : "OFFLINE"));
      oled.println(String("MLX90614:") + (hasTemp ? " OK" : " OFFLINE"));
    }
  }
  oled.display();
}

void tryOledConnect() {
  if (hasOled) return;
  if (lastOledRetryMs && millis() - lastOledRetryMs < 12000) return;
  lastOledRetryMs = millis();
  oledAddress = i2cFound(0x3C) ? 0x3C : (i2cFound(0x3D) ? 0x3D : 0);
  if (!oledAddress) {
    Serial.println("OLED NOT FOUND (expected 0x3C or 0x3D)");
    return;
  }
  // false = don't reinitialize shared Wire pins/bus.
  hasOled = oled.begin(SSD1306_SWITCHCAPVCC, oledAddress, true, false);
  Serial.printf("OLED: %s at 0x%02X\n", hasOled ? "READY" : "INIT FAILED", oledAddress);
  if (hasOled) drawOled();
}

// ------------------ SENSORS / CAMERA ------------------

void updateFallDetection(uint32_t now) {
  if (!ENABLE_DEMO_FALL_ALERT || !prof->fallEnabled || !isfinite(accelerationG)) {
    freeFallStartMs = 0;
    impactAtMs = 0;
    return;
  }

  // Stage 1: free-fall
  if (accelerationG < prof->freeFallG && freeFallStartMs == 0 && impactAtMs == 0) {
    freeFallStartMs = now;
  }

  // Stage 2: impact within the allowed window after free-fall
  if (freeFallStartMs != 0 && impactAtMs == 0) {
    uint32_t elapsed = now - freeFallStartMs;
    if (elapsed >= 100 && elapsed <= 1800 && accelerationG > prof->impactG) {
      impactAtMs = now;
      freeFallStartMs = 0;
    } else if (elapsed > 1800) {
      freeFallStartMs = 0;
    }
  }

  // Stage 3: student must stay still after impact (avoids false alarms in games)
  if (impactAtMs != 0) {
    if (fabsf(accelerationG - 1.0f) > 0.35f && now - impactAtMs > 300) {
      impactAtMs = 0;                       // moving again: false alarm
    } else if (now - impactAtMs >= prof->stillAfterMs &&
               (lastFallAlertMs == 0 || now - lastFallAlertMs >= 20000)) {
      lastFallAlertMs = now;
      impactAtMs = 0;
      triggerEvent("POSSIBLE_FALL");
    }
  }
}

void updateSensorReadings() {
  if (hasTemp && millis() - lastTempMs >= 1500) {
    lastTempMs = millis();
    float reading = irTemp.readObjectTempC();
    temperatureC = (isfinite(reading) && reading >= -40 && reading <= 380)
                   ? reading : NAN;
  }

  if (hasMpu && millis() - lastSensorMs >= 80) {
    lastSensorMs = millis();
    sensors_event_t a, g, t;
    mpu.getEvent(&a, &g, &t);
    accelerationG = sqrtf(a.acceleration.x * a.acceleration.x +
                          a.acceleration.y * a.acceleration.y +
                          a.acceleration.z * a.acceleration.z) / 9.80665f;

    if (prof->trackActivity && isfinite(accelerationG)) {
      activityLevel = 0.95f * activityLevel + 0.05f * fabsf(accelerationG - 1.0f);
    } else if (!prof->trackActivity) {
      activityLevel = 0;
    }

    updateFallDetection(millis());
  }

  if (hasPulse) {
    // Requires direct, stable finger contact; not usable hanging from a lanyard.
    long ir = pulse.getIR();
    fingerPresent = (ir > 50000);
    if (fingerPresent && checkForBeat(ir)) {
      uint32_t now = millis();
      if (lastBeatMs != 0 && now > lastBeatMs) {
        float candidate = 60000.0f / float(now - lastBeatMs);
        if (candidate >= 40 && candidate <= prof->bpmMax) pulseBpm = int(candidate + 0.5f);
      }
      lastBeatMs = now;
    }
    if (!fingerPresent) {
      pulseBpm = 0;
      lastBeatMs = 0;
    }
  }
}

void readCamStatus() {
  // Nonblocking line reader; ESP32-CAM may emit boot noise on UART.
  while (camPort.available()) {
    char ch = (char)camPort.read();
    if (ch == '\n' || ch == '\r') {
      cameraBuffer.trim();
      if (cameraBuffer.startsWith("CAPTURE_") ||
          cameraBuffer.startsWith("CHETAK_CAMERA_READY")) {
        Serial.println("CAM: " + cameraBuffer);
      }
      cameraBuffer = "";
    } else if (ch >= 32 && ch <= 126) {
      if (cameraBuffer.length() < 110) cameraBuffer += ch;
      else cameraBuffer = "";
    }
  }
}

void printDiagnostics() {
  if (millis() - lastLogMs < 5000) return;
  lastLogMs = millis();
  Serial.printf("STATUS OLED:%d MPU:%d PULSE:%d TEMP:%d WiFi:%d GPSbytes:%lu GPSfix:%d ",
                hasOled, hasMpu, hasPulse, hasTemp,
                WiFi.status() == WL_CONNECTED,
                (unsigned long)gps.charsProcessed(), freshGps());
  Serial.printf("Period:%s Mode:%s Clock:%s ", currentPeriodName, modeText(), clockSource);
  if (freshGps()) {
    Serial.printf("Lat:%.6f Lon:%.6f ", gps.location.lat(), gps.location.lng());
  }
  if (isfinite(temperatureC)) Serial.printf("Surface:%.1fC ", temperatureC);
  if (isfinite(accelerationG)) Serial.printf("Motion:%.2fg ", accelerationG);
  if (prof->trackActivity) Serial.printf("Activity:%.2f ", activityLevel);
  if (fingerPresent && pulseBpm > 0) Serial.printf("BPM:%d ", pulseBpm);
  Serial.println();
}

// ------------------ ARDUINO ENTRY POINTS ------------------

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println("\n=== CHETAK STARTUP ===");

  pinMode(SOS_PIN, INPUT_PULLUP);
  pinMode(REPORT_PIN, INPUT_PULLUP);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  digitalWrite(RED_PIN, LOW);
  digitalWrite(GREEN_PIN, HIGH);

  if (ACTIVE_BUZZER) {
    pinMode(PIEZO_PIN, OUTPUT);
    digitalWrite(PIEZO_PIN, LOW);
  } else {
    if (!ledcAttach(PIEZO_PIN, 2000, 8)) {
      Serial.println("WARNING: piezo PWM attachment failed");
    }
    ledcWriteTone(PIEZO_PIN, 0);
  }

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(50);

  tryOledConnect();

#if USE_DS3231
  // MPU6050 must be at 0x69 (AD0 -> 3.3V) because the DS3231 uses 0x68.
  hasRtc = rtc.begin(&Wire);
  if (hasRtc && rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));  // set to compile time; set properly later
    Serial.println("RTC lost power: set to compile time. Set the correct local time!");
  }
  Serial.printf("RTC: %s\n", hasRtc ? "OK" : "NOT FOUND");
  uint8_t mpuAddress = i2cFound(0x69) ? 0x69 : 0;
#else
  uint8_t mpuAddress = i2cFound(0x68) ? 0x68 : (i2cFound(0x69) ? 0x69 : 0);
#endif
  if (mpuAddress) hasMpu = mpu.begin(mpuAddress, &Wire);
  if (hasMpu) {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  if (i2cFound(0x57)) {
    hasPulse = pulse.begin(Wire, I2C_SPEED_STANDARD);
    if (hasPulse) pulse.setup(50, 4, 2, 100, 411, 4096);
    if (!hasPulse) Serial.println("0x57 found, but MAX30102 initialization failed. Check actual chip: MAX30100 differs.");
  }

  if (i2cFound(0x5A)) hasTemp = irTemp.begin(0x5A, &Wire);

  gpsPort.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  camPort.begin(115200, SERIAL_8N1, CAM_RX, CAM_TX);
  wifiMaintain();
  updateSchedule(true);

  Serial.printf("CHETAK READY OLED=%d MPU6050=%d MAX30102=%d MLX90614=%d\n",
                hasOled, hasMpu, hasPulse, hasTemp);
  Serial.println("SOS=GPIO25 REPORT=GPIO26 RED=GPIO32 GREEN=GPIO33 PIEZO=GPIO27");
  Serial.println("Missing sensors remain OFFLINE; GPS and buttons still work.");
  drawOled();
}

void loop() {
  while (gpsPort.available()) gps.encode(gpsPort.read());
  readCamStatus();

  if (sos.wasPressed()) triggerEvent("SOS");
  if (reportButton.wasPressed()) triggerEvent("REPORT");

  updateBuzzer();
  updateLeds();
  updateSchedule();
  updateSensorReadings();
  wifiMaintain();

  // For an unconfigured endpoint, nothing is sent remotely.
  if (eventPending) transmitPendingEvent();

  if (!hasOled) tryOledConnect();
  if (hasOled && millis() - lastOledMs >= OLED_REFRESH_MS) {
    lastOledMs = millis();
    drawOled();
  }
  printDiagnostics();
  delay(5);
}