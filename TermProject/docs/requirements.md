# Smart Home Requirement Specification

## 1. System overview

ระบบ Smart Home Safety & Monitoring ใช้ ESP32 DevKit V1 อ่านอุณหภูมิ ความชื้น แสง ก๊าซ/ควัน เปลวไฟ และน้ำ พร้อมใช้ KY-008 กับ LDR เป็น Laser Beam Barrier ข้อมูลถูกส่งผ่าน Wi-Fi/MQTT ไปยัง FastAPI และ MongoDB ใน Docker Compose แล้วแสดงบน React Dashboard

ผู้ใช้ดูค่าปัจจุบัน ประวัติ เหตุการณ์ และสถานะ online/offline ได้จากเว็บ รวมทั้งสั่ง Laser ON/OFF โดยระบบจะถือว่าคำสั่งสำเร็จเมื่อ ESP32 ส่ง acknowledgement กลับมา ระบบนี้เป็นชุดสาธิตบน LAN ไม่ใช่ระบบแจ้งเหตุเพลิงไหม้ที่ผ่านมาตรฐาน และค่า MQ-2/Water/LDR เป็น ADC raw ไม่ใช่ ppm หรือหน่วยกายภาพที่สอบเทียบแล้ว

## 2. Problem analysis

| หัวข้อ | รายละเอียด |
|---|---|
| ปัญหา | เจ้าของบ้านไม่สามารถตรวจสภาพแวดล้อม เหตุน้ำรั่ว ก๊าซ เปลวไฟ และการตัดลำแสงจากจุดเดียวได้ |
| ผู้ใช้ | Home Owner, Resident และ Administrator |
| สถานที่ | บ้านหรือชุดสาธิตหนึ่งจุดบนเครือข่าย LAN เดียวกัน |
| Input | DHT11, LDR, MQ-2, KY-026, Water Sensor และคำสั่ง Laser จาก Dashboard |
| Process | ESP32 อ่านค่าและตัดสิน state, MQTT ส่งข้อมูล, FastAPI ประมวลผล event/API, MongoDB จัดเก็บ |
| Output | OLED, Dashboard, graph/table, alerts, online/offline และ Laser physical state |
| ขอบเขต | ESP32 หนึ่งบอร์ด, Sensor 5 โมดูล, OLED, Laser, MQTT, Docker, MongoDB, REST API และ Web Dashboard |

## 3. Stakeholders

| Stakeholder | ความต้องการ |
|---|---|
| Home Owner | ดูสถานะล่าสุด ประวัติ เหตุการณ์ และควบคุม Laser |
| Resident | รับรู้เหตุผิดปกติภายในบ้าน |
| Administrator | ตั้งค่า Wi-Fi/MQTT, firmware, Docker และวิเคราะห์ปัญหา |

## 4. Functional requirements

| ID | Functional requirement |
|---|---|
| FR-01 | อ่าน Temperature และ Humidity จาก DHT11 และรายงาน invalid เป็น null |
| FR-02 | อ่าน LDR และแยก BRIGHT/DARK จาก threshold ที่สอบเทียบ |
| FR-03 | อ่าน MQ-2 และแจ้ง gas/smoke warning หลังช่วง warm-up |
| FR-04 | ตรวจ Flame จาก KY-026 แบบ active LOW |
| FR-05 | ตรวจ Water แบบ hysteresis เพื่อไม่ให้สถานะสลับในช่วงรอยต่อ |
| FR-06 | แสดงค่าหลักและสถานะ network บน OLED |
| FR-07 | ตรวจ Laser Beam ว่าปกติหรือถูกตัด เฉพาะเมื่อ Laser เปิด |
| FR-08 | ESP32 publish telemetry เป็น JSON ผ่าน MQTT |
| FR-09 | แสดง ESP32 online/offline และหยุด active alert เมื่อข้อมูล stale |
| FR-10 | จัดเก็บและเรียกดู sensor history, device status, events และ commands |
| FR-11 | Dashboard แสดงค่าล่าสุด คุณภาพข้อมูล และเวลารับล่าสุด |
| FR-12 | สั่ง Laser ON/OFF จาก Dashboard พร้อม command acknowledgement |
| FR-13 | แสดงกราฟ sensor history และตาราง event history |
| FR-14 | บันทึก event เฉพาะเมื่อ state เปลี่ยน ENTERED/CLEARED |
| FR-15 | ให้บริการ REST API สำหรับ health, device, latest, history, event และ command |
| FR-16 | ทำงานครบเส้นทาง Sensor -> ESP32 -> MQTT -> DB -> API -> Dashboard |
| FR-17 | ทำงานครบเส้นทาง Dashboard -> API -> MQTT -> ESP32 -> Laser |

## 5. Non-functional requirements

| ID | Non-functional requirement |
|---|---|
| NFR-01 | Dashboard polling ทุก 500 ms และ command acknowledgement ภายใน 3 วินาทีบน LAN ในสภาวะปกติ |
| NFR-02 | ESP32 และ backend reconnect MQTT อัตโนมัติเมื่อการเชื่อมต่อกลับมา |
| NFR-03 | Dashboard ใช้งานได้บน Desktop Browser และ responsive เมื่อหน้าจอแคบ |
| NFR-04 | Server เริ่มได้ด้วย `docker compose up -d --build` |
| NFR-05 | Wi-Fi/MQTT secrets แยกจาก source code เป็น ignored configuration |
| NFR-06 | Sensor/OLED loop ยังทำงานได้เมื่อ Wi-Fi หรือ MQTT หลุด |
| NFR-07 | ข้อมูลเก่ากว่า 10 วินาทีแสดง offline และ invalid reading ไม่ถูกแปลงเป็นศูนย์ |

## 6. Device inventory - 16 รายการ

| No. | Device | ประเภท | I/O | เลือกใช้ | เหตุผล |
|---:|---|---|---|---|---|
| 1 | Rain / Water Detection Sensor | Sensor | Analog input | ใช้ | ตรวจน้ำรั่วและแยก WET/DRY |
| 2 | HC-SR04 Ultrasonic | Sensor | Digital input/output | ไม่ใช้ | ไม่มี use case วัดระยะในระบบนี้ |
| 3 | Soil Moisture Sensor | Sensor | Analog input | ไม่ใช้ | ขอบเขตเป็นบ้าน ไม่ใช่ระบบรดน้ำ/กระถาง |
| 4 | MQ-2 Gas & Smoke Sensor | Sensor | Analog input | ใช้ | ตรวจการเพิ่มขึ้นของก๊าซ/ควัน |
| 5 | DS1302 RTC | Sensor/module | Digital I/O | ไม่ใช้ | Server บันทึก UTC received time อยู่แล้ว |
| 6 | DHT11 Temperature & Humidity | Sensor | Digital input | ใช้ | ตรวจอุณหภูมิและความชื้น |
| 7 | KY-008 Laser Transmitter | Actuator | Digital output | ใช้ | ควบคุมจากเว็บและเป็นต้นกำเนิด Laser Beam Barrier |
| 8 | KY-033 Line Tracking | Sensor | Digital input | ไม่ใช้ | ออกแบบมาสำหรับหุ่นยนต์ตามเส้น |
| 9 | KY-037 Sound Sensor | Sensor | Analog/digital input | ไม่ใช้ | ไม่อยู่ใน requirement และลด false alarm |
| 10 | KY-026 Flame Sensor | Sensor | Digital input | ใช้ | ตรวจรังสีจากเปลวไฟ |
| 11 | LDR Photoresistor | Sensor | Analog input | ใช้ | ตรวจสว่าง/มืดและรับลำแสง Laser |
| 12 | SW-420 Vibration Sensor | Sensor | Digital input | ไม่ใช้ | ไม่มี use case การสั่นสะเทือนในขอบเขตปัจจุบัน |
| 13 | 315 MHz RF Transmitter/Receiver | Sensor/module | Digital I/O | ไม่ใช้ | ระบบใช้ Wi-Fi/MQTT เป็น network path เดียว |
| 14 | IR Obstacle Sensor | Sensor | Digital input | ไม่ใช้ | Laser + LDR ครอบคลุม security barrier ที่เลือกแล้ว |
| 15 | SW-520D Tilt Sensor | Sensor | Digital input | ไม่ใช้ | ไม่มี use case ตรวจมุมเอียง |
| 16 | HC-SR501 PIR | Sensor | Digital input | ไม่ใช้ | ถอดออกเพราะ false trigger และแทนด้วย Laser Beam Barrier |

อุปกรณ์ประกอบ: ESP32 DevKit V1, OLED SSD1306, Breadboard และ USB cable; ไม่ใช้ Arduino, ESP8266 หรือ PM2.5 ในระบบรุ่นนี้

