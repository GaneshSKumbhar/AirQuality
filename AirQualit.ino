/*
  ============================================================
   IoT Air Quality Monitoring System
   FIX: ESP32 Arduino Core v3.x — new ledc API
  ============================================================
  PIN CONNECTIONS:
    MQ135  → GPIO34
    DHT11  → GPIO4
    Buzzer → GPIO26  (passive buzzer)
  ============================================================
*/

#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include <DHT.h>

// ─── WiFi Credentials ────────────────────────────────────
#define WIFI_SSID       "Ganesh"
#define WIFI_PASSWORD   "123456783"

// ─── Firebase Credentials ────────────────────────────────
#define API_KEY         "AIzaSyCGp6rjwlFHhEFl-oNQ5wVFa92pIobw5RY"
#define DATABASE_URL    "https://airquality-ee8c9-default-rtdb.firebaseio.com/"
#define USER_EMAIL      "ganeshkumbhar638@gmail.com"
#define USER_PASSWORD   "ganesh123"

// ─── Pin Definitions ─────────────────────────────────────
#define MQ135_PIN       34
#define DHT_PIN         4
#define BUZZER_PIN      26
#define DHT_TYPE        DHT11

// ─── Thresholds ──────────────────────────────────────────
#define AQI_DANGEROUS   300
#define AQI_MODERATE    150
#define TEMP_MAX        40.0
#define HUMIDITY_MAX    90.0

// ─── Firebase Objects ────────────────────────────────────
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ─── DHT Sensor ──────────────────────────────────────────
DHT dht(DHT_PIN, DHT_TYPE);

// ─── Timing ──────────────────────────────────────────────
unsigned long sendDataPrevMillis = 0;
const unsigned long SEND_INTERVAL = 5000;
bool signupOK = false;

// ─── GLOBAL alert state ───────────────────────────────────
bool isDangerous = false;

// ─── Non-blocking buzzer state ────────────────────────────
unsigned long buzzerPrevMillis = 0;
int  buzzerBeepCount = 0;
bool buzzerToneOn    = false;
const int TOTAL_BEEPS = 3;

// ─── Passive Buzzer Helpers (ESP32 Core v3.x) ────────────
void toneOn(int freq) {
  ledcAttach(BUZZER_PIN, freq, 8);   // ✅ v3.x API: attach + freq in one call
  ledcWrite(BUZZER_PIN, 128);        // 50% duty cycle = loudest tone
}

void toneOff() {
  ledcWrite(BUZZER_PIN, 0);          // duty = 0 → silence
}

// ─── Non-blocking beep: 3 beeps, repeats every 5s ─────────
void handleBuzzer() {
  unsigned long now = millis();

  if (!isDangerous) {
    toneOff();
    buzzerBeepCount  = 0;
    buzzerToneOn     = false;
    buzzerPrevMillis = now;
    return;
  }

  if (buzzerBeepCount >= TOTAL_BEEPS) {
    toneOff();
    if (now - buzzerPrevMillis >= 5000) {
      buzzerBeepCount  = 0;
      buzzerPrevMillis = now;
    }
    return;
  }

  if (!buzzerToneOn) {
    if (now - buzzerPrevMillis >= 100) {   // 100ms OFF gap
      toneOn(2000);
      buzzerToneOn     = true;
      buzzerPrevMillis = now;
    }
  } else {
    if (now - buzzerPrevMillis >= 300) {   // 300ms ON beep
      toneOff();
      buzzerToneOn = false;
      buzzerBeepCount++;
      buzzerPrevMillis = now;
    }
  }
}

// ─── AQI Helpers ─────────────────────────────────────────
String getAQIStatus(int rawValue) {
  if (rawValue < AQI_MODERATE)  return "Good";
  if (rawValue < AQI_DANGEROUS) return "Moderate";
  return "Dangerous";
}

int getAQIScore(int rawValue) {
  return map(rawValue, 0, 4095, 0, 500);
}

// ─── Setup ───────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  // ✅ v3.x: just attach pin directly, no ledcSetup needed
  ledcAttach(BUZZER_PIN, 2000, 8);
  toneOff();

  // Startup beep — 2 tones confirm buzzer works
  toneOn(2000); delay(200); toneOff(); delay(100);
  toneOn(2500); delay(200); toneOff();

  dht.begin();
  delay(2000);

  // ── WiFi ─────────────────────────────────────────────
  Serial.printf("Connecting to WiFi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int t = 0;
  while (WiFi.status() != WL_CONNECTED && t < 30) {
    delay(500); Serial.print("."); t++;
  }
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("\n✅ WiFi OK! IP: %s\n", WiFi.localIP().toString().c_str());
  else
    Serial.println("\n❌ WiFi Failed!");

  // ── Firebase ─────────────────────────────────────────
  config.api_key      = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email     = USER_EMAIL;
  auth.user.password  = USER_PASSWORD;
  config.token_status_callback = tokenStatusCallback;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.print("Firebase signing in");
  while (auth.token.uid == "") { Serial.print("."); delay(1000); }
  Serial.printf("\n✅ Firebase OK! UID: %s\n", auth.token.uid.c_str());
  signupOK = true;

  Firebase.RTDB.setString(&fbdo, "/device/status", "online");
  Firebase.RTDB.setString(&fbdo, "/device/ip",     WiFi.localIP().toString());
  Firebase.RTDB.setString(&fbdo, "/device/name",   "ESP32-AirMonitor-01");
}

// ─── Main Loop ───────────────────────────────────────────
void loop() {

  // ✅ Buzzer runs every loop — non-blocking
  handleBuzzer();

  if (Firebase.ready() && signupOK &&
      (millis() - sendDataPrevMillis > SEND_INTERVAL || sendDataPrevMillis == 0)) {

    sendDataPrevMillis = millis();

    int    mq135Raw    = analogRead(MQ135_PIN);
    int    aqiScore    = getAQIScore(mq135Raw);
    String aqiStatus   = getAQIStatus(mq135Raw);
    float  temperature = dht.readTemperature();
    float  humidity    = dht.readHumidity();

    if (isnan(temperature)) temperature = 0.0;
    if (isnan(humidity))    humidity    = 0.0;

    isDangerous = (mq135Raw   >= AQI_DANGEROUS) ||
                  (temperature >  TEMP_MAX)      ||
                  (humidity    >  HUMIDITY_MAX);

    Serial.println("─────────────────────────────────────");
    Serial.printf("🌫️  MQ135 Raw:   %d\n",      mq135Raw);
    Serial.printf("📊  AQI Score:   %d\n",      aqiScore);
    Serial.printf("🏷️  AQI Status:  %s\n",      aqiStatus.c_str());
    Serial.printf("🌡️  Temperature: %.1f °C\n", temperature);
    Serial.printf("💧  Humidity:    %.1f %%\n",  humidity);
    Serial.printf("🚨  Alert:       %s\n",      isDangerous ? "YES ⚠️" : "No ✅");
    Serial.println("─────────────────────────────────────");

    Firebase.RTDB.setInt   (&fbdo, "/sensors/mq135_raw",   mq135Raw);
    Firebase.RTDB.setInt   (&fbdo, "/sensors/aqi_score",   aqiScore);
    Firebase.RTDB.setString(&fbdo, "/sensors/aqi_status",  aqiStatus);
    Firebase.RTDB.setFloat (&fbdo, "/sensors/temperature", temperature);
    Firebase.RTDB.setFloat (&fbdo, "/sensors/humidity",    humidity);
    Firebase.RTDB.setBool  (&fbdo, "/sensors/alert",       isDangerous);
    Firebase.RTDB.setInt   (&fbdo, "/sensors/timestamp",   (int)millis());

    FirebaseJson historyJson;
    historyJson.set("mq135_raw",   mq135Raw);
    historyJson.set("aqi_score",   aqiScore);
    historyJson.set("aqi_status",  aqiStatus.c_str());
    historyJson.set("temperature", temperature);
    historyJson.set("humidity",    humidity);
    historyJson.set("alert",       isDangerous);
    historyJson.set("timestamp",   (int)millis());
    Firebase.RTDB.setJSON(&fbdo, ("/history/" + String(millis())).c_str(), &historyJson);

    if (fbdo.errorReason() != "")
      Serial.printf("❌ Firebase Error: %s\n", fbdo.errorReason().c_str());
    else
      Serial.println("✅ Firebase sent!");
  }

  delay(10);
}