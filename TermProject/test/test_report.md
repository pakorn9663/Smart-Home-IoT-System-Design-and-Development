# Test Report

ตรวจล่าสุด: 16 กันยายน 2026

## Functional tests

| ID | Requirement | Input | Expected | Actual result | Status |
|---|---|---|---|---|---|
| T01 | FR-01 | DHT11 connected | Temperature/Humidity valid | อ่านค่าจริงและส่ง null เมื่ออ่านไม่ได้ | PASS |
| T02 | FR-02 | LDR ambient/covered | BRIGHT -> DARK -> BRIGHT | ambient ~2295-2582; covered 3539-4095 | PASS |
| T03 | FR-03 | MQ-2 stimulus หลัง warm-up | Raw เพิ่มและ warning | 257 -> 1317 ขึ้น WARNING แล้วกลับปกติ | PASS |
| T04 | FR-04 | Flame stimulus | idle 1 -> detect 0 -> idle 1 | ตรวจ active LOW ถูกต้อง | PASS |
| T05 | FR-05 | Water dry/wet/dry | hysteresis เปลี่ยนถูกทิศ | dry 3984-4095; wet 1488-2110 | PASS |
| T06 | FR-06 | OLED address 0x3C | Firmware render local values | I2C detect และ render code ผ่าน; ไม่เก็บภาพในรอบนี้ | SOFTWARE PASS |
| T07 | FR-07 | Laser ส่อง/ตัดจาก LDR | <1000 OK, >=1000 BROKEN | ได้ทั้ง BEAM OK และ BEAM BROKEN พร้อม event | PASS |
| T08 | FR-08 | ESP32 telemetry | MQTT JSON ถึง collector | API latest และ DB history เพิ่มต่อเนื่อง | PASS |
| T09 | FR-09 | Device/LWT/stale | offline ไม่คง active alert | API ปิด states/Laser เมื่อ offline และ Dashboard แสดง OFFLINE | PASS |
| T10 | FR-10 | Store/restart/query | Data persisted | MongoDB healthy และมี sensor history จริง | PASS |
| T11 | FR-11 | เปิด Dashboard | latest/quality/time ตรง API | React แสดงข้อมูลจริงและเวลา local | PASS |
| T12 | FR-12 | API Laser OFF/ON | matching acknowledgement | Automated round trip ทั้ง OFF และ ON ได้ applied | PASS |
| T13 | FR-13 | เลือก history metric | Graph/table จาก DB | Mantine LineChart และ event table ใช้ API จริง | PASS |
| T14 | FR-14 | Gas/flame/water/dark/beam state เปลี่ยน | หนึ่ง event ต่อ transition | Backend บันทึก ENTERED/CLEARED ไม่ insert ทุก sample | PASS |
| T15 | FR-15 | Valid/invalid API requests | Valid สำเร็จ, invalid ถูกปฏิเสธ | Automated API tests ผ่าน 4/4 | PASS |
| T16 | FR-16 | Sensor telemetry live | MQTT -> DB -> API -> Dashboard | ESP32 online, latest สด และ DB เพิ่มต่อเนื่อง | PASS |
| T17 | FR-17 | Dashboard/API Laser OFF/ON | ESP32 ack และ physical Laser เปลี่ยน | Software path + ack ผ่าน; ภาพ physical ถูกข้ามตามคำสั่ง | SOFTWARE PASS |
| T18 | FR-07 | Laser Beam alert active | เล่น alert.mp3 แบบ loop และหยุดได้จากปุ่ม | Audio asset อยู่ใน production build; UI มี stop/replay fallback สำหรับ autoplay policy | SOFTWARE PASS |

## Non-functional tests

| ID | Requirement | Verification | Result | Status |
|---|---|---|---|---|
| N01 | NFR-01 | Firmware/Dashboard interval 500 ms; live OFF+ON test | สอง command round trip จบภายใน automated test 1.3 s | PASS |
| N02 | NFR-02 | Restart MQTT broker แล้ว poll health/latest | MQTT และ ESP32 กลับ online/non-stale ภายในประมาณ 16 วินาที | PASS |
| N03 | NFR-03 | Production frontend build + responsive Mantine layout | Build ผ่าน | PASS |
| N04 | NFR-04 | Compose config/build/start/health | mqtt/database/application ทำงาน | PASS |
| N05 | NFR-05 | ตรวจ .env/config.h และ example files | Secrets แยกออกจาก source templates | PASS |
| N06 | NFR-06 | ตรวจ firmware loop/reconnect flow | Sensor/OLED loop ไม่ขึ้นกับ MQTT connected | PASS BY INSPECTION |
| N07 | NFR-07 | Offline API test + DHT null handling | stale ปิด alerts; invalid ไม่เป็น 0 | PASS |

## Automated verification result

- Frontend production build: PASS
- Python syntax check: PASS
- Live API tests: 4/4 PASS
- Smart Home firmware compile: PASS
- Hardware Test firmware compile: PASS
- Docker services: application UP, mqtt/database healthy
- Live database snapshot during audit: 5,006 readings, 211 events, 99 commands

## Explicitly skipped deliverables

ตามคำสั่งผู้ใช้ รอบนี้ไม่ทำ Screenshot package, Source ZIP และ YouTube link จึงไม่รายงานรายการเหล่านี้ว่า PASS
