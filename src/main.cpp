#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include "web_dashboard.h"

// ============================================================================
// PROTOTIPE KOLIMATOR X-RAY OTOMATIS BERBASIS ESP32 (TUTUP KARDUS OTOMATIS)
// Komponen: ESP32 + 4 Servo (Mengarah ke Kanan Semua) + 2 Potensio + 1 LED + Tombol Uji
// Rentang Derajat Penutupan Kolimator: 0 - 90 Derajat (Horizontal & Vertikal)
// Website Dashboard SUDAH TERTANAM LANGSUNG DI DALAM MEMORI FLASH ESP32 (PROGMEM)!
// ============================================================================

// --- KONFIGURASI WIFI ---
// 1. Untuk Simulasi Wokwi: biarkan "Wokwi-GUEST" dan password ""
// 2. Untuk Hardware ESP32 Asli:
//    - Bisa langsung upload tanpa diubah! Jika "Wokwi-GUEST" tidak ditemukan, ESP32 otomatis
//      membuat WiFi Hotspot sendiri: SSID = "Kolimator-XRay-ESP32" | Pass = "12345678"
//      Lalu buka browser ke: http://192.168.4.1
//    - Atau ganti WIFI_SSID & WIFI_PASSWORD di bawah dengan WiFi Rumah / Hotspot HP Anda
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* AP_SSID       = "Kolimator-XRay-ESP32";
const char* AP_PASSWORD   = "12345678";
const int   WIFI_CHANNEL  = 6; // Mempercepat koneksi WiFi virtual Wokwi (<0.5 detik)

// --- KONFIGURASI MQTT LIVE SYNC (Menghubungkan Wokwi <-> Website Real-Time) ---
const char* MQTT_BROKER_1   = "broker.emqx.io";
const char* MQTT_BROKER_2   = "broker.hivemq.com";
const uint16_t MQTT_PORT    = 1883;
const char* TOPIC_STATE     = "kolimator/umpku2026/xray/state";
const char* TOPIC_CMD       = "kolimator/umpku2026/xray/cmd";

// --- DEFINISI PIN ESP32 (Bebas Konflik ADC2 & Strapping Boot) ---
// Sisi Input & Indikator (Header Kiri ESP32)
const int POT_H_PIN    = 34; // Potensiometer Horizontal (ADC1_CH6 - Aman saat WiFi Aktif)
const int POT_V_PIN    = 35; // Potensiometer Vertikal   (ADC1_CH7 - Aman saat WiFi Aktif)
const int BTN_LED_PIN  = 32; // Tombol Tekan Fisik LED di Wokwi (INPUT_PULLUP -> GND)
const int LED_PIN      = 26; // Output LED Kolimator / Modul Relay LED

// Sisi Aktuator 4 Servo Mengarah ke Kanan Semua (Header Kanan ESP32)
const int SERVO_H1_PIN = 18; // Servo Horizontal 1 (Kiri  - Sesuai Arah: 0 -> 90 deg)
const int SERVO_H2_PIN = 19; // Servo Horizontal 2 (Kanan - Dibalik:    90 -> 0 deg / 180 -> 90 deg)
const int SERVO_V1_PIN = 21; // Servo Vertikal 1   (Atas  - Sesuai Arah: 0 -> 90 deg)
const int SERVO_V2_PIN = 22; // Servo Vertikal 2   (Bawah - Dibalik:    90 -> 0 deg / 180 -> 90 deg)

// --- PARAMETER OPERASIONAL KOLIMATOR ---
const int DEG_MIN      = 0;   // 0 derajat penutupan = Kolimator Terbuka Penuh (100 mm)
const int DEG_MAX      = 90;  // 90 derajat penutupan = Kolimator Tertutup Penuh (0 mm)
const int POT_DEADBAND = 58;  // Toleransi noise ADC 12-bit (0..4095) agar Web & Pot tidak bentrok
const int PULSE_MIN_US = 544; // Lebar pulsa minimum presisi servo (0 derajat)
const int PULSE_MAX_US = 2400;// Lebar pulsa maksimum presisi servo (180 derajat)

// --- OBJEK PERANGKAT ---
Servo servoH1;
Servo servoH2;
Servo servoV1;
Servo servoV2;

WiFiClient espWifiClient;
PubSubClient mqttClient(espWifiClient);
WebServer webServer(80);

// --- VARIABEL STATUS SISTEM ---
int degH = 0;                 // Derajat Penutupan Horizontal (0 - 90)
int degV = 0;                 // Derajat Penutupan Vertikal   (0 - 90)
int angleH1 = 0;              // Sudut aktual Servo H1 (Sesuai Arah)
int angleH2 = 90;             // Sudut aktual Servo H2 (Dibalik)
int angleV1 = 0;              // Sudut aktual Servo V1 (Sesuai Arah)
int angleV2 = 90;             // Sudut aktual Servo V2 (Dibalik)
bool ledState = false;        // Status LED Kolimator (OFF / ON)
bool invertMode180 = false;   // false = Dibalik kuadran 90 (90 - deg), true = Dibalik penuh (180 - deg)
String activeSource = "INIT"; // Sumber kontrol terakhir: POT_FISIK, TOMBOL_WOKWI, WEB, SERIAL

int lastRawPotH = -1000;
int lastRawPotV = -1000;
bool potInitialized = false;

// Debounce tombol fisik Wokwi
bool lastBtnReading = HIGH;
bool stableBtnState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_MS = 45;

// Timer koneksi & telemetri
unsigned long lastMqttRetryMs  = 0;
unsigned long lastHeartbeatMs  = 0;
bool useSecondaryBroker        = false;
bool stateDirty                = false;

// ============================================================================
// FUNGSI HELPER KONVERSI & AKTUATOR SERVO (SEMUA SERVO MENGARAH KE KANAN)
// ============================================================================

int derajatKeMicros(int sudut) {
  sudut = constrain(sudut, 0, 180);
  return map(sudut, 0, 180, PULSE_MIN_US, PULSE_MAX_US);
}

int bacaPotStabil(int pin) {
  long total = 0;
  for (int i = 0; i < 16; i++) {
    total += analogRead(pin);
  }
  return (int)(total / 16);
}

void terapkanAktuator() {
  degH = constrain(degH, DEG_MIN, DEG_MAX);
  degV = constrain(degV, DEG_MIN, DEG_MAX);

  // Semua 4 servo fisiknya menghadap ke KANAN:
  // Pasangan Horizontal: H1 sesuai arah (0..90), H2 dibalik agar tutup kardus kanan bergerak berlawanan ke tengah
  angleH1 = degH;
  angleH2 = invertMode180 ? (180 - degH) : (90 - degH);

  // Pasangan Vertikal: V1 sesuai arah (0..90), V2 dibalik agar tutup kardus bawah bergerak berlawanan ke tengah
  angleV1 = degV;
  angleV2 = invertMode180 ? (180 - degV) : (90 - degV);

  servoH1.writeMicroseconds(derajatKeMicros(angleH1));
  servoH2.writeMicroseconds(derajatKeMicros(angleH2));
  servoV1.writeMicroseconds(derajatKeMicros(angleV1));
  servoV2.writeMicroseconds(derajatKeMicros(angleV2));

  digitalWrite(LED_PIN, ledState ? HIGH : LOW);
}

String buatJsonState() {
  int bukaanH_mm = map(90 - degH, 0, 90, 0, 100);
  int bukaanV_mm = map(90 - degV, 0, 90, 0, 100);
  String ipStr = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();

  String json = "{";
  json += "\"degH\":" + String(degH) + ",";
  json += "\"degV\":" + String(degV) + ",";
  json += "\"h1\":" + String(angleH1) + ",";
  json += "\"h2\":" + String(angleH2) + ",";
  json += "\"v1\":" + String(angleV1) + ",";
  json += "\"v2\":" + String(angleV2) + ",";
  json += "\"led\":" + String(ledState ? 1 : 0) + ",";
  json += "\"inv180\":" + String(invertMode180 ? 1 : 0) + ",";
  json += "\"openH_mm\":" + String(bukaanH_mm) + ",";
  json += "\"openV_mm\":" + String(bukaanV_mm) + ",";
  json += "\"mqtt\":" + String(mqttClient.connected() ? 1 : 0) + ",";
  json += "\"src\":\"" + activeSource + "\",";
  json += "\"ip\":\"" + ipStr + "\",";
  json += "\"uptime\":" + String(millis() / 1000);
  json += "}";
  return json;
}

void cetakStatusSerial() {
  Serial.printf(
    "[%s] Penutupan H:%2d° (H1:%2d° | H2-Balik:%3d°) | V:%2d° (V1:%2d° | V2-Balik:%3d°) | LED:%s\n",
    activeSource.c_str(),
    degH, angleH1, angleH2,
    degV, angleV1, angleV2,
    ledState ? "ON " : "OFF"
  );
}

void kirimStateMqtt() {
  if (mqttClient.connected()) {
    String payload = buatJsonState();
    mqttClient.publish(TOPIC_STATE, payload.c_str(), true);
  }
}

// ============================================================================
// PARSER JSON RINGAN (TANPA LIBRARY TAMBAHAN - ANTI KONFLIK MEMORI)
// ============================================================================

bool ambilIntJson(const String& body, const char* key, int& outVal) {
  String pattern = "\"" + String(key) + "\"";
  int idx = body.indexOf(pattern);
  if (idx < 0) return false;
  int colon = body.indexOf(':', idx + pattern.length());
  if (colon < 0) return false;
  int start = colon + 1;
  while (start < (int)body.length() && (body[start] == ' ' || body[start] == '\t')) start++;
  if (start >= (int)body.length()) return false;

  if (body.substring(start, start + 4) == "true") {
    outVal = 1;
    return true;
  }
  if (body.substring(start, start + 5) == "false") {
    outVal = 0;
    return true;
  }
  int end = start;
  if (body[end] == '-') end++;
  while (end < (int)body.length() && isDigit(body[end])) end++;
  if (end == start) return false;
  outVal = body.substring(start, end).toInt();
  return true;
}

void prosesPerintahJson(const String& payload, const char* defaultSrc) {
  int val = 0;
  bool berubah = false;

  if (ambilIntJson(payload, "sync", val) && val == 1) {
    kirimStateMqtt();
    return;
  }

  if (ambilIntJson(payload, "degH", val)) {
    int targetH = constrain(val, DEG_MIN, DEG_MAX);
    if (targetH != degH) { degH = targetH; berubah = true; }
  }
  if (ambilIntJson(payload, "degV", val)) {
    int targetV = constrain(val, DEG_MIN, DEG_MAX);
    if (targetV != degV) { degV = targetV; berubah = true; }
  }
  if (ambilIntJson(payload, "led", val)) {
    bool targetLed = (val != 0);
    if (targetLed != ledState) { ledState = targetLed; berubah = true; }
  }
  if (ambilIntJson(payload, "ledToggle", val) && val == 1) {
    ledState = !ledState;
    berubah = true;
  }
  if (ambilIntJson(payload, "inv180", val)) {
    bool targetInv = (val != 0);
    if (targetInv != invertMode180) { invertMode180 = targetInv; berubah = true; }
  }

  if (berubah) {
    activeSource = defaultSrc;
    terapkanAktuator();
    cetakStatusSerial();
    kirimStateMqtt();
  }
}

// ============================================================================
// MQTT & HTTP WEBSERVER HANDLERS
// ============================================================================

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String msg;
  msg.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  prosesPerintahJson(msg, "WEB_MQTT");
}

void tambahHeaderCors() {
  webServer.sendHeader("Access-Control-Allow-Origin", "*");
  webServer.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  webServer.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void setupHttpEndpoints() {
  // Halaman utama "/" menyajikan Website Dashboard Lengkap langsung dari memori Flash ESP32!
  webServer.on("/", HTTP_GET, []() {
    tambahHeaderCors();
    webServer.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  webServer.on("/api/state", HTTP_OPTIONS, []() {
    tambahHeaderCors();
    webServer.send(204);
  });

  webServer.on("/api/state", HTTP_GET, []() {
    tambahHeaderCors();
    webServer.send(200, "application/json", buatJsonState());
  });

  webServer.on("/api/control", HTTP_OPTIONS, []() {
    tambahHeaderCors();
    webServer.send(204);
  });

  webServer.on("/api/control", HTTP_ANY, []() {
    tambahHeaderCors();
    if (webServer.hasArg("plain") && webServer.arg("plain").length() > 0) {
      prosesPerintahJson(webServer.arg("plain"), "WEB_HTTP");
    } else {
      bool changed = false;
      if (webServer.hasArg("h")) { degH = constrain(webServer.arg("h").toInt(), DEG_MIN, DEG_MAX); changed = true; }
      if (webServer.hasArg("v")) { degV = constrain(webServer.arg("v").toInt(), DEG_MIN, DEG_MAX); changed = true; }
      if (webServer.hasArg("led")) { ledState = (webServer.arg("led").toInt() != 0); changed = true; }
      if (webServer.hasArg("toggleLed")) { ledState = !ledState; changed = true; }
      if (webServer.hasArg("inv180")) { invertMode180 = (webServer.arg("inv180").toInt() != 0); changed = true; }
      if (changed) {
        activeSource = "WEB_HTTP";
        terapkanAktuator();
        cetakStatusSerial();
        kirimStateMqtt();
      }
    }
    webServer.send(200, "application/json", buatJsonState());
  });

  webServer.begin();
}

void pastikanMqttTerhubung() {
  if (WiFi.status() != WL_CONNECTED || mqttClient.connected()) return;

  unsigned long now = millis();
  if (now - lastMqttRetryMs < 3500) return;
  lastMqttRetryMs = now;

  const char* broker = useSecondaryBroker ? MQTT_BROKER_2 : MQTT_BROKER_1;
  mqttClient.setServer(broker, MQTT_PORT);
  mqttClient.setCallback(onMqttMessage);
  mqttClient.setBufferSize(512);

  String clientId = "ESP32-Kolimator-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(random(1000, 9999));
  Serial.printf("[MQTT] Menghubungkan ke %s...\n", broker);

  if (mqttClient.connect(clientId.c_str())) {
    Serial.printf("[MQTT] TERHUBUNG ke %s! Topik: %s\n", broker, TOPIC_STATE);
    mqttClient.subscribe(TOPIC_CMD);
    kirimStateMqtt();
  } else {
    Serial.printf("[MQTT] Gagal (rc=%d), mencoba broker cadangan berikutnya...\n", mqttClient.state());
    useSecondaryBroker = !useSecondaryBroker;
  }
}

// ============================================================================
// PEMBACAAN INPUT FISIK (2 POTENSIOMETER, TOMBOL TEKAN WOKWI, & SERIAL)
// ============================================================================

void bacaInputPotensiometer() {
  int rawH = bacaPotStabil(POT_H_PIN);
  int rawV = bacaPotStabil(POT_V_PIN);

  if (!potInitialized) {
    lastRawPotH = rawH;
    lastRawPotV = rawV;
    degH = map(rawH, 0, 4095, DEG_MIN, DEG_MAX);
    degV = map(rawV, 0, 4095, DEG_MIN, DEG_MAX);
    potInitialized = true;
    activeSource = "POT_AWAL";
    terapkanAktuator();
    return;
  }

  bool potChanged = false;

  if (abs(rawH - lastRawPotH) > POT_DEADBAND) {
    lastRawPotH = rawH;
    int newDegH = constrain((int)map(rawH, 0, 4095, DEG_MIN, DEG_MAX), DEG_MIN, DEG_MAX);
    if (newDegH != degH) {
      degH = newDegH;
      potChanged = true;
    }
  }

  if (abs(rawV - lastRawPotV) > POT_DEADBAND) {
    lastRawPotV = rawV;
    int newDegV = constrain((int)map(rawV, 0, 4095, DEG_MIN, DEG_MAX), DEG_MIN, DEG_MAX);
    if (newDegV != degV) {
      degV = newDegV;
      potChanged = true;
    }
  }

  if (potChanged) {
    activeSource = "POT_WOKWI";
    terapkanAktuator();
    cetakStatusSerial();
    stateDirty = true;
  }
}

void bacaTombolTekanWokwi() {
  bool reading = digitalRead(BTN_LED_PIN);
  if (reading != lastBtnReading) {
    lastDebounceTime = millis();
  }
  if ((millis() - lastDebounceTime) > DEBOUNCE_MS) {
    if (reading != stableBtnState) {
      stableBtnState = reading;
      if (stableBtnState == LOW) { // Tombol ditekan (aktif LOW)
        ledState = !ledState;
        activeSource = "TOMBOL_WOKWI";
        terapkanAktuator();
        cetakStatusSerial();
        kirimStateMqtt();
      }
    }
  }
  lastBtnReading = reading;
}

void bacaPerintahSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.startsWith("{")) {
    prosesPerintahJson(cmd, "SERIAL_JSON");
    return;
  }

  cmd.toUpperCase();
  bool changed = false;
  if (cmd.startsWith("H")) {
    degH = constrain(cmd.substring(1).toInt(), DEG_MIN, DEG_MAX);
    changed = true;
  } else if (cmd.startsWith("V")) {
    degV = constrain(cmd.substring(1).toInt(), DEG_MIN, DEG_MAX);
    changed = true;
  } else if (cmd == "LED" || cmd == "L") {
    ledState = !ledState;
    changed = true;
  } else if (cmd == "OPEN") {
    degH = 0; degV = 0; changed = true;
  } else if (cmd == "CLOSE") {
    degH = 90; degV = 90; changed = true;
  } else if (cmd == "STATUS") {
    Serial.println(buatJsonState());
  }

  if (changed) {
    activeSource = "SERIAL";
    terapkanAktuator();
    cetakStatusSerial();
    kirimStateMqtt();
  }
}

// ============================================================================
// SETUP & LOOP UTAMA ESP32
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(150);

  Serial.println("\n============================================================");
  Serial.println("  SISTEM KOLIMATOR X-RAY OTOMATIS ESP32 (TUTUP KARDUS)");
  Serial.println("  4 Servo Mengarah Kanan | Sudut Penutupan: 0 - 90 Derajat");
  Serial.println("============================================================");

  // Konfigurasi resolusi ADC 12-bit (0..4095) & Pin I/O
  analogReadResolution(12);
  pinMode(POT_H_PIN, INPUT);
  pinMode(POT_V_PIN, INPUT);
  pinMode(BTN_LED_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Alokasi 4 Timer PWM Hardware ESP32 untuk 4 Servo
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  servoH1.setPeriodHertz(50);
  servoH2.setPeriodHertz(50);
  servoV1.setPeriodHertz(50);
  servoV2.setPeriodHertz(50);

  servoH1.attach(SERVO_H1_PIN, PULSE_MIN_US, PULSE_MAX_US);
  servoH2.attach(SERVO_H2_PIN, PULSE_MIN_US, PULSE_MAX_US);
  servoV1.attach(SERVO_V1_PIN, PULSE_MIN_US, PULSE_MAX_US);
  servoV2.attach(SERVO_V2_PIN, PULSE_MIN_US, PULSE_MAX_US);

  // Sinkronisasi awal posisi potensiometer
  bacaInputPotensiometer();
  cetakStatusSerial();

  // Koneksi WiFi (Jika SSID adalah Wokwi-GUEST gunakan channel 6 agar cepat di Wokwi)
  WiFi.mode(WIFI_STA);
  if (String(WIFI_SSID) == "Wokwi-GUEST") {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
  } else {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  Serial.printf("[WiFi] Menghubungkan ke '%s'", WIFI_SSID);

  unsigned long startWifi = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startWifi < 4500)) {
    delay(200);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WiFi] TERHUBUNG! Buka Website langsung di IP ESP32: http://");
    Serial.println(WiFi.localIP());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.println("[WiFi] Mode Hotspot Mandiri ESP32 Aktif!");
    Serial.printf("       -> Sambungkan HP/Laptop ke WiFi: %s (Password: %s)\n", AP_SSID, AP_PASSWORD);
    Serial.print("       -> Lalu buka Browser ke: http://");
    Serial.println(WiFi.softAPIP());
  }

  setupHttpEndpoints();
  pastikanMqttTerhubung();
  Serial.println("[READY] Silakan putar Potensio, tekan Tombol LED di Wokwi, atau kendalikan dari Website!");
}

void loop() {
  bacaInputPotensiometer();
  bacaTombolTekanWokwi();
  bacaPerintahSerial();

  webServer.handleClient();

  if (WiFi.status() == WL_CONNECTED) {
    pastikanMqttTerhubung();
    mqttClient.loop();
  }

  // Kirim update MQTT ter-throttle (maks 12x/detik saat potensio diputar cepat) + heartbeat tiap 4 detik
  unsigned long now = millis();
  if (stateDirty && (now - lastHeartbeatMs >= 80)) {
    stateDirty = false;
    lastHeartbeatMs = now;
    kirimStateMqtt();
  } else if (now - lastHeartbeatMs >= 4000) {
    lastHeartbeatMs = now;
    kirimStateMqtt();
  }

  delay(10);
}
