#include <Wire.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t OLED_SDA_PIN = 21;
constexpr uint8_t OLED_SCL_PIN = 22;
constexpr uint8_t LASER_PIN = 26;
constexpr uint8_t FLAME_PIN = 27;
constexpr uint8_t WATER_PIN = 32;
constexpr uint8_t MQ2_PIN = 34;
constexpr uint8_t LDR_PIN = 35;

constexpr int GAS_WARNING_THRESHOLD = 800;
constexpr int WATER_WET_THRESHOLD = 2800;
constexpr int WATER_DRY_THRESHOLD = 3400;
constexpr int DARK_THRESHOLD = 3300;
constexpr int LASER_BEAM_THRESHOLD = 1000;
constexpr unsigned long SAMPLE_INTERVAL_MS = 2000;
constexpr unsigned long MQ2_WARMUP_MS = 60000;

DHT dht(DHT_PIN, DHT11);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool oledReady = false;
bool laserOn = true;
bool waterWet = false;
bool waterKnown = false;
uint8_t oledAddress = 0;
unsigned long lastSampleMs = 0;

struct Readings {
  float temperature;
  float humidity;
  int gas;
  int flameRaw;
  int water;
  int light;
};

uint8_t findOledAddress() {
  for (uint8_t address = 1; address < 127; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] Found device at 0x%02X\n", address);
      if (address == 0x3C || address == 0x3D) return address;
    }
  }
  return 0;
}

Readings readAll() {
  return {
    dht.readTemperature(),
    dht.readHumidity(),
    analogRead(MQ2_PIN),
    digitalRead(FLAME_PIN),
    analogRead(WATER_PIN),
    analogRead(LDR_PIN)
  };
}

void updateWaterState(int value) {
  if (value <= WATER_WET_THRESHOLD) {
    waterWet = true;
    waterKnown = true;
  } else if (value >= WATER_DRY_THRESHOLD) {
    waterWet = false;
    waterKnown = true;
  }
}

void setLaser(bool on) {
  laserOn = on;
  digitalWrite(LASER_PIN, on ? HIGH : LOW);
  Serial.printf("[LASER] %s\n", on ? "ON" : "OFF");
}

void printReadings(const Readings& r) {
  const bool dhtOk = !isnan(r.temperature) && !isnan(r.humidity);
  const bool flameDetected = r.flameRaw == LOW;
  const bool gasWarning = millis() >= MQ2_WARMUP_MS && r.gas >= GAS_WARNING_THRESHOLD;
  const bool dark = r.light >= DARK_THRESHOLD;
  const bool beamBroken = laserOn && r.light >= LASER_BEAM_THRESHOLD;
  char temperature[12] = "null";
  char humidity[12] = "null";
  if (dhtOk) {
    snprintf(temperature, sizeof(temperature), "%.1f", r.temperature);
    snprintf(humidity, sizeof(humidity), "%.1f", r.humidity);
  }

  Serial.printf(
    "{\"ms\":%lu,\"dht_ok\":%s,\"temperature_c\":%s,\"humidity_pct\":%s,"
    "\"mq2_raw\":%d,\"gas_warning\":%s,\"mq2_warmup\":%s,"
    "\"flame_raw\":%d,\"flame_detected\":%s,"
    "\"water_raw\":%d,\"water_detected\":%s,"
    "\"ldr_raw\":%d,\"dark\":%s,\"laser\":%s,\"laser_beam_broken\":%s}\n",
    millis(), dhtOk ? "true" : "false", temperature, humidity,
    r.gas, gasWarning ? "true" : "false", millis() < MQ2_WARMUP_MS ? "true" : "false",
    r.flameRaw, flameDetected ? "true" : "false",
    r.water, waterKnown && waterWet ? "true" : "false",
    r.light, dark ? "true" : "false", laserOn ? "true" : "false", beamBroken ? "true" : "false"
  );
}

void updateDisplay(const Readings& r) {
  if (!oledReady) return;

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("SMART HOME TEST");
  if (isnan(r.temperature) || isnan(r.humidity)) display.println("DHT11: ERROR");
  else display.printf("T:%.1fC H:%.0f%%\n", r.temperature, r.humidity);
  display.printf("G:%4d L:%4d\n", r.gas, r.light);
  display.printf("W:%s F:%s\n", waterKnown ? (waterWet ? "WET" : "DRY") : "?", r.flameRaw == LOW ? "YES" : "NO");
  display.printf("LASER:%s BEAM:%s\n", laserOn ? "ON" : "OFF", !laserOn ? "OFF" : (r.light < LASER_BEAM_THRESHOLD ? "OK" : "ALRT"));
  display.display();
}

void printHelp() {
  Serial.println("Commands: STATUS | LASER ON | LASER OFF | SCAN | HELP");
}

void handleCommand(String command) {
  command.trim();
  command.toUpperCase();
  if (!command.length()) return;

  if (command == "STATUS") {
    Readings r = readAll();
    updateWaterState(r.water);
    printReadings(r);
    updateDisplay(r);
  } else if (command == "LASER ON") {
    setLaser(true);
  } else if (command == "LASER OFF") {
    setLaser(false);
  } else if (command == "SCAN") {
    oledAddress = findOledAddress();
    Serial.printf("[OLED] %s\n", oledAddress ? "DETECTED" : "NOT FOUND");
  } else if (command == "HELP") {
    printHelp();
  } else {
    Serial.println("[ERROR] Unknown command");
    printHelp();
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);
  pinMode(FLAME_PIN, INPUT);
  pinMode(LASER_PIN, OUTPUT);
  setLaser(true);
  Serial.println("\n=== ESP32 SMART HOME HARDWARE TEST ===");
  Serial.println("Board: ESP32 DevKit V1 | ADC range: 0..4095");
  Serial.println("Motion sensor removed; GPIO25 is unused.");

  analogReadResolution(12);
  analogSetPinAttenuation(MQ2_PIN, ADC_11db);
  analogSetPinAttenuation(WATER_PIN, ADC_11db);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);
  dht.begin();

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  oledAddress = findOledAddress();
  if (oledAddress) {
    oledReady = display.begin(SSD1306_SWITCHCAPVCC, oledAddress);
    if (oledReady) {
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
    }
  }
  Serial.printf("[OLED] %s%s\n", oledReady ? "READY @ " : "NOT FOUND", oledReady ? (oledAddress == 0x3C ? "0x3C" : "0x3D") : "");
  Serial.println("[MQ2] Allow at least 60 s warm-up before gas testing.");
  Serial.println("[CALIBRATION] Water: WET <=2800 / DRY >=3400 | Dark >=3300 | Beam broken >=1000 while laser ON.");
  printHelp();
}

void loop() {
  if (Serial.available()) handleCommand(Serial.readStringUntil('\n'));

  if (millis() - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = millis();
    Readings r = readAll();
    updateWaterState(r.water);
    printReadings(r);
    updateDisplay(r);
  }
}
