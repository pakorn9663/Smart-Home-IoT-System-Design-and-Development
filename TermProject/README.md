# Smart Home Safety & Monitoring System

ระบบ Smart Home แบบ end-to-end ใช้ ESP32 อ่าน DHT11, LDR, MQ-2, KY-026 และ Rain/Water Sensor แสดงสถานะบน OLED ส่งข้อมูลผ่าน MQTT ไปยัง FastAPI/MongoDB และแสดงบน React Dashboard ผู้ใช้สั่ง KY-008 Laser ON/OFF จากเว็บ และมีระบบรักษาความปลอดภัย Laser Beam Barrier แจ้งเตือนเมื่อลำแสงถูกตัด

## User Manual

### Features

- ดู Temperature, Humidity, Light, Gas/Smoke, Flame และ Water แบบใกล้ real-time
- ดูสถานะ ESP32 online/offline และเวลาข้อมูลล่าสุด
- ดูกราฟย้อนหลังและ event transitions
- สั่ง Laser ON/OFF จาก Dashboard พร้อมผลตอบรับจากบอร์ด
- แจ้งเตือนเมื่อลำแสง Laser ที่ส่อง LDR ถูกตัด (`Laser ON` และ LDR ≥1000)
- เล่น `alert.mp3` วนซ้ำเมื่อ Laser Beam ถูกตัด พร้อมปุ่มหยุดเสียงสำหรับเหตุการณ์ปัจจุบัน
- ดูสถานะสำคัญบน OLED เมื่ออยู่หน้าอุปกรณ์

### Starting the system

1. คัดลอก `.env.example` เป็น `.env` แล้วกำหนด `MQTT_PASSWORD` ให้ตรงกับ `mqtt/password_file` และ firmware
2. คัดลอก `esp32/smart_home/config.example.h` เป็น `config.h` แล้วใส่ Wi-Fi, IP ของ Docker host และ MQTT credential
3. เปิด Server:

```powershell
docker compose up -d --build
docker compose ps
```

4. Compile/upload `esp32/smart_home/smart_home.ino` สำหรับ `DOIT ESP32 DEVKIT V1`
5. เปิด Dashboard ที่ <http://localhost:8000> หรือ `http://<server-ip>:8000`

### Using the Dashboard

Badge ด้านบนแสดง ESP32 online/offline; cards แสดงค่าล่าสุด; Sensor history เลือก metric ได้; Recent events แสดง enter/clear; Laser ON/OFF จะปิดปุ่มชั่วคราวจน ESP32 acknowledgement หรือ timeout

### Stopping the system

```powershell
docker compose down
```

ข้อมูล MongoDB และ Mosquitto persistence อยู่ใน named volumes จึงไม่หายเมื่อใช้คำสั่งนี้

## Developer Manual

### Architecture

```text
Sensors -> ESP32 -> Wi-Fi/MQTT -> Mosquitto -> FastAPI collector -> MongoDB
                                                               -> React Dashboard
Dashboard -> FastAPI -> MQTT command -> ESP32 -> KY-008 -> MQTT acknowledgement
```

Docker มี 3 services: `mqtt`, `database`, `application`; application image build React แล้วเสิร์ฟ static assets จาก FastAPI

### Hardware and pin mapping

| Device | ESP32 pin | Interface |
|---|---:|---|
| DHT11 DATA | GPIO4 | Digital |
| OLED SDA / SCL | GPIO21 / GPIO22 | I²C, address 0x3C |
| KY-008 S / VCC / - | GPIO26 / 3V3 / GND | Digital output + power |
| KY-026 DO | GPIO27 | Digital active LOW |
| Rain/Water AO | GPIO32 | ADC1; wet value decreases |
| MQ-2 AO | GPIO34 | ADC1 input-only |
| LDR AO | GPIO35 | ADC1 input-only |

ทุกอุปกรณ์ใช้ GND ร่วม ตรวจแรงดันที่รุ่นโมดูลจริงก่อนเปลี่ยน supply; ESP32 ADC ต้องไม่รับเกิน 3.3V

### MQTT

Root: `smarthome/home/esp32-01`

| Topic suffix | Purpose |
|---|---|
| `/telemetry` | JSON snapshot ทุก 500 ms (DHT11 เปลี่ยนค่าช้ากว่า sensor analog ตามข้อจำกัดของ sensor/library) |
| `/status` | retained online/offline + LWT |
| `/laser/set` | `{command_id, command}` |
| `/laser/status` | retained applied state + acknowledgement |

Telemetry มี `schema_version`, `device_id`, `boot_id`, `seq`, `uptime_ms`, `readings`, `states`, `quality`, `laser`; `laser_beam_broken` เป็นจริงเมื่อ Laser เปิดและ LDR ≥1000 ส่วนค่า analog เป็น ADC raw 0–4095 ไม่ใช่ ppm/lux/เปอร์เซ็นต์น้ำ

### Database

Database `smarthome`: `sensor_readings`, `device_status`, `event_logs`, `commands` พร้อม unique indexes สำหรับ sample, device, event และ command

### API

```text
GET  /api/health
GET  /api/devices
GET  /api/devices/{device_id}
GET  /api/sensors/latest
GET  /api/sensors/history
GET  /api/events
POST /api/devices/{device_id}/command
GET  /api/commands/{command_id}
```

### Configuration

- `.env`: server MQTT password; ignored by Git
- `esp32/smart_home/config.h`: Wi-Fi/MQTT secrets; ignored by Git
- ตัวอย่างที่ส่งได้อยู่ใน `.env.example` และ `config.example.h`

### Build, run and logs

```powershell
docker compose build
docker compose up -d
docker compose logs -f application mqtt database
cd web
npm ci
npm run build
```

Frontend ใช้ React 19.3, TypeScript 7.0.2, Vite 8.3, Mantine 9.6.1 เป็น component system และ Tailwind 4.3 เป็น secondary styling layer

### Troubleshooting

- ESP32 ต่อ MQTT ไม่ได้: ตรวจว่า PC กับ ESP32 อยู่ Wi-Fi เดียวกัน, `MQTT_HOST` เป็น IPv4 ของ PC, port 1883 เปิด และ credential ตรงกัน
- COM5 ถูกใช้งาน: ปิด Arduino Serial Monitor ก่อน upload หรือเปิด port จากเครื่องมืออื่น
- Dashboard offline: ตรวจ `/api/health`, Compose services และ `last_seen`; stale มากกว่า 10 วินาทีถือ offline
- MQTT เข้าแต่ไม่มี DB record: ดู `docker compose logs application` และ schema JSON
- Laser command timeout: ตรวจ ESP32 online, topic `/laser/set`, command_id และ `/laser/status`

เอกสารเพิ่มเติมอยู่ใน `docs/`; ผลทดสอบและสิ่งที่ยังไม่ผ่านอยู่ใน `test/test_report.md`
