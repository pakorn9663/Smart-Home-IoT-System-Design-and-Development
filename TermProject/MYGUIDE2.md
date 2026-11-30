# คู่มือ Demonstration และบทพูดนำเสนอ

## Smart Home Safety & Monitoring System

เอกสารนี้เป็นลำดับการสาธิตโครงงานตั้งแต่เตรียมระบบ เริ่มนำเสนอ ทดลอง Sensor แสดงเส้นทางข้อมูล ควบคุม Laser จนถึงสรุปโครงงาน สามารถใช้เป็น Script อ่านตามระหว่างนำเสนอได้

ระยะเวลาที่แนะนำ: **10–15 นาที**

---

## 1. เป้าหมายของการ Demonstration

การสาธิตต้องทำให้เห็นการทำงานครบสองทิศทาง:

```text
Sensor -> ESP32 -> Wi-Fi -> MQTT -> FastAPI -> MongoDB -> Dashboard

Dashboard -> FastAPI -> MQTT -> ESP32 -> KY-008 Laser
```

สิ่งที่ผู้ชมควรเห็นเมื่อสาธิตจบ:

1. ESP32 อ่านค่าจาก Sensor ได้จริง
2. ข้อมูลเดินทางผ่าน MQTT แบบใกล้ Real-time
3. Backend บันทึกข้อมูลลง MongoDB
4. Dashboard แสดงค่าปัจจุบัน กราฟ เหตุการณ์ และหลาย Alert พร้อมกันได้
5. Dashboard ควบคุม Laser ON/OFF ได้
6. LDR ตรวจจับเมื่อลำแสงถูกตัดและส่งเสียงแจ้งเตือน
7. ระบบรู้ว่า ESP32 Online หรือ Offline และไม่แสดง Alert เก่าขณะอุปกรณ์ Offline

---

## 2. ข้อมูลสำคัญที่ต้องจำ

| รายการ | ค่าในระบบปัจจุบัน |
| --- | --- |
| Board | ESP32 DevKit V1 / DOIT ESP32 DEVKIT V1 |
| Device ID | `esp32-01` |
| Dashboard | `http://localhost:8000/` |
| Serial Monitor | 115200 baud |
| Telemetry interval | ทุก 500 ms |
| Dashboard refresh | ทุก 500 ms |
| ESP32 Offline | ไม่มี Telemetry ใหม่เกิน 10 วินาที |
| MQ-2 warm-up | 60 วินาทีหลังเปิดบอร์ด |
| Gas warning | `mq2_raw >= 800` หลัง warm-up |
| Water WET | `water_raw <= 2800` |
| Water DRY | `water_raw >= 3400` |
| DARK | `ldr_raw >= 3300` |
| Laser BEAM OK | Laser ON และ `ldr_raw < 1000` |
| Laser BEAM BROKEN | Laser ON และ `ldr_raw >= 1000` |
| Flame detected | KY-026 ส่งค่า LOW หรือ `flame_raw = 0` |

หมายเหตุ: ค่า MQ-2, Water และ LDR เป็นค่า ADC raw ช่วง 0–4095 ไม่ใช่หน่วย ppm, lux หรือเปอร์เซ็นต์น้ำ

---

## 3. อุปกรณ์ที่ใช้ในการสาธิต

| อุปกรณ์ | หน้าที่ | การเชื่อมต่อหลัก |
| --- | --- | --- |
| ESP32 DevKit V1 | Controller อ่าน Sensor และสื่อสาร Wi-Fi/MQTT | USB เข้าคอมพิวเตอร์ |
| DHT11 | วัดอุณหภูมิและความชื้น | DATA → GPIO 4 |
| OLED SSD1306 | แสดงสถานะที่หน้าอุปกรณ์ | SDA → GPIO 21, SCL → GPIO 22 |
| MQ-2 | ตรวจระดับก๊าซและควัน | AO → GPIO 34 |
| KY-026 | ตรวจจับเปลวไฟ | DO → GPIO 27 |
| Water/Rain Sensor | ตรวจน้ำรั่วหรือน้ำหยด | AO → GPIO 32 |
| LDR | วัดแสงและรับลำแสง Laser | AO → GPIO 35 |
| KY-008 Laser | Actuator และต้นกำเนิด Laser Beam Barrier | S → GPIO 26 |

ทุกอุปกรณ์ใช้ GND ร่วมกัน และชุดปัจจุบันไม่มี HC-SR501 Motion Sensor

---

## 4. เตรียมก่อนวันนำเสนอ

### 4.1 ตรวจ Hardware

1. ตรวจสายทุกเส้นตาม `HARDWARE_TUTORIAL.md`
2. ตรวจว่า VCC ต่อ 3V3 และ GND ของทุกอุปกรณ์เชื่อมถึงกัน
3. ตรวจสาย Analog:
   - Water AO → GPIO 32
   - MQ-2 AO → GPIO 34
   - LDR AO → GPIO 35
4. ตรวจ Laser S → GPIO 26
5. ตรวจ DHT11 DATA → GPIO 4
6. ตรวจ OLED SDA/SCL → GPIO 21/22
7. วาง Laser ให้ส่องตรงกลาง LDR และยึดตำแหน่งไม่ให้ขยับง่าย
8. เช็ด Water Sensor ให้แห้งก่อนเปิดระบบ
9. เตรียมทิชชูหรือผ้าแห้งสำหรับเช็ด Water Sensor
10. เตรียมวัตถุทึบขนาดเล็กสำหรับบังลำแสง

### 4.2 ตรวจ Software

เปิด Command Prompt ที่โฟลเดอร์โครงงาน:

```bat
cd /d "C:\Plum\Classes\Year 3 Term 1\Chananpo\IoT\Works\TermProject"
```

Build และเปิดระบบ:

```bat
docker compose up -d --build
docker compose ps
```

ผลที่ควรเห็น:

- `application` เป็น `Up`
- `mqtt` เป็น `Up` และ `healthy`
- `database` เป็น `Up` และ `healthy`
- Application เปิด Port 8000
- MQTT เปิด Port 1883

ตรวจ API:

```bat
powershell -NoProfile -Command "Invoke-RestMethod 'http://localhost:8000/api/health' | ConvertTo-Json"
```

ผลที่ควรเห็น:

```text
application: ok
database: ok
mqtt: connected
```

### 4.3 เตรียมหน้าต่างบนคอมพิวเตอร์

เปิดหน้าต่างต่อไปนี้ไว้ล่วงหน้า:

1. Arduino IDE พร้อม Serial Monitor ที่ 115200 baud
2. Browser เปิด `http://localhost:8000/`
3. Command Prompt ที่ Project root
4. Command Prompt อีกหน้าต่างสำหรับดู MQTT
5. โฟลเดอร์ `Screenshots` สำหรับใช้เป็นหลักฐานสำรอง

จัดหน้าต่างให้สลับได้ง่าย:

```text
หน้าต่าง 1: Dashboard
หน้าต่าง 2: Arduino Serial Monitor
หน้าต่าง 3: Command Prompt / Docker / MQTT
หน้าต่าง 4: หลักฐาน E01-E10
```

### 4.4 เปิด ESP32 และตั้งค่าพื้นฐาน

1. เสียบ USB ของ ESP32
2. หากมี Firmware อยู่แล้ว ไม่ต้อง Upload ซ้ำ
3. เปิด Serial Monitor ที่ 115200
4. รอให้ ESP32 เชื่อม Wi-Fi และ MQTT
5. รอ MQ-2 อย่างน้อย 60 วินาทีจนพ้น `WARMING_UP`
6. ตรวจ Dashboard แสดง `ESP32 ONLINE`
7. เปิด Laser และปรับให้ Dashboard แสดง `BEAM OK`
8. ทดสอบ Water, Flame และ Laser อย่างละหนึ่งรอบก่อนครูมาถึง
9. ตรวจระดับเสียงคอมพิวเตอร์และทดสอบ `alert.mp3`

---

## 5. ลำดับ Demonstration ตั้งแต่เริ่มต้นถึงจบ

## ขั้นที่ 1 — กล่าวเปิดและแนะนำปัญหา

เวลา: 30–45 วินาที

### สิ่งที่ทำ

- ยืนให้เห็นทั้งชุด Hardware และ Dashboard
- ยังไม่ต้องจับ Sensor

### Script พูด

> สวัสดีครับ วันนี้ผมจะนำเสนอ Smart Home Safety and Monitoring System ระบบนี้สร้างขึ้นเพื่อรวมการตรวจสอบสภาพแวดล้อมและความปลอดภัยภายในบ้านไว้ใน Dashboard เดียว ผู้ใช้สามารถดูอุณหภูมิ ความชื้น แสง ก๊าซหรือควัน เปลวไฟ และน้ำรั่วได้แบบใกล้ Real-time รวมทั้งควบคุม Laser และตรวจจับเมื่อมีวัตถุเดินตัดลำแสงได้ครับ

> จุดสำคัญของโครงงานคือระบบทำงานสองทิศทาง ข้อมูลเดินทางจาก Sensor ไปยัง Dashboard และคำสั่งควบคุมเดินทางจาก Dashboard กลับมาที่อุปกรณ์จริงครับ

---

## ขั้นที่ 2 — อธิบายภาพรวม Architecture

เวลา: 45–60 วินาที

### สิ่งที่ทำ

- ชี้จาก Sensor ไป ESP32
- ชี้ไปที่คอมพิวเตอร์และ Dashboard
- แสดงแผนผังนี้จากเอกสารหรือพูดตามลำดับ

```text
Sensors -> ESP32 -> MQTT -> FastAPI -> MongoDB -> React Dashboard
React Dashboard -> FastAPI -> MQTT -> ESP32 -> Laser
```

### Script พูด

> Sensor ทุกตัวเชื่อมต่อกับ ESP32 โดย ESP32 จะอ่านค่าและส่ง Telemetry ทุกประมาณ 500 มิลลิวินาทีผ่าน Wi-Fi ด้วย MQTT ข้อมูลจะเข้าสู่ Mosquitto Broker จากนั้น FastAPI จะรับข้อมูล ประมวลผล และบันทึกลง MongoDB ส่วน React Dashboard จะเรียก API เพื่อแสดงค่าล่าสุด กราฟ และประวัติเหตุการณ์ครับ

> ในทิศทางกลับกัน เมื่อผู้ใช้กด Laser ON หรือ OFF ที่ Dashboard คำสั่งจะถูกส่งผ่าน FastAPI และ MQTT ไปยัง ESP32 ระบบจะถือว่าคำสั่งสำเร็จก็ต่อเมื่อ ESP32 ส่ง Acknowledgement กลับมาแล้วครับ

---

## ขั้นที่ 3 — แนะนำ Hardware ทีละตัว

เวลา: 1–2 นาที

### สิ่งที่ทำและ Script พูด

ชี้ ESP32:

> ตัวควบคุมหลักคือ ESP32 DevKit V1 ทำหน้าที่อ่าน Sensor ตัดสินสถานะเบื้องต้น แสดงผลบน OLED และสื่อสารผ่าน Wi-Fi กับ MQTT Broker ครับ

ชี้ DHT11:

> DHT11 ใช้วัดอุณหภูมิและความชื้น เชื่อมต่อที่ GPIO 4 ครับ

ชี้ MQ-2:

> MQ-2 ใช้ตรวจการเปลี่ยนแปลงของระดับก๊าซและควัน เชื่อมต่อ Analog ที่ GPIO 34 ค่าแสดงเป็น ADC raw และต้อง Warm-up อย่างน้อย 60 วินาทีก่อนทดสอบครับ

ชี้ KY-026:

> KY-026 ใช้ตรวจจับรังสีอินฟราเรดจากเปลวไฟ โดยส่งสัญญาณ Digital เข้า GPIO 27 ครับ

ชี้ Water Sensor:

> Water Sensor ใช้ตรวจน้ำหยดหรือน้ำรั่ว เชื่อมต่อ Analog ที่ GPIO 32 เมื่อมีน้ำ ค่าที่อ่านได้จะลดลงครับ

ชี้ LDR และ Laser:

> LDR ที่ GPIO 35 มีสองหน้าที่ คือวัดแสงในห้องและรับลำแสงจาก KY-008 Laser ส่วน Laser เชื่อมต่อ GPIO 26 และควบคุมเปิดปิดจาก Dashboard ได้ เมื่อลำแสงถูกขวาง LDR จะตรวจพบการเปลี่ยนแปลงและระบบจะแจ้งเตือนครับ

ชี้ OLED:

> OLED เชื่อมต่อแบบ I-squared-C ที่ GPIO 21 และ 22 ใช้ดูสถานะสำคัญได้โดยไม่ต้องเปิดหน้าเว็บครับ

ปิดท้าย:

> ระบบเวอร์ชันนี้ถอด PIR Motion Sensor ออก และใช้ Laser Beam Barrier เป็นตัวตรวจจับการเดินผ่านแทนครับ

---

## ขั้นที่ 4 — แสดงว่า Infrastructure ทำงาน

เวลา: 45–60 วินาที

### สิ่งที่ทำ

ใน Command Prompt รัน:

```bat
docker compose ps
```

ชี้ให้เห็น `application`, `mqtt` และ `database`

### Script พูด

> ฝั่ง Server ทำงานด้วย Docker Compose ทั้งหมดสาม Service ได้แก่ Mosquitto สำหรับ MQTT, MongoDB สำหรับเก็บข้อมูล และ Application ซึ่งรวม FastAPI กับหน้า React Dashboard ครับ ตอนนี้ทุก Service ทำงาน และ MQTT กับ Database อยู่ในสถานะ Healthy

แสดง Health API:

```bat
powershell -NoProfile -Command "Invoke-RestMethod 'http://localhost:8000/api/health' | ConvertTo-Json"
```

### Script พูด

> Health API ยืนยันว่า Application และ Database พร้อมใช้งาน และ Application เชื่อมต่อ MQTT Broker สำเร็จครับ

---

## ขั้นที่ 5 — แสดงข้อมูลจาก ESP32 ผ่าน Serial และ MQTT

เวลา: 1 นาที

### 5.1 แสดง Serial Monitor

เปิด Arduino Serial Monitor และชี้ JSON ที่เปลี่ยนต่อเนื่อง

### Script พูด

> หน้าต่างนี้คือ Serial Monitor ของ ESP32 ข้อมูลหนึ่งชุดประกอบด้วยค่า Sensor สถานะ Alert คุณภาพข้อมูล และสถานะ Laser จะเห็นว่าข้อมูลถูกสร้างต่อเนื่องประมาณทุกครึ่งวินาทีครับ

> ค่า Analog อยู่ในช่วง 0 ถึง 4095 ส่วน DHT11 จะเปลี่ยนช้ากว่า Sensor Analog ตามข้อจำกัดของตัว Sensor ครับ

### 5.2 แสดง MQTT Telemetry

รันใน Command Prompt:

```bat
docker compose exec -T mqtt sh -c "mosquitto_sub -h localhost -u smarthome -P \"$MQTT_PASSWORD\" -t \"smarthome/home/esp32-01/telemetry\" -v -C 3"
```

รอให้ได้ 3 ข้อความและคำสั่งจบเอง

### Script พูด

> ต่อไปเป็นข้อมูลชุดเดียวกันที่เดินทางผ่าน MQTT Topic ชื่อ smarthome/home/esp32-01/telemetry คำสั่งนี้รอรับสาม Message จาก Broker จะเห็น Device ID, Readings, States และ Quality แสดงว่าข้อมูลออกจาก ESP32 มาถึงระบบ Server แล้วครับ

---

## ขั้นที่ 6 — แสดง Dashboard ในสถานะปกติ

เวลา: 45 วินาที

### สิ่งที่ทำ

1. เปิด `http://localhost:8000/`
2. ชี้ `ESP32 ONLINE`
3. ชี้เวลาข้อมูลล่าสุด
4. ชี้ Sensor cards
5. เลื่อนให้เห็น Laser control, Sensor history และ Recent events

### Script พูด

> Dashboard แสดงว่า ESP32 Online พร้อมเวลาที่รับข้อมูลล่าสุด การ์ดแต่ละใบใช้สีตามสถานะจริง เช่น ค่าปกติ คำเตือน น้ำเปียก หรือ Beam Broken ด้านล่างสามารถเลือกดูกราฟย้อนหลังของ Sensor และดู Event ว่าเหตุการณ์เริ่มหรือสิ้นสุดเมื่อใดได้ครับ

> Dashboard โหลดข้อมูลใหม่ทุกประมาณ 500 มิลลิวินาที จึงตอบสนองต่อ Sensor ได้ใกล้ Real-time ครับ

---

## ขั้นที่ 7 — Demonstrate Laser OFF

เวลา: 30–45 วินาที

### สิ่งที่ทำ

1. ชี้ว่า Laser กำลัง ON
2. กดปุ่ม `Laser OFF`
3. รอ Notification `ESP32 acknowledged Laser OFF`
4. ชี้โมดูล KY-008 ที่ดับ
5. ชี้การ์ด Laser Beam ที่แสดง `OFF`

### สิ่งที่ต้องเห็น

- ปุ่มรอผลขณะคำสั่งกำลังทำงาน
- Notification ยืนยันจาก ESP32
- Laser ดับจริง
- การ์ดแสดง `OFF`
- ไม่มี Beam Broken Alert ขณะ Laser ปิด

### Script พูด

> ต่อไปเป็นการควบคุม Actuator จาก Dashboard เมื่อผมกด Laser OFF ระบบจะไม่แสดงว่าสำเร็จทันที แต่จะรอ Acknowledgement จาก ESP32 ก่อนครับ

> ตอนนี้ ESP32 ยืนยันคำสั่งแล้ว GPIO 26 ถูกปิด โมดูล Laser ดับ และ Dashboard แสดง OFF ขณะ Laser ปิด ระบบจะไม่แจ้ง Beam Broken เพราะไม่มีลำแสงที่ต้องเฝ้าระวังครับ

---

## ขั้นที่ 8 — Demonstrate Laser ON และ BEAM OK

เวลา: 30–45 วินาที

### สิ่งที่ทำ

1. ตรวจว่า Laser หันตรงไปยัง LDR
2. กด `Laser ON`
3. รอ Notification `ESP32 acknowledged Laser ON`
4. ชี้แสงจาก KY-008 ที่ตกบน LDR
5. ชี้ค่า LDR ซึ่งควรต่ำกว่า 1000
6. ชี้สถานะ `ON` และ `BEAM OK`

### Script พูด

> เมื่อกด Laser ON คำสั่งจะเดินทางจาก Dashboard ผ่าน FastAPI และ MQTT ไปยัง ESP32 หลังจาก ESP32 เปิด GPIO 26 แล้วจะส่ง Acknowledgement กลับมาครับ

> ตอนนี้ Laser เปิดและส่องตรง LDR ค่า LDR ต่ำกว่า 1000 ระบบจึงแสดง BEAM OK หมายถึงแนวป้องกันยังไม่ถูกตัดครับ

ข้อควรระวัง: ห้ามหัน Laser เข้าตาหรือกล้องโดยตรง ให้ส่องเฉพาะ LDR

---

## ขั้นที่ 9 — Demonstrate Laser Beam Alert และเสียง

เวลา: 45–60 วินาที

### สิ่งที่ทำ

1. เริ่มจาก Laser `ON` และ `BEAM OK`
2. ใช้วัตถุทึบบังระหว่าง Laser กับ LDR
3. รอค่า LDR เพิ่มถึง 1000 หรือสูงกว่า
4. แสดง `BEAM BROKEN`
5. ให้เสียง `alert.mp3` เล่นวนซ้ำ
6. ชี้ Alert `Laser beam interrupted`
7. กด `Turn off alert sound`
8. แสดงว่าเสียงหยุดแต่ Alert ยังอยู่ เพราะลำแสงยังถูกบัง
9. เอาวัตถุออก
10. แสดงว่า `BEAM OK` และ Alert หาย

### Script พูด

> Laser และ LDR ทำงานร่วมกันเป็น Laser Beam Barrier ตอนนี้ลำแสงตกบน LDR จึงเป็น BEAM OK เมื่อผมใช้วัตถุบังลำแสง ค่า LDR จะเพิ่มเกิน 1000 และระบบเปลี่ยนเป็น BEAM BROKEN ครับ

> Dashboard แสดง Laser Beam Alert และเล่นเสียง alert แบบวนซ้ำ ผู้ใช้สามารถกด Turn off alert sound เพื่อหยุดเสียงของเหตุการณ์ปัจจุบันได้ แต่ Alert ยังแสดงอยู่จนกว่าจะเอาสิ่งกีดขวางออกครับ

> เมื่อผมเอาวัตถุออก ลำแสงกลับถึง LDR ระบบเปลี่ยนเป็น BEAM OK และปิด Alert อัตโนมัติครับ

หาก Browser ป้องกันการเล่นเสียงอัตโนมัติ ให้กด `Play alert sound` แล้วพูด:

> Browser ต้องได้รับการกดจากผู้ใช้ก่อนจึงอนุญาตให้เล่นเสียง ตอนนี้เมื่อกด Play alert sound เสียงแจ้งเตือนจะทำงานตามปกติครับ

---

## ขั้นที่ 10 — Demonstrate LDR Light Sensor

เวลา: 30–45 วินาที

### สิ่งที่ทำ

1. กด `Laser OFF` เพื่อแยกการทดสอบแสงห้องออกจากลำแสง Laser
2. แสดงค่า LDR ในสภาพแสงปกติ
3. ใช้มือหรือวัตถุทึบบัง LDR
4. รอค่าขึ้นจนถึงประมาณ 3300 หรือสูงกว่า
5. เอามือออกและสังเกตค่าลดลง

### สิ่งที่ต้องเห็น

- เมื่อสว่าง ค่า LDR ต่ำกว่าเกณฑ์และแสดง `BRIGHT`
- เมื่อบังแสง ค่า LDR เพิ่มขึ้น และเมื่อถึง 3300 จะแสดง `DARK`

### Script พูด

> หลังจากทดสอบ LDR ในหน้าที่รับลำแสง Laser แล้ว ต่อไปจะทดสอบหน้าที่วัดแสงในห้องครับ ผมปิด Laser ก่อนเพื่อไม่ให้ลำแสงรบกวนค่าการทดสอบ

> LDR ของโมดูลนี้เมื่อรับแสงมาก ค่า ADC จะลดลง และเมื่อมืดหรือถูกบัง ค่าจะเพิ่มขึ้น ระบบตั้งเกณฑ์ Dark ไว้ที่ 3300 ตอนนี้เมื่อผมบัง Sensor ค่าจะเพิ่มและสถานะเปลี่ยนเป็น DARK เมื่อเอามือออกค่าจะลดและกลับเป็น BRIGHT ครับ

หลังทดสอบ ให้กด `Laser ON` และจัดลำแสงกลับให้แสดง `BEAM OK`

---

## ขั้นที่ 11 — Demonstrate DHT11

เวลา: 30–45 วินาที

### สิ่งที่ทำ

1. ชี้ค่า Temperature และ Humidity บน Dashboard
2. ใช้มืออุ่นหรือเป่าลมห่าง ๆ บริเวณ DHT11 ชั่วครู่
3. รอให้ค่าปรับตามรอบอ่านของ DHT11
4. ไม่ต้องรอให้ค่าเปลี่ยนมาก

### สิ่งที่ต้องเห็น

- Temperature และ Humidity เป็นตัวเลข
- Badge แสดง `VALID`
- ค่าอาจเปลี่ยนช้ากว่า Analog Sensor

### Script พูด

> การ์ดสองใบนี้มาจาก DHT11 ใช้วัดอุณหภูมิเป็นองศาเซลเซียสและความชื้นเป็นเปอร์เซ็นต์ สถานะ VALID หมายถึง ESP32 อ่านค่าจาก Sensor ได้ถูกต้อง DHT11 มีรอบตอบสนองช้ากว่า Sensor Analog จึงไม่จำเป็นต้องเปลี่ยนทันทีทุกครึ่งวินาทีครับ

---

## ขั้นที่ 12 — Demonstrate Gas/Smoke Sensor

เวลา: 45–60 วินาที

### สิ่งที่ทำ

1. ยืนยันว่า MQ-2 พ้นช่วง Warm-up แล้ว
2. แสดงค่าเริ่มต้นซึ่งควรต่ำกว่า 800
3. ใช้แหล่งก๊าซหรือควันสำหรับสาธิตในปริมาณน้อยและพื้นที่อากาศถ่ายเท
4. นำแหล่งทดสอบเข้าใกล้ MQ-2 ชั่วครู่
5. รอค่าเพิ่มถึง 800 หรือสูงกว่า
6. นำแหล่งทดสอบออกและรอค่าลดลง

### สิ่งที่ต้องเห็น

- ค่า `mq2_raw` เพิ่มขึ้น
- Badge เปลี่ยนจาก `VALID` เป็น `WARNING`
- Alert `Gas / smoke alert` ปรากฏ
- เมื่อค่าลดต่ำกว่าเกณฑ์ Alert หายและ Recent events มีสถานะ `CLEARED`

### Script พูด

> MQ-2 ใช้ตรวจการเปลี่ยนแปลงของก๊าซและควัน ค่าเริ่มต้นเป็น ADC raw ไม่ใช่ค่า ppm ที่สอบเทียบแล้ว ระบบจะเริ่มตัดสิน Warning หลัง Warm-up 60 วินาที และใช้ค่า 800 เป็นเกณฑ์ของชุดสาธิตครับ

> เมื่อผมนำแหล่งทดสอบเข้าใกล้ ค่าเพิ่มขึ้นและ Dashboard แสดง WARNING พร้อม Alert เมื่อเอาออกและค่าลดลง ระบบจะบันทึกว่าเหตุการณ์ถูก Cleared ครับ

ข้อควรระวัง: ใช้แหล่งทดสอบเพียงเล็กน้อย ห้ามทำใกล้วัสดุไวไฟ และหยุดทันทีเมื่อระบบตรวจพบ

---

## ขั้นที่ 13 — Demonstrate Flame Sensor

เวลา: 30–45 วินาที

### สิ่งที่ทำ

1. แสดงสถานะเริ่มต้น `Not detected`
2. นำเปลวไฟขนาดเล็กเข้าในระยะตรวจจับของ KY-026 ชั่วครู่
3. ไม่ให้เปลวไฟสัมผัส Sensor หรือสายไฟ
4. เมื่อตรวจพบแล้วให้นำเปลวไฟออกทันที

### สิ่งที่ต้องเห็น

- ค่า Digital เปลี่ยนเป็น `flame_raw = 0`
- การ์ดแสดง `DETECTED`
- Alert `Flame alert` ปรากฏ
- เมื่อนำเปลวไฟออก สถานะกลับเป็น `Not detected`

### Script พูด

> KY-026 ตรวจจับรังสีอินฟราเรดจากเปลวไฟ โมดูลนี้เป็น Active LOW ดังนั้นค่าศูนย์หมายถึงตรวจพบเปลวไฟ ตอนนี้ Dashboard เปลี่ยนเป็น DETECTED และแสดง Flame Alert เมื่อผมนำเปลวไฟออก สถานะจะกลับเป็น Not detected ครับ

---

## ขั้นที่ 14 — Demonstrate Water Sensor

เวลา: 45–60 วินาที

### สิ่งที่ทำ

1. แสดง Water Sensor ที่แห้ง
2. ชี้ค่าบน Dashboard ซึ่งควรอยู่ประมาณ 3400–4095 และแสดง `DRY`
3. หยดน้ำปริมาณเล็กน้อยบนแผ่น Sensor
4. รอค่า ADC ลดลงจนถึง 2800 หรือต่ำกว่า
5. แสดง Alert และ Recent events
6. ใช้ทิชชูเช็ดแผ่น Sensor ให้แห้ง
7. รอค่ากลับถึง 3400 หรือสูงกว่าและแสดง `DRY`

### สิ่งที่ต้องเห็น

- แห้ง: `DRY`
- เปียก: ค่า ADC ลดลงและแสดง `WET`
- Alert `Water alert` ปรากฏ
- Event เปลี่ยนจาก `ENTERED` เป็น `CLEARED` หลังเช็ดแห้ง

### Script พูด

> Water Sensor ใช้ตรวจน้ำหยดหรือน้ำรั่ว ในวงจรนี้เมื่อแผ่น Sensor แห้ง ค่า ADC จะสูง แต่เมื่อมีน้ำเชื่อมระหว่างลายวงจร ค่าจะลดลง ระบบกำหนดว่า 2800 หรือต่ำกว่าเป็น WET ครับ

> ตอนนี้เมื่อผมหยดน้ำ ค่าได้ลดลง Dashboard แสดง WET และ Water Alert พร้อมบันทึก Event เมื่อเช็ดแห้งและค่ากลับถึง 3400 ระบบจะแสดง DRY และบันทึกว่าเหตุการณ์ Cleared ครับ

---

## ขั้นที่ 15 — Demonstrate Multiple Alerts

เวลา: 45–60 วินาที

### สิ่งที่ทำ

ใช้ Water และ Laser Beam ซึ่งควบคุมได้ง่าย:

1. เปิด Laser และตรวจ `BEAM OK`
2. หยดน้ำบน Water Sensor ให้เป็น `WET`
3. อย่าเช็ดน้ำออก
4. บังลำแสง Laser เพิ่ม
5. แสดง Water Alert และ Laser Beam Alert พร้อมกัน
6. เอาวัตถุออกจากลำแสง
7. เช็ด Water Sensor ให้แห้ง

### สิ่งที่ต้องเห็น

- Alert แต่ละประเภทแสดงแยกกัน
- Alert ใหม่ไม่เขียนทับ Alert เดิม
- เมื่อต้นเหตุหนึ่งหาย เฉพาะ Alert นั้นถูกลบ
- อีก Alert ยังคงอยู่จนกว่าต้นเหตุของมันจะหาย

### Script พูด

> ระบบรองรับหลายเหตุการณ์พร้อมกัน ไม่ได้ใช้ Alert เดียวที่ถูกเหตุการณ์ใหม่เขียนทับ ตอนนี้ Water Sensor เป็น WET จึงมี Water Alert หนึ่งรายการครับ

> เมื่อผมบัง Laser เพิ่ม ระบบแสดง Laser Beam Alert เป็นรายการที่สอง ทั้งสอง Alert อยู่พร้อมกันและแยกตามต้นเหตุครับ

> เมื่อผมเอาวัตถุออก เฉพาะ Laser Beam Alert จะหาย แต่ Water Alert ยังอยู่จนกว่าจะเช็ด Sensor ให้แห้ง แสดงว่าระบบจัดการแต่ละเหตุการณ์แยกจากกันครับ

---

## ขั้นที่ 16 — แสดง MongoDB, API, History และ Events

เวลา: 1–2 นาที

### 16.1 แสดง MongoDB

รัน:

```bat
docker compose exec -T database mongosh --quiet smarthome --eval "db.sensor_readings.find({}, {_id:0,device_id:1,readings:1,states:1,received_at:1}).sort({received_at:-1}).limit(3).toArray()"
```

### Script พูด

> Telemetry ไม่ได้แสดงเฉพาะค่าปัจจุบัน แต่ถูกบันทึกลง MongoDB ด้วย ข้อมูลแต่ละ Record มี Device ID, Readings, States และเวลาที่ระบบรับข้อมูล จึงสามารถนำไปสร้างกราฟและตรวจสอบย้อนหลังได้ครับ

### 16.2 แสดง Latest API

รัน:

```bat
powershell -NoProfile -Command "Invoke-RestMethod 'http://localhost:8000/api/sensors/latest?device_id=esp32-01' | ConvertTo-Json -Depth 8"
```

### Script พูด

> FastAPI เป็นตัวกลางให้ Dashboard อ่านข้อมูล คำตอบนี้แสดงสถานะ Online, ค่าล่าสุด, States, Quality และสถานะ Laser ของ esp32-01 ครับ

### 16.3 แสดง Dashboard History และ Recent events

กลับไป Dashboard แล้วเลื่อนลง:

1. เปลี่ยน Metric ใน Sensor history
2. ชี้เส้นกราฟที่เปลี่ยนจากการทดลอง
3. ชี้ Event ที่มี `ENTERED` และ `CLEARED`

### Script พูด

> กราฟนี้สร้างจากข้อมูลย้อนหลังใน MongoDB สามารถเลือก Temperature, Humidity, Gas, Water หรือ Light ได้ ส่วน Recent events บันทึกเฉพาะการเปลี่ยนสถานะ เช่น เริ่มตรวจพบน้ำเป็น ENTERED และกลับสู่ปกติเป็น CLEARED จึงดูเหตุการณ์ย้อนหลังได้ง่ายครับ

---

## ขั้นที่ 17 — Demonstrate Offline State (ทำเป็นขั้นสุดท้ายและทำเมื่อมีเวลา)

เวลา: 45–60 วินาที

ขั้นนี้เป็น Optional เพราะต้องถอดและเชื่อม ESP32 ใหม่ ให้ทำหลัง Demonstration หลักเสร็จแล้ว

### สิ่งที่ทำ

1. ตรวจว่าทุก Alert ถูก Clear ก่อน
2. ถอดสาย USB หรือปิด ESP32
3. รอมากกว่า 10 วินาที
4. แสดง `ESP32 OFFLINE`
5. แสดงว่าการ์ดและ Laser ไม่รายงาน Alert จากข้อมูลเก่า
6. เสียบ ESP32 กลับ
7. รอ Wi-Fi/MQTT เชื่อมต่อและสถานะกลับเป็น Online

### Script พูด

> ระบบใช้เวลาของ Telemetry ล่าสุดตรวจสอบอุปกรณ์ หากไม่มีข้อมูลใหม่เกิน 10 วินาที ระบบจะเปลี่ยนเป็น ESP32 OFFLINE ครับ

> ขณะ Offline ระบบจะหยุด Active Safety Alerts และไม่ใช้ข้อมูล Sensor เก่ามาแจ้งเตือนว่าเป็นสถานะปัจจุบัน เมื่อเชื่อมบอร์ดกลับ ESP32 จะเชื่อม Wi-Fi และ MQTT อัตโนมัติ แล้ว Dashboard กลับมา Online ครับ

หาก ESP32 ไม่กลับ Online ภายในเวลานำเสนอ ให้เปิดภาพหลักฐานที่เตรียมไว้และข้ามไปสรุป อย่าแก้สายหรือ Upload Firmware ระหว่างนำเสนอ

---

## ขั้นที่ 18 — สรุปการนำเสนอ

เวลา: 30–45 วินาที

### สิ่งที่ทำ

- กลับไปหน้า Dashboard
- จัดระบบให้อยู่ในสภาพปกติ: Water DRY, Flame Not detected, Laser ON และ BEAM OK

### Script พูด

> จากการสาธิต ระบบทำงานครบตั้งแต่ Sense, Communicate, Process, Store, Visualize, Control และ Act ครับ Sensor ส่งข้อมูลจาก ESP32 ผ่าน MQTT ไปยัง FastAPI และ MongoDB ก่อนแสดงบน React Dashboard แบบใกล้ Real-time

> ในทางกลับกัน Dashboard สามารถส่งคำสั่งไปเปิดหรือปิด Laser และรอผลยืนยันจาก ESP32 ได้ นอกจากนี้ Laser กับ LDR ยังทำงานร่วมกันเป็นระบบตรวจการตัดลำแสง พร้อม Alert และเสียงแจ้งเตือนครับ

> โครงงานนี้จึงเป็นต้นแบบ Smart Home ที่รวมการตรวจสภาพแวดล้อม ความปลอดภัย การเก็บประวัติ และการควบคุมอุปกรณ์ไว้ในระบบเดียว ขอบคุณครับ

---

## 6. Script แบบย่อสำหรับถืออ่านระหว่าง Demo

1. **เปิดเรื่อง:** ระบบรวม Temperature, Humidity, Light, Gas, Flame, Water และ Laser Beam ไว้ใน Dashboard เดียว
2. **Architecture:** Sensor → ESP32 → MQTT → FastAPI → MongoDB → Dashboard และคำสั่ง Laser เดินย้อนกลับ
3. **Hardware:** แนะนำ ESP32, DHT11, MQ-2, KY-026, Water, LDR, KY-008 และ OLED
4. **Server:** แสดง Docker สาม Service และ Health API
5. **Data:** แสดง Serial JSON และ MQTT Telemetry
6. **Dashboard:** แสดง Online, Cards, Graph, Events และ Laser control
7. **Laser OFF:** กด OFF → รอ Acknowledgement → Laser ดับ
8. **Laser ON:** กด ON → Laser ส่อง LDR → BEAM OK
9. **Beam Alert:** บังลำแสง → BEAM BROKEN + เสียง → กดหยุดเสียง → เอาวัตถุออก
10. **LDR Light:** ปิด Laser → บัง LDR ค่าเพิ่มเป็น DARK → เอาออกกลับเป็น BRIGHT → เปิด Laser กลับ
11. **DHT11:** แสดง Temperature/Humidity และสถานะ VALID
12. **Gas:** ค่าเพิ่มถึงเกณฑ์ → WARNING และ Alert
13. **Flame:** Sensor เป็น Active LOW → DETECTED และ Alert
14. **Water:** หยดน้ำค่าลด → WET; เช็ดแห้ง → DRY
15. **Multiple Alerts:** ทำ Water WET และ Beam Broken พร้อมกัน แล้ว Clear แยกกัน
16. **Storage/API:** แสดง MongoDB, Latest API, Graph และ Event table
17. **Offline Optional:** ปิด ESP32 รอ 10 วินาที → OFFLINE → เปิดกลับ
18. **สรุป:** ระบบครบ Sense, Communicate, Process, Store, Visualize, Control และ Act

---

## 7. คำถามที่ครูอาจถามและคำตอบ

### ทำไมใช้ ESP32?

> เพราะ ESP32 มี Wi-Fi ในตัว มี GPIO ทั้ง Digital และ Analog เพียงพอสำหรับ Sensor หลายตัว และเหมาะกับงาน IoT ที่ต้องส่งข้อมูลแบบ Real-time ครับ

### ทำไมใช้ MQTT?

> MQTT เป็น Protocol แบบ Publish/Subscribe ที่มีขนาดข้อความเล็ก เหมาะกับอุปกรณ์ IoT และช่วยแยก ESP32 ออกจาก Backend ทำให้แต่ละส่วนเชื่อมต่อผ่าน Topic ที่ชัดเจนครับ

### ทำไมต้องใช้ MongoDB?

> Telemetry เป็นข้อมูล JSON และมีการเพิ่มข้อมูลต่อเนื่อง MongoDB จัดเก็บโครงสร้างนี้ได้ตรงรูปแบบ และนำข้อมูลไปทำกราฟหรือประวัติเหตุการณ์ได้สะดวกครับ

### ทำไมค่า MQ-2 ไม่แสดงเป็น ppm?

> ค่าปัจจุบันเป็น ADC raw สำหรับแสดงการเปลี่ยนแปลงและตั้ง Threshold ในชุดสาธิต หากต้องการ ppm ต้อง Calibrate กับก๊าซมาตรฐานและใช้สมการตาม Sensor เพิ่มเติมครับ

### ทำไม Water Sensor มีสอง Threshold?

> ระบบใช้ 2800 สำหรับเปลี่ยนเป็น WET และ 3400 สำหรับกลับเป็น DRY เพื่อสร้าง Hysteresis ป้องกันสถานะสลับไปมาขณะที่ค่าอยู่ใกล้จุดตัดครับ

### ทำไม LDR รับแสงมากแล้วค่าลด?

> เป็นลักษณะวงจรแบ่งแรงดันของ LDR Module รุ่นนี้ เมื่อรับแสงมาก Analog Output ลดลง จึงใช้ค่าต่ำกว่า 1000 เป็น BEAM OK และค่าตั้งแต่ 1000 เป็น BEAM BROKEN ขณะ Laser เปิดครับ

### ทำไมไม่ใช้ PIR Motion Sensor?

> PIR ที่ทดลองมีสัญญาณ HIGH ค้างและเกิด False Alarm จึงถอดออกจากระบบ แล้วใช้ Laser Beam Barrier ซึ่งแสดงการตรวจการเดินตัดแนวป้องกันได้ชัดเจนกว่าครับ

### Dashboard เป็น Real-time หรือไม่?

> ระบบเป็น Near Real-time โดย ESP32 Publish Telemetry ทุก 500 มิลลิวินาที และ Dashboard Refresh ทุก 500 มิลลิวินาที ส่วน DHT11 อาจเปลี่ยนช้ากว่าตามข้อจำกัดของ Sensor ครับ

### รู้ได้อย่างไรว่าคำสั่ง Laser สำเร็จจริง?

> Backend สร้าง Command ID แล้วส่งคำสั่งผ่าน MQTT จากนั้น Dashboard รอ ESP32 ส่ง Acknowledgement ที่มี Command ID ตรงกัน จึงแสดงว่าสำเร็จครับ

### ถ้า ESP32 Offline จะเกิดอะไรขึ้น?

> หากไม่มี Telemetry ใหม่เกิน 10 วินาที Dashboard จะแสดง Offline ปิดปุ่มควบคุม และหยุด Active Alerts เพื่อไม่ให้ข้อมูลเก่าถูกแสดงเป็นสถานะปัจจุบันครับ

### Alert หลายชนิดทำงานพร้อมกันได้หรือไม่?

> ได้ครับ Gas, Flame, Water และ Laser Beam มี Alert แยกกัน เหตุการณ์ใหม่ไม่เขียนทับเหตุการณ์เดิม และแต่ละ Alert จะหายเมื่อสาเหตุของตัวเองกลับสู่ปกติครับ

---

## 8. แผนสำรองเมื่อเกิดปัญหาระหว่าง Demo

### Dashboard เปิดไม่ได้

รัน:

```bat
docker compose ps
docker compose up -d
```

จากนั้นเปิด `http://localhost:8000/` ใหม่

### Dashboard แสดง ESP32 OFFLINE

1. ตรวจว่า ESP32 มีไฟ
2. ดู Serial Monitor ว่า Wi-Fi และ MQTT เชื่อมต่อหรือไม่
3. ตรวจว่าคอมพิวเตอร์กับ ESP32 อยู่เครือข่ายเดียวกัน
4. รอการ Reconnect 5–30 วินาที
5. หากยังไม่กลับ ให้ใช้ภาพใน `Screenshots` อธิบายแทน

### MQTT ไม่ได้รับข้อมูล

1. ตรวจ `docker compose ps`
2. ตรวจ ESP32 Online
3. ตรวจ Health API
4. กด `Ctrl+C` และรันคำสั่ง Subscribe ใหม่

### Laser แสดง BEAM BROKEN ตลอด

1. ตรวจว่า Laser เปิดจริง
2. ปรับ Laser ให้ตกตรงกลาง LDR
3. ตรวจให้ `ldr_raw < 1000`
4. ลดแสงรบกวนหรือยึดตำแหน่ง Laser ใหม่

### Water ไม่กลับเป็น DRY

1. เช็ดทั้งด้านหน้าและขอบแผ่น Sensor
2. รอให้ค่า `water_raw >= 3400`
3. ตรวจ AO → GPIO 32 และ GND ร่วม

### MQ-2 ไม่ขึ้น WARNING

1. ตรวจว่า Warm-up ครบ 60 วินาที
2. ดูค่า Raw ว่าเพิ่มขึ้นหรือไม่
3. ใช้แหล่งทดสอบในปริมาณน้อยและเข้าใกล้ขึ้นเล็กน้อย
4. ห้ามแก้ Threshold ระหว่างนำเสนอ

### ไม่มีเสียง Laser Alert

1. ตรวจ Volume ของ Windows และ Browser
2. คลิกหน้าเว็บหนึ่งครั้ง
3. บังลำแสงอีกครั้ง
4. หากมีปุ่ม `Play alert sound` ให้กดปุ่มนั้น

### Live Demo ล้มเหลว

เปิด `Screenshots/README.md` และภาพ E01–E10 แล้วอธิบายตามลำดับ:

```text
E01 Serial -> E02 MQTT -> E04 Docker -> E05 Database -> E06 API
-> E07 Dashboard -> E08 Laser OFF -> E09 Laser ON -> E10 Beam Alert
```

อย่า Upload Firmware เปลี่ยนสายจำนวนมาก หรือแก้โค้ดระหว่างครูกำลังรอ

---

## 9. Checklist ก่อนเรียกครูมาดู

- [ ] ESP32 มีไฟและ Serial ส่ง JSON
- [ ] DHT11 แสดง `VALID`
- [ ] MQ-2 Warm-up ครบ 60 วินาที
- [ ] Water Sensor แห้งและแสดง `DRY`
- [ ] Flame แสดง `Not detected`
- [ ] Laser เปิดและส่องตรง LDR
- [ ] LDR ต่ำกว่า 1000 และแสดง `BEAM OK`
- [ ] OLED แสดงข้อมูล
- [ ] Docker ทั้งสาม Service ทำงาน
- [ ] MQTT และ Database เป็น Healthy
- [ ] Health API แสดง MQTT Connected
- [ ] Dashboard แสดง `ESP32 ONLINE`
- [ ] ปุ่ม Laser ON/OFF ใช้งานได้
- [ ] เสียง `alert.mp3` ดังและปุ่มหยุดเสียงทำงาน
- [ ] Browser และ Windows เปิดเสียง
- [ ] เตรียมน้ำหยด ทิชชู และวัตถุบัง Laser
- [ ] เปิดภาพ E01–E10 เป็นแผนสำรอง
- [ ] ไม่มี Password หรือข้อมูลส่วนตัวปรากฏบนหน้าจอ

---

## 10. ขั้นตอนหลังจบการนำเสนอ

1. เช็ด Water Sensor ให้แห้ง
2. ดับเปลวไฟหรือเก็บแหล่งทดสอบก๊าซให้เรียบร้อย
3. กด Laser OFF ก่อนเคลื่อนย้ายชุดทดลอง
4. ปิด Serial Monitor ก่อนถอด USB
5. หากไม่ใช้งาน Server ต่อ ให้รัน:

```bat
docker compose down
```

6. ข้อมูลใน MongoDB และ MQTT persistence ยังคงอยู่ใน Docker named volumes
