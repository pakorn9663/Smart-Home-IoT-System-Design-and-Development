# Smart Home Evidence and Presentation Guide

คู่มือนี้ใช้กับ Windows Command Prompt จากโฟลเดอร์:

```text
C:\Plum\Classes\Year 3 Term 1\Chananpo\IoT\Works\TermProject
```

## แก้ปัญหา E02: unterminated quoted string

สาเหตุ:

- หน้าต่าง `C:\...>` คือ Command Prompt ไม่ใช่ PowerShell
- Command Prompt ไม่ใช้ single quote เป็นตัวครอบข้อความ
- ชื่อคำสั่งต้องเป็น `mosquitto_sub` ไม่ใช่ `mosquitto\_sub`
- ชื่อตัวแปรต้องเป็น `$MQTT_PASSWORD` ไม่ใช่ `$MQTT\_PASSWORD`

คัดลอกคำสั่งนี้ไปวางใน Command Prompt ได้โดยตรง:

```bat
docker compose exec -T mqtt sh -c "mosquitto_sub -h localhost -u smarthome -P \"$MQTT_PASSWORD\" -t \"smarthome/home/esp32-01/telemetry\" -v -C 3"
```

ผลที่ถูกต้องต้องมี 3 บรรทัดลักษณะนี้:

```text
smarthome/home/esp32-01/telemetry {"schema_version":1,...}
```

คำสั่งจะจบเองหลังได้รับ 3 messages หากต้องหยุดก่อนให้กด `Ctrl+C`

## 1. เตรียมระบบก่อนเก็บหลักฐาน

1. เปิด Command Prompt ที่ project root
2. Build และเปิดระบบ:

```bat
docker compose up -d --build
docker compose ps
```

3. ตรวจว่า:

   - `application` เป็น `Up`
   - `mqtt` เป็น `healthy`
   - `database` เป็น `healthy`

4. เปิด Dashboard:

```text
http://localhost:8000/
```

5. เปิด Arduino Serial Monitor:

   - Port: COM5 หรือ port ปัจจุบัน
   - Baud: 115200

6. รอ MQ-2 warm-up อย่างน้อย 60 วินาที
7. เช็ด Water Sensor ให้แห้ง
8. จัด Laser ให้ส่อง LDR จน Dashboard แสดง `BEAM OK`
9. ใช้ `Win+Shift+S` จับภาพ
10. ห้ามให้ Wi-Fi password, MQTT password, `.env` หรือ `config.h` ปรากฏในภาพ

เก็บไฟล์ในโฟลเดอร์ `Screenshots`:

```text
Screenshots/
├── E01-serial-monitor.png
├── E02-mqtt-publish.png
├── E03-mqtt-subscribe.png
├── E04-docker-services.png
├── E05-database-records.png
├── E06-api-response.png
├── E07-dashboard.png
├── E08-actuator-before.png
├── E09-actuator-after.png
└── E10-end-to-end.png
```

## 2. หลักฐาน E01-E10

### E01 - Sensor Reading ผ่าน Serial Monitor

1. เปิด Serial Monitor ที่ 115200
2. รอให้เห็น JSON telemetry ต่อเนื่อง
3. บัง LDR หรือหยดน้ำเล็กน้อยบน Water Sensor
4. ตรวจว่า `ldr_raw` หรือ `water_raw` เปลี่ยน
5. จับภาพให้เห็น JSON อย่างน้อย 2-3 บรรทัด

คำอธิบายใต้ภาพ:

```text
Test: อ่านค่า Sensor ผ่าน Serial Monitor
Input: บัง LDR หรือหยดน้ำบน Water Sensor
Expected Result: ค่า ADC และสถานะเปลี่ยนตาม Input
Actual Result: Serial แสดงค่าและ JSON เปลี่ยนถูกต้อง
Status: PASS
```

### E02 - MQTT Publish จาก ESP32

รันใน Command Prompt:

```bat
docker compose exec -T mqtt sh -c "mosquitto_sub -h localhost -u smarthome -P \"$MQTT_PASSWORD\" -t \"smarthome/home/esp32-01/telemetry\" -v -C 3"
```

1. รอให้ได้ telemetry 3 รายการ
2. ตรวจว่ามี topic `smarthome/home/esp32-01/telemetry`
3. ตรวจ JSON มี `device_id`, `readings`, `states` และ `quality`
4. จับภาพ Command Prompt ทั้งหน้าต่าง

คำอธิบาย:

```text
Test: ESP32 Publish telemetry ผ่าน MQTT
Input: ESP32 อ่าน Sensor และส่ง telemetry
Expected Result: Broker ได้รับ /telemetry พร้อม JSON
Actual Result: Command Prompt แสดง telemetry จาก esp32-01 จำนวน 3 messages
Status: PASS
```

### E03 - MQTT Subscribe และ Laser acknowledgement

เปิด Command Prompt A แล้วรอรับ acknowledgement โดยไม่อ่าน retained message เก่า:

```bat
docker compose exec -T mqtt sh -c "mosquitto_sub -h localhost -u smarthome -P \"$MQTT_PASSWORD\" -t \"smarthome/home/esp32-01/laser/status\" -R -v -C 1"
```

เปิด Command Prompt B แล้วส่งคำสั่ง OFF:

```bat
docker compose exec -T mqtt sh -c "mosquitto_pub -h localhost -u smarthome -P \"$MQTT_PASSWORD\" -t \"smarthome/home/esp32-01/laser/set\" -m '{\"command_id\":\"evidence-off-01\",\"command\":\"OFF\"}'"
```

1. Command Prompt A ต้องได้ payload ที่มี:
   - `command_id: evidence-off-01`
   - `laser: false`
   - `result: applied`
2. Serial Monitor ต้องขึ้น `[LASER] OFF`
3. จัด Command Prompt A และ Serial Monitor ข้างกันแล้วจับภาพ
4. เปิด Laser กลับหลังจบ:

```bat
docker compose exec -T mqtt sh -c "mosquitto_pub -h localhost -u smarthome -P \"$MQTT_PASSWORD\" -t \"smarthome/home/esp32-01/laser/set\" -m '{\"command_id\":\"evidence-on-01\",\"command\":\"ON\"}'"
```

คำอธิบาย:

```text
Test: ESP32 Subscribe MQTT command
Input: Publish Laser OFF ไปยัง /laser/set
Expected Result: ESP32 ปิด Laser และตอบ /laser/status
Actual Result: Serial แสดง LASER OFF และ MQTT ได้ applied acknowledgement
Status: PASS
```

### E04 - Docker Compose Services

รัน:

```bat
docker compose ps
```

จับภาพให้เห็น:

- application: Up
- mqtt: healthy
- database: healthy
- Port 8000 และ 1883

คำอธิบาย:

```text
Test: Docker Compose services
Input: docker compose up -d --build
Expected Result: Services ที่ออกแบบทั้งหมดทำงาน
Actual Result: application Up, mqtt/database healthy
Status: PASS
```

### E05 - MongoDB Records

รันใน Command Prompt:

```bat
docker compose exec -T database mongosh --quiet smarthome --eval "db.sensor_readings.find({}, {_id:0,device_id:1,readings:1,states:1,received_at:1}).sort({received_at:-1}).limit(3).toArray()"
```

จับภาพให้เห็น:

- `device_id`
- `readings`
- `states`
- `received_at`

คำอธิบาย:

```text
Test: บันทึก Sensor ลง MongoDB
Input: ESP32 ส่ง telemetry
Expected Result: MongoDB มีข้อมูลล่าสุด
Actual Result: sensor_readings มี device, readings, states และ timestamp
Status: PASS
```

### E06 - Web API Response

รันใน Command Prompt:

```bat
powershell -NoProfile -Command "Invoke-RestMethod 'http://localhost:8000/api/sensors/latest?device_id=esp32-01' | ConvertTo-Json -Depth 8"
```

ตรวจว่าเห็น:

- `online: true`
- `stale: false`
- `readings`
- `states`
- `quality`
- `laser`

ตรวจ health เพิ่มได้ด้วย:

```bat
powershell -NoProfile -Command "Invoke-RestMethod 'http://localhost:8000/api/health' | ConvertTo-Json"
```

คำอธิบาย:

```text
Test: REST API ให้บริการข้อมูลล่าสุด
Input: GET /api/sensors/latest
Expected Result: API ส่งข้อมูล Sensor และสถานะ ESP32
Actual Result: ได้ JSON online, readings, states และ quality
Status: PASS
```

### E07 - Dashboard

1. เปิด `http://localhost:8000/`
2. ตรวจ Header แสดง `ESP32 ONLINE`
3. ตรวจ sensor cards มีค่าจริง
4. เลื่อนให้เห็น Laser control, Sensor history และ Recent events
5. จับภาพ Dashboard ให้ชัด หากหน้าจอยาวสามารถใช้ 2 ภาพประกอบในหัวข้อ E07

คำอธิบาย:

```text
Test: Dashboard แสดงข้อมูลล่าสุด
Input: เปิด Dashboard ขณะ ESP32 online
Expected Result: แสดง Sensor, status, graph, events และ control
Actual Result: Dashboard แสดงข้อมูลจริงและเวลาล่าสุด
Status: PASS
```

### E08 - Actuator ก่อนรับคำสั่ง ON

1. กด `Laser OFF` บน Dashboard
2. รอ notification `ESP32 acknowledged Laser OFF`
3. ตรวจ Laser Beam card แสดง `OFF`
4. ตรวจ Laser ทางกายภาพดับ
5. จับภาพ Dashboard และถ่ายภาพฮาร์ดแวร์ Laser ดับ

คำอธิบาย:

```text
Test: สถานะ Actuator ก่อนคำสั่ง ON
Input: Laser OFF
Expected Result: ไม่มีแสงและ Dashboard แสดง OFF
Actual Result: Laser ดับจริงและระบบรายงาน OFF
Status: PASS
```

### E09 - Actuator หลังรับคำสั่ง ON

1. จัด Laser ให้ส่อง LDR โดยไม่ส่องเข้าตาหรือกล้องโดยตรง
2. กด `Laser ON`
3. รอ notification `ESP32 acknowledged Laser ON`
4. ตรวจ Laser Beam card แสดง `ON` และ `BEAM OK`
5. จับภาพ Dashboard และถ่ายภาพแสง Laser จริง

คำอธิบาย:

```text
Test: Dashboard ควบคุม Laser ON
Input: กด Laser ON
Expected Result: ESP32 เปิด Laser และส่ง acknowledgement
Actual Result: Laser ติดจริง, Dashboard แสดง ON และ BEAM OK
Status: PASS
```

### E10 - End-to-End Test

#### Path A: Sensor -> Dashboard

1. เริ่มจาก Water Sensor แห้งและ Dashboard แสดง `DRY`
2. หยดน้ำเล็กน้อย
3. ตรวจ Serial ว่า `water_raw` ลดลง
4. ตรวจ Dashboard เปลี่ยนเป็น `WET`
5. ตรวจ Water alert ปรากฏ
6. ตรวจ Recent events เพิ่ม `water_detected ENTERED`
7. เช็ด Sensor และรอให้กลับ `DRY/CLEARED`

#### Path B: Dashboard -> Actuator

1. กด Laser OFF
2. ตรวจแสงดับและ acknowledgement
3. กด Laser ON
4. ตรวจแสงติดและ acknowledgement
5. บังลำแสง
6. ตรวจ `BEAM BROKEN`, Laser Beam alert และเสียง `alert.mp3`
7. กด `Turn off alert sound`
8. เอาวัตถุออกและตรวจ alert clear

จัดหน้าจอ Dashboard และ Serial/MQTT ข้างกันแล้วจับภาพ หรือทำภาพประกอบสองช่อง Path A/Path B

คำอธิบาย:

```text
Test: End-to-End IoT
Input: หยดน้ำ, สั่ง Laser ON และบังลำแสง
Expected Result: Sensor -> MQTT -> DB -> API -> Dashboard และ Dashboard -> MQTT -> ESP32 -> Laser
Actual Result: Water เปลี่ยนเป็น WET พร้อม alert; Laser เปิดพร้อม ack; beam alert และเสียงทำงาน
Status: PASS
```

## 3. Template คำอธิบายทุกภาพ

```markdown
### E0X - ชื่อหลักฐาน

- Test:
- Input:
- Expected Result:
- Actual Result:
- Status: PASS
```

อย่าเขียนเพียงว่า “ทำงานได้” ต้องระบุค่าหรือสถานะที่สังเกตจริง

## 4. ขั้นตอนการนำเสนอ

### 4.1 ก่อนเริ่ม 15-30 นาที

1. ตรวจ VCC/GND และสาย Sensor
2. เช็ด Water Sensor ให้แห้ง
3. จัด Laser ให้ตรง LDR และตรวจ `BEAM OK`
4. เปิด ESP32 และรอ MQ-2 warm-up
5. รัน `docker compose up -d`
6. ตรวจ `docker compose ps`
7. เปิด Dashboard, Serial Monitor และ Command Prompt สำหรับ MQTT
8. ทดสอบ Laser OFF/ON หนึ่งรอบ
9. ทดสอบเสียง beam alert และปุ่มปิดเสียง
10. เตรียมภาพ E01-E10 เป็นหลักฐานสำรอง
11. ปิด notification หรือหน้าต่างส่วนตัวที่ไม่เกี่ยวข้อง

### 4.2 ลำดับนำเสนอ

#### 1. Problem and solution - 30 วินาที

พูด:

> ระบบนี้ช่วยให้เจ้าของบ้านตรวจสอบอุณหภูมิ ความชื้น แสง ก๊าซ เปลวไฟ และน้ำรั่วจาก Dashboard เดียว พร้อมควบคุม Laser และตรวจการตัดลำแสงเพื่อใช้เป็นระบบรักษาความปลอดภัย

#### 2. Hardware - 1 นาที

แนะนำ:

- ESP32: controller
- DHT11: Temperature/Humidity
- MQ-2: Gas/Smoke raw level
- KY-026: Flame
- Water Sensor: Water leak
- LDR: Light และ Laser receiver
- KY-008: Actuator/Laser
- OLED: Local display
- HC-SR501: ถอดออกและใช้ Laser Beam Barrier แทน

#### 3. Architecture - 1 นาที

```text
Sensor -> ESP32 -> Wi-Fi -> MQTT -> FastAPI -> MongoDB -> Dashboard
Dashboard -> FastAPI -> MQTT -> ESP32 -> Laser
```

อธิบายว่าระบบสื่อสารได้สองทิศทาง

#### 4. Infrastructure - 1 นาที

1. แสดง `docker compose ps`
2. แสดง MQTT telemetry
3. แสดง MongoDB record
4. แสดง REST API response

อธิบาย:

- Mosquitto: MQTT broker
- FastAPI: Collector และ Web API
- MongoDB: History, events และ commands
- React: Dashboard

#### 5. Dashboard - 1 นาที

แสดง:

- ESP32 online/offline
- Sensor cards
- Multiple alerts
- Laser control
- History graph
- Event table
- Last update

#### 6. Sensor-to-Dashboard demo - 1-2 นาที

1. แสดง Water `DRY`
2. หยดน้ำ
3. แสดง Serial raw value ลดลง
4. แสดง Dashboard `WET` และ Water alert
5. แสดง event ENTERED
6. เช็ดให้แห้งและแสดง CLEARED

#### 7. Laser Beam alert and sound - 1 นาที

1. เปิด Laser และแสดง `BEAM OK`
2. ใช้วัตถุบังลำแสง
3. แสดง `BEAM BROKEN`
4. ให้เสียง alert เล่นวนซ้ำ
5. กด `Turn off alert sound`
6. เอาวัตถุออกและแสดง alert clear

หาก Browser ป้องกัน autoplay ให้กด `Play alert sound` และอธิบายว่า Browser ต้องได้รับ user interaction ก่อนเล่นเสียง

#### 8. Dashboard-to-Actuator demo - 1 นาที

1. กด Laser OFF
2. แสดง Laser ดับและ acknowledgement
3. กด Laser ON
4. แสดง Laser ติดและ acknowledgement

พูด:

> Dashboard ไม่รายงาน success ทันที แต่รอ acknowledgement จาก ESP32 ที่มี command_id ตรงกันก่อน

#### 9. Reliability - 30 วินาที

อธิบาย:

- MQTT reconnect อัตโนมัติ
- ข้อมูลเก่ากว่า 10 วินาทีแสดง offline
- Offline แล้ว active safety alerts ถูก pause
- Invalid DHT ส่ง null ไม่ส่ง 0
- MongoDB volume ทำให้ข้อมูลไม่หายเมื่อ restart container

#### 10. Conclusion - 30 วินาที

พูด:

> ระบบพิสูจน์ pipeline ครบทั้ง Sense, Communicate, Process, Store, Visualize, Control และ Act โดยข้อมูลเดินจาก Sensor ไปถึง Dashboard และคำสั่งเดินย้อนกลับจาก Dashboardไปยัง Laser จริง

## 5. แผนสำรองและ Troubleshooting

### E02 ขึ้น unterminated quoted string

- ตรวจว่าใช้คำสั่งในคู่มือแบบ double quote
- ลบ backslash หน้า underscore
- ชื่อที่ถูกคือ `mosquitto_sub` และ `$MQTT_PASSWORD`

### คำสั่งรอค้างโดยไม่มี telemetry

1. ตรวจ Dashboard ว่า ESP32 online
2. ตรวจ:

```bat
docker compose ps
```

3. ตรวจ health:

```bat
powershell -NoProfile -Command "Invoke-RestMethod 'http://localhost:8000/api/health' | ConvertTo-Json"
```

4. กด `Ctrl+C` แล้วลอง E02 ใหม่

### Dashboard แสดง ESP32 offline

1. ตรวจ Wi-Fi ของ ESP32
2. ตรวจ MQTT host IP ใน `config.h`
3. รอ reconnect ประมาณ 5-30 วินาที
4. ตรวจ Serial Monitor

### Browser ไม่เล่น alert.mp3

1. กดปุ่ม `Play alert sound` ใน Laser Beam alert
2. ตรวจ volume ของ Browser/Windows
3. Refresh หน้า แล้วคลิกหน้าเว็บหนึ่งครั้งก่อนทดสอบ beam

### Water ไม่กลับ DRY

1. เช็ดแผ่น Sensor
2. รอ `water_raw >= 3400`
3. ตรวจสาย AO -> GPIO32

### Laser ไม่เป็น BEAM OK

1. เปิด Laser
2. ปรับให้แสงตก LDR โดยตรง
3. ค่า `ldr_raw` ต้องต่ำกว่า 1000

### Live demo มีปัญหา

ใช้ภาพ E01-E10 อธิบาย Input, Expected และ Actual ที่ทดสอบไว้ อย่าแก้สายหรือโค้ดครั้งใหญ่ระหว่างนำเสนอ

