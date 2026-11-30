# คำอธิบายหลักฐานการทดสอบระบบ Smart Home

เอกสารนี้อธิบายภาพหลักฐานในโฟลเดอร์ `Screenshots` ตามลำดับ E01-E10 โดยสรุปสิ่งที่ทดสอบ ผลที่คาดหวัง และผลที่ปรากฏในภาพ

## สรุปผลหลักฐาน

| รหัส | ไฟล์ | หัวข้อหลักฐาน | ผลจากภาพ |
| --- | --- | --- | --- |
| E01 | `1.png` | ESP32 Serial Monitor | ผ่าน |
| E02 | `2.png` | MQTT Telemetry Publish | ผ่าน |
| E03 | `3.png` | MQTT Laser Command/Acknowledgement | ผ่าน |
| E04 | `4.png` | Docker Services | ผ่าน |
| E05 | `5.png` | MongoDB Sensor Records | ผ่าน |
| E06 | `6.png` | Web API และ Health Check | ผ่าน |
| E07 | `7.png` | Dashboard แสดงข้อมูลแบบเรียลไทม์ | ผ่าน |
| E08 | `8.png` | คำสั่ง Laser OFF | ผ่าน |
| E09 | `9.png` | คำสั่ง Laser ON | ผ่าน |
| E10 | `10.png` | Laser Beam Alert แบบ End-to-End | ผ่าน |

## E01 — ESP32 Serial Monitor

![E01 ESP32 Serial Monitor](./1.png)

- **สิ่งที่ทดสอบ:** การอ่านค่าเซนเซอร์และสร้างข้อมูล Telemetry จาก ESP32 DevKit V1
- **วิธีทดสอบ:** เปิด Serial Monitor ที่ Baud rate 115200 แล้วสังเกตข้อมูล JSON ที่ส่งออกอย่างต่อเนื่อง
- **ผลที่คาดหวัง:** ESP32 ต้องส่งข้อมูลอุปกรณ์ ค่าของเซนเซอร์ สถานะเตือน และสถานะ Laser ออกมาเป็นช่วง ๆ
- **ผลที่ปรากฏ:** Serial Monitor แสดงข้อมูล JSON ต่อเนื่องจากอุปกรณ์ `esp32-01` เช่น อุณหภูมิ ความชื้น MQ-2 น้ำ LDR และสถานะ Laser
- **สรุป:** **ผ่าน** — บอร์ดทำงานและสร้าง Telemetry ได้ต่อเนื่อง
- **หมายเหตุ:** ข้อมูลด้านขวาบางส่วนอยู่นอกพื้นที่ภาพ แต่ส่วนที่มองเห็นเพียงพอสำหรับยืนยันว่ามีการส่ง Telemetry ซ้ำอย่างต่อเนื่อง

## E02 — MQTT Telemetry Publish

![E02 MQTT Telemetry Publish](./2.png)

- **สิ่งที่ทดสอบ:** การ Publish ข้อมูลจาก ESP32 ไปยัง MQTT Broker
- **วิธีทดสอบ:** ใช้ `mosquitto_sub` ภายใน MQTT container เพื่อรับ Topic `smarthome/home/esp32-01/telemetry` จำนวน 3 ข้อความ
- **ผลที่คาดหวัง:** Subscriber ต้องได้รับ Topic พร้อม JSON Telemetry จาก ESP32
- **ผลที่ปรากฏ:** ได้รับข้อความครบ 3 รายการ โดยมีค่าของ DHT11, MQ-2, Flame, Water, LDR, Laser และ Quality
- **สรุป:** **ผ่าน** — ESP32 Publish ข้อมูลถึง MQTT Broker ได้จริง

## E03 — MQTT Laser Command และ Acknowledgement

![E03 MQTT Laser Command and Acknowledgement](./3.png)

- **สิ่งที่ทดสอบ:** การรับคำสั่งควบคุม Laser ผ่าน MQTT และการส่งผลตอบกลับ
- **วิธีทดสอบ:** Subscribe Topic สถานะ Laser แล้วส่งคำสั่ง OFF และ ON โดยใช้ Command ID คนละค่า
- **ผลที่คาดหวัง:** ESP32 ต้องตอบกลับ Command ID เดิม พร้อมสถานะ Laser และผล `applied`
- **ผลที่ปรากฏ:** ได้รับผลตอบกลับ `evidence-off-01` โดย `laser:false` และ `evidence-on-01` โดย `laser:true` ทั้งสองรายการมี `result:"applied"`
- **สรุป:** **ผ่าน** — MQTT Command/Acknowledgement ทำงานครบทั้ง OFF และ ON

## E04 — Docker Services

![E04 Docker Services](./4.png)

- **สิ่งที่ทดสอบ:** สถานะบริการหลักของระบบบน Docker Compose
- **วิธีทดสอบ:** ตรวจสอบสถานะ Container ด้วย `docker compose ps`
- **ผลที่คาดหวัง:** Application, Database และ MQTT ต้องทำงาน โดย Database และ MQTT ต้องมีสถานะ Healthy
- **ผลที่ปรากฏ:** `application` อยู่ในสถานะ Up, ส่วน `database` และ `mqtt` อยู่ในสถานะ Up และ Healthy พร้อมเปิดพอร์ต 8000 และ 1883 ตามลำดับ
- **สรุป:** **ผ่าน** — บริการหลักของระบบทำงานครบ

## E05 — MongoDB Sensor Records

![E05 MongoDB Sensor Records](./5.png)

- **สิ่งที่ทดสอบ:** การบันทึก Telemetry ลงฐานข้อมูล MongoDB
- **วิธีทดสอบ:** Query Collection `sensor_readings` และแสดงข้อมูลล่าสุดจำนวน 3 รายการ
- **ผลที่คาดหวัง:** ต้องพบข้อมูลจาก `esp32-01` พร้อมค่าของเซนเซอร์ สถานะ และเวลาที่รับข้อมูล
- **ผลที่ปรากฏ:** พบ Record ล่าสุดหลายรายการ โดยมี Temperature, Humidity, MQ-2, Water, LDR, States และ `received_at`
- **สรุป:** **ผ่าน** — ข้อมูลจาก MQTT ถูกบันทึกลง MongoDB สำเร็จ

## E06 — Web API และ Health Check

![E06 Web API and Health Check](./6.png)

- **สิ่งที่ทดสอบ:** API สำหรับอ่านข้อมูลล่าสุดและ API ตรวจสอบสุขภาพระบบ
- **วิธีทดสอบ:** เรียก Endpoint ข้อมูลล่าสุดและ Endpoint Health จาก Command Prompt
- **ผลที่คาดหวัง:** API ต้องคืนข้อมูลอุปกรณ์ล่าสุด และ Health ต้องรายงาน Application, Database และ MQTT ว่าทำงานปกติ
- **ผลที่ปรากฏ:** ข้อมูลล่าสุดรายงาน `online:true`, `stale:false` พร้อมค่าของเซนเซอร์และ Laser ส่วน Health รายงาน Application และ Database เป็น `ok` และ MQTT เป็น `connected`
- **สรุป:** **ผ่าน** — Backend API ติดต่อฐานข้อมูลและ MQTT ได้ตามปกติ

## E07 — Dashboard แสดงข้อมูลแบบเรียลไทม์

![E07 Real-time Dashboard](./7.png)

- **สิ่งที่ทดสอบ:** การแสดงค่าจาก ESP32 บนหน้าเว็บ Dashboard
- **วิธีทดสอบ:** เปิด Dashboard ขณะ ESP32 ออนไลน์และตรวจสอบค่าบนการ์ดแต่ละรายการ
- **ผลที่คาดหวัง:** หน้าเว็บต้องแสดงสถานะ Online, เวลาอัปเดต, ค่าของเซนเซอร์, สถานะ Laser และกราฟข้อมูล
- **ผลที่ปรากฏ:** หน้าเว็บแสดง `ESP32 ONLINE` พร้อม Temperature, Humidity, Light, Gas/Smoke, Flame, Water, Laser Beam, ปุ่มควบคุม Laser และกราฟ Temperature history
- **สรุป:** **ผ่าน** — Dashboard รับและแสดงข้อมูลล่าสุดของระบบได้

## E08 — คำสั่ง Laser OFF

![E08 Laser OFF](./8.png)

- **สิ่งที่ทดสอบ:** การสั่งปิด Laser จากหน้า Dashboard
- **วิธีทดสอบ:** กดปุ่ม `Laser OFF` และรอการตอบรับจาก ESP32
- **ผลที่คาดหวัง:** ระบบต้องแจ้งว่า ESP32 ยืนยันคำสั่ง การ์ด Laser Beam ต้องเปลี่ยนเป็น OFF และโมดูล Laser ต้องดับ
- **ผลที่ปรากฏบน Dashboard:** Notification แสดง `ESP32 acknowledged Laser OFF` และการ์ด Laser Beam แสดง `OFF`
- **ผลที่เกิดขึ้นกับ Hardware:** ESP32 เปลี่ยน GPIO 26 เป็นสถานะปิด ทำให้โมดูล KY-008 ดับและหยุดปล่อยลำแสงไปยัง LDR
- **สรุป:** **ผ่าน** — Dashboard แสดงสถานะ OFF และโมดูล Laser ปิดตามคำสั่ง

## E09 — คำสั่ง Laser ON

![E09 Laser ON](./9.png)

- **สิ่งที่ทดสอบ:** การสั่งเปิด Laser จากหน้า Dashboard
- **วิธีทดสอบ:** กดปุ่ม `Laser ON` และรอการตอบรับจาก ESP32
- **ผลที่คาดหวัง:** ระบบต้องแจ้งว่า ESP32 ยืนยันคำสั่ง การ์ด Laser Beam ต้องเป็น ON และโมดูล Laser ต้องปล่อยลำแสงไปยัง LDR
- **ผลที่ปรากฏบน Dashboard:** Notification แสดง `ESP32 acknowledged Laser ON` และการ์ด Laser Beam แสดง `ON` พร้อม `BEAM OK`
- **ผลที่เกิดขึ้นกับ Hardware:** ESP32 เปลี่ยน GPIO 26 เป็นสถานะเปิด ทำให้โมดูล KY-008 ติดและปล่อยลำแสงไปยัง LDR เมื่อรับแสงตรง ค่า LDR จะต่ำกว่าเกณฑ์และระบบแสดง `BEAM OK`
- **สรุป:** **ผ่าน** — Dashboard แสดงสถานะ ON โมดูล Laser เปิด และ LDR ตรวจพบลำแสงตามปกติ

## E10 — Laser Beam Alert แบบ End-to-End

![E10 Laser Beam Alert](./10.png)

- **สิ่งที่ทดสอบ:** การตรวจจับเมื่อลำแสง Laser ถูกขวาง และการแจ้งเตือนบน Dashboard
- **วิธีทดสอบ:** เปิด Laser ให้ส่องตรง LDR จากนั้นใช้วัตถุบังลำแสง
- **ผลที่คาดหวัง:** ค่า LDR ต้องเปลี่ยนจนระบบระบุว่า Beam Broken, แสดงข้อความเตือน และแสดงปุ่มปิดเสียงแจ้งเตือน
- **ผลที่ปรากฏ:** หน้าเว็บแสดง `Laser beam interrupted`, การ์ด Laser Beam แสดง `ON` และ `BEAM BROKEN` พร้อมปุ่ม `Turn off alert sound`
- **สรุป:** **ผ่าน** — สถานะลำแสงขาดและหน้าจอแจ้งเตือนทำงานครบ
