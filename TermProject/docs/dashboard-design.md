# Dashboard Design

React SPA ใช้ Mantine `AppShell`, `Card`, `SimpleGrid`, `Badge`, `Button`, `Alert`, `Table`, `Select`, `Notification` และ `LineChart` Tailwind ติดตั้งเป็น secondary layer แต่หน้าใช้งานปัจจุบันใช้ Mantine components ได้ครบ

## Layout

```text
Header: Smart Home Safety | ESP32 online/offline | Last update
Multiple safety alerts: Gas | Flame | Water | Laser Beam
Sensor cards:
  Temperature | Humidity | Light
  Gas/Smoke  | Flame    | Water
  Laser Beam
Laser control: [Laser ON] [Laser OFF]
Sensor history: [metric selector] + line chart
Recent events: time | event | ENTERED/CLEARED | value
```

## State behavior

- Poll latest, events และ history ทุก 500 ms
- แสดง alert ทุกเหตุที่ active พร้อมกัน ไม่ให้ alert หนึ่งทับอีกเหตุ
- เมื่อ Laser Beam ถูกตัด ให้เล่น `/alert.mp3` แบบ loop และแสดงปุ่ม `Turn off alert sound`
- การปิดเสียงมีผลเฉพาะเหตุการณ์ปัจจุบัน เมื่อ beam กลับมาปกติจะ reset เพื่อให้เหตุการณ์ครั้งถัดไปเตือนอีกครั้ง
- หาก Browser ป้องกัน autoplay ให้แสดงปุ่ม `Play alert sound` เพื่อเริ่มเสียงด้วย user interaction
- Offline: badge/การ์ดเป็นสีเทา, active alerts ถูก pause และปุ่ม Laser disabled
- Gas warning, flame detected และ beam broken ใช้สีแดง
- MQ-2 warming up และ sensor unknown ใช้สีเหลือง
- Water wet ใช้สีน้ำเงิน, dry ใช้สีเขียว
- Light bright ใช้สีเหลือง, dark ใช้สีเทา
- Laser OFF ใช้สีเทา, beam OK ใช้สีเขียว, beam broken ใช้สีแดง
- Command notification: Laser ON สี teal, Laser OFF สีเทา, failure สีแดง
- ค่าที่ไม่มีแสดง `—` หรือ `UNKNOWN`
- Laser control ถือว่าสำเร็จเมื่อ command status เป็น `applied`; ระหว่างรอ acknowledgement ปุ่มถูก disable
