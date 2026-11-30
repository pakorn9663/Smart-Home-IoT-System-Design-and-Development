#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

constexpr uint8_t DHT_PIN = 4, OLED_SDA_PIN = 21, OLED_SCL_PIN = 22;
constexpr uint8_t LASER_PIN = 26, FLAME_PIN = 27;
constexpr uint8_t WATER_PIN = 32, MQ2_PIN = 34, LDR_PIN = 35;
constexpr int GAS_WARNING_THRESHOLD = 800;
constexpr int WATER_WET_THRESHOLD = 2800, WATER_DRY_THRESHOLD = 3400;
constexpr int DARK_THRESHOLD = 3300;
constexpr int LASER_BEAM_THRESHOLD = 1000;
constexpr unsigned long SAMPLE_MS = 500, MQ2_WARMUP_MS = 60000;

const char* DEVICE_ID = "esp32-01";
const char* TOPIC_TELEMETRY = "smarthome/home/esp32-01/telemetry";
const char* TOPIC_STATUS = "smarthome/home/esp32-01/status";
const char* TOPIC_LASER_SET = "smarthome/home/esp32-01/laser/set";
const char* TOPIC_LASER_STATUS = "smarthome/home/esp32-01/laser/status";

struct Readings { float temperature, humidity; int gas, flameRaw, water, light; };

WiFiClient networkClient;
PubSubClient mqtt(networkClient);
DHT dht(DHT_PIN, DHT11);
Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool oledReady = false, laserOn = true, waterWet = false;
bool waterKnown = false;
unsigned long lastSample = 0, lastWifiAttempt = 0, lastMqttAttempt = 0;
uint32_t sequenceNumber = 0;
char bootId[24];

Readings readAll() {
  return {dht.readTemperature(), dht.readHumidity(), analogRead(MQ2_PIN), digitalRead(FLAME_PIN), analogRead(WATER_PIN), analogRead(LDR_PIN)};
}

void updateWaterState(int value) {
  if (value <= WATER_WET_THRESHOLD) { waterWet = true; waterKnown = true; }
  else if (value >= WATER_DRY_THRESHOLD) { waterWet = false; waterKnown = true; }
}

void setLaser(bool on) {
  laserOn = on;
  digitalWrite(LASER_PIN, on ? HIGH : LOW);
  Serial.printf("[LASER] %s\n", on ? "ON" : "OFF");
}

void publishLaserStatus(const char* commandId = nullptr) {
  if (!mqtt.connected()) return;
  JsonDocument doc;
  doc["device_id"] = DEVICE_ID;
  doc["command_id"] = commandId;
  doc["laser"] = laserOn;
  doc["result"] = "applied";
  char payload[256];
  serializeJson(doc, payload, sizeof(payload));
  mqtt.publish(TOPIC_LASER_STATUS, payload, true);
}

void onMqttMessage(char* topic, byte* bytes, unsigned int length) {
  JsonDocument command;
  if (deserializeJson(command, bytes, length)) return;
  const char* value = command["command"] | "";
  const char* commandId = command["command_id"] | "";
  if (!strcmp(value, "ON")) setLaser(true);
  else if (!strcmp(value, "OFF")) setLaser(false);
  else return;
  publishLaserStatus(commandId);
}

void connectWifi() {
  if (WiFi.status() == WL_CONNECTED || millis() - lastWifiAttempt < 5000) return;
  lastWifiAttempt = millis();
  Serial.printf("[WIFI] Connecting to %s (status=%d)\n", WIFI_SSID, WiFi.status());
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void connectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected() || millis() - lastMqttAttempt < 5000) return;
  lastMqttAttempt = millis();
  JsonDocument lastWill;
  lastWill["device_id"] = DEVICE_ID; lastWill["boot_id"] = bootId; lastWill["online"] = false;
  char willPayload[160]; serializeJson(lastWill, willPayload, sizeof(willPayload));
  if (mqtt.connect(DEVICE_ID, MQTT_USERNAME, MQTT_PASSWORD, TOPIC_STATUS, 1, true, willPayload)) {
    mqtt.subscribe(TOPIC_LASER_SET, 1);
    JsonDocument status;
    status["device_id"] = DEVICE_ID; status["boot_id"] = bootId; status["online"] = true;
    char payload[160]; serializeJson(status, payload, sizeof(payload));
    mqtt.publish(TOPIC_STATUS, payload, true);
    publishLaserStatus();
    Serial.printf("[MQTT] Connected to %s:%d\n", MQTT_HOST, MQTT_PORT);
  } else Serial.printf("[MQTT] Connect failed rc=%d\n", mqtt.state());
}

void updateDisplay(const Readings& r) {
  if (!oledReady) return;
  display.clearDisplay(); display.setCursor(0, 0);
  display.printf("SMART HOME %s\n", mqtt.connected() ? "ONLINE" : "OFFLINE");
  if (isnan(r.temperature)) display.println("DHT11: ERROR");
  else display.printf("T:%.1fC H:%.0f%%\n", r.temperature, r.humidity);
  display.printf("G:%4d L:%4d\n", r.gas, r.light);
  display.printf("W:%s F:%s\n", waterKnown ? (waterWet ? "WET" : "DRY") : "?", r.flameRaw == LOW ? "YES" : "NO");
  display.printf("LASER:%s BEAM:%s\n", laserOn ? "ON" : "OFF", !laserOn ? "OFF" : (r.light < LASER_BEAM_THRESHOLD ? "OK" : "ALRT"));
  display.display();
}

void publishTelemetry(const Readings& r) {
  if (!mqtt.connected()) return;
  const bool dhtOk = !isnan(r.temperature) && !isnan(r.humidity);
  JsonDocument doc;
  doc["schema_version"] = 1; doc["device_id"] = DEVICE_ID; doc["boot_id"] = bootId;
  doc["seq"] = ++sequenceNumber; doc["uptime_ms"] = millis(); doc["laser"] = laserOn;
  JsonObject values = doc["readings"].to<JsonObject>();
  if (dhtOk) { values["temperature_c"] = r.temperature; values["humidity_pct"] = r.humidity; }
  else { values["temperature_c"] = nullptr; values["humidity_pct"] = nullptr; }
  values["mq2_raw"] = r.gas; values["water_raw"] = r.water; values["ldr_raw"] = r.light;
  JsonObject states = doc["states"].to<JsonObject>();
  states["gas_warning"] = millis() >= MQ2_WARMUP_MS && r.gas >= GAS_WARNING_THRESHOLD;
  states["flame_detected"] = r.flameRaw == LOW;
  states["water_detected"] = waterKnown ? waterWet : false;
  states["dark"] = r.light >= DARK_THRESHOLD;
  states["laser_beam_broken"] = laserOn && r.light >= LASER_BEAM_THRESHOLD;
  JsonObject quality = doc["quality"].to<JsonObject>();
  quality["dht"] = dhtOk ? "VALID" : "INVALID";
  quality["mq2"] = millis() < MQ2_WARMUP_MS ? "WARMING_UP" : "VALID";
  quality["flame"] = "VALID";
  quality["water"] = waterKnown ? "VALID" : "UNKNOWN"; quality["ldr"] = "VALID";
  char payload[1024];
  size_t size = serializeJson(doc, payload, sizeof(payload));
  mqtt.publish(TOPIC_TELEMETRY, reinterpret_cast<uint8_t*>(payload), size, false);
  serializeJson(doc, Serial); Serial.println();
}

void handleSerial() {
  if (!Serial.available()) return;
  String command = Serial.readStringUntil('\n'); command.trim(); command.toUpperCase();
  if (command == "LASER ON") { setLaser(true); publishLaserStatus(); }
  else if (command == "LASER OFF") { setLaser(false); publishLaserStatus(); }
  else if (command == "STATUS") { Readings r = readAll(); updateWaterState(r.water); publishTelemetry(r); updateDisplay(r); }
  else Serial.println("Commands: STATUS | LASER ON | LASER OFF");
}

void setup() {
  pinMode(FLAME_PIN, INPUT); pinMode(LASER_PIN, OUTPUT); setLaser(true);
  Serial.begin(115200); delay(500);
  snprintf(bootId, sizeof(bootId), "%08X-%08X", static_cast<uint32_t>(ESP.getEfuseMac()), esp_random());
  analogReadResolution(12); analogSetPinAttenuation(MQ2_PIN, ADC_11db); analogSetPinAttenuation(WATER_PIN, ADC_11db); analogSetPinAttenuation(LDR_PIN, ADC_11db);
  dht.begin(); Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  for (uint8_t address : {0x3C, 0x3D}) { Wire.beginTransmission(address); if (Wire.endTransmission() == 0) { oledReady = display.begin(SSD1306_SWITCHCAPVCC, address); break; } }
  if (oledReady) { display.setTextSize(1); display.setTextColor(SSD1306_WHITE); }
  WiFi.mode(WIFI_STA); WiFi.setSleep(false);
  int networks = WiFi.scanNetworks();
  bool targetFound = false;
  for (int i = 0; i < networks; ++i) if (WiFi.SSID(i) == WIFI_SSID) { Serial.printf("[WIFI] Found target RSSI=%d dBm encryption=%d\n", WiFi.RSSI(i), WiFi.encryptionType(i)); targetFound = true; }
  if (!targetFound) Serial.println("[WIFI] Target SSID not found in scan");
  WiFi.scanDelete();
  mqtt.setServer(MQTT_HOST, MQTT_PORT); mqtt.setCallback(onMqttMessage); mqtt.setBufferSize(1536);
  lastWifiAttempt = millis() - 5000; lastMqttAttempt = millis() - 5000;
  Serial.println("Smart Home firmware started");
}

void loop() {
  connectWifi(); connectMqtt(); mqtt.loop(); handleSerial();
  if (millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis(); Readings r = readAll(); updateWaterState(r.water); updateDisplay(r); publishTelemetry(r);
  }
}
