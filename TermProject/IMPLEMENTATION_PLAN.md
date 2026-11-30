# Implementation Status and Completion Plan

อ้างอิง `ใบงานโครงงานที่ 2.pdf` ครบ 28 หน้า  
ปรับปรุงล่าสุด: 16 กันยายน 2026  
Platform: ESP32 DevKit V1 + MQTT + FastAPI + MongoDB + React + Docker Compose

## 1. Scope ปัจจุบัน

ระบบใช้ DHT11, MQ-2, KY-026, Water Sensor และ LDR เป็น sensor, ใช้ OLED เป็น local display และใช้ KY-008 Laser เป็น actuator รวมทั้งทำ Laser Beam Barrier ด้วย Laser + LDR

HC-SR501 Motion Sensor ถูกถอดออกโดยสมบูรณ์ GPIO25 ไม่ใช้งาน และไม่มี Motion requirement/topic/card/event ในระบบปัจจุบัน ไม่ใช้ PM2.5, HC-SR04, Relay, Buzzer, Servo, Arduino หรือ ESP8266

## 2. End-to-end architecture

```text
DHT11 / MQ-2 / Flame / Water / LDR
                  |
                ESP32 + OLED
                  |
          Wi-Fi / MQTT telemetry
                  |
               Mosquitto
                  |
       FastAPI Collector and REST API
                  |
               MongoDB
                  |
            React Dashboard

Dashboard -> HTTP command -> FastAPI -> MQTT -> ESP32 -> KY-008 Laser
                                      <- acknowledgement <-
```

## 3. Current data contract

Root topic: `smarthome/home/esp32-01`

| Topic | Purpose |
|---|---|
| `/telemetry` | Sensor snapshot ทุก 500 ms |
| `/status` | Retained online/offline + LWT |
| `/laser/set` | Non-retained ON/OFF command |
| `/laser/status` | Retained applied state + command acknowledgement |

ไม่มี `/alert` topic Backend สร้าง event จาก state transition ใน telemetry และเก็บลง MongoDB

Threshold ปัจจุบัน:

- Gas warning: ADC >= 800 หลัง warm-up 60 วินาที
- Water WET: <= 2800, DRY: >= 3400
- Dark: LDR >= 3300
- Beam OK: Laser ON และ LDR < 1000
- Beam broken: Laser ON และ LDR >= 1000

## 4. Requirement coverage

| PDF requirement | Implementation / document | Status |
|---|---|---|
| Problem, stakeholders, scope, FR/NFR | `docs/requirements.md` | COMPLETE |
| วิเคราะห์อุปกรณ์ 16 รายการ | `docs/requirements.md` | COMPLETE |
| Use cases and architecture | `docs/design.md` | COMPLETE |
| Network IP/ports/Docker network | `docs/design.md` | COMPLETE สำหรับ network snapshot ปัจจุบัน |
| Hardware block/pins/wiring | `docs/hardware.md`, `HARDWARE_TUTORIAL.md` | COMPLETE |
| MQTT topics and JSON payload | `docs/mqtt-design.md` | COMPLETE |
| Database collections/fields/types/examples | `docs/database-design.md` | COMPLETE |
| REST endpoints/request/response/errors | `docs/api-design.md` | COMPLETE |
| Dashboard design | `docs/dashboard-design.md` | COMPLETE |
| Docker Compose architecture | `docker-compose.yml`, README | COMPLETE |
| Component and E2E tests | `test/test_report.md` | SOFTWARE PASS; physical evidence excluded |
| Requirement traceability | `test/traceability.md` | COMPLETE |
| User and Developer manuals | `README.md` | COMPLETE |
| Screenshot evidence 10 ประเภท | ไม่จัดทำในรอบนี้ตามคำสั่งผู้ใช้ | SKIPPED |
| Source ZIP | ไม่จัดทำในรอบนี้ตามคำสั่งผู้ใช้ | SKIPPED |
| YouTube demonstration | ต้องถ่ายและเผยแพร่โดยผู้ใช้ | SKIPPED |

## 5. Implementation phases

| Phase | Result |
|---|---|
| Sensor/actuator component tests | PASS ยกเว้นหลักฐานภาพ OLED/Laser |
| Wi-Fi and MQTT | PASS |
| Database and collector | PASS |
| REST API and command lifecycle | PASS |
| Dashboard monitoring/control/history | PASS |
| Sensor-to-Dashboard software path | PASS |
| Dashboard-to-ESP32 acknowledgement path | PASS |
| Physical OLED/Laser photo evidence | SKIPPED |
| Submission ZIP and YouTube | SKIPPED |

## 6. Verification commands

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32 esp32/smart_home
arduino-cli compile --fqbn esp32:esp32:esp32 ESP32_All_Sensors_Test
docker compose config --quiet
docker compose up -d --build
docker compose ps
python -m unittest -v test/test_live_api.py
cd web
npm run build
```

## 7. Definition of done for work possible on this machine

- Source and documents agree that Motion/PIR is removed
- Firmware, frontend and backend build successfully
- Compose services become healthy
- ESP32 telemetry reaches MQTT, database and API
- Dashboard shows latest/history/events and pauses alerts while offline
- Laser command reaches ESP32 and receives matching acknowledgement
- Requirements, designs and traceability match implementation
- Remaining photo/video/ZIP deliverables are clearly marked SKIPPED rather than falsely marked PASS

