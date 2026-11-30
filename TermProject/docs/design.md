# System Design

## 1. Use cases

| Use case | Actor | Input | Process | Output |
|---|---|---|---|---|
| View latest sensors | Home Owner | เปิด Dashboard | API อ่าน latest sample | ค่า, quality และเวลาล่าสุด |
| View history/events | Home Owner | เลือก metric | Query MongoDB | กราฟและ event table |
| Control Laser | Home Owner | ON/OFF | HTTP -> MQTT -> ESP32 -> ack | Applied, failed หรือ timeout |
| Monitor alerts | Resident | Sensor state เปลี่ยน | Backend สร้าง transition event | Gas, flame, water หรือ beam alert |
| Diagnose system | Administrator | Health/log request | ตรวจ API, MQTT, DB และ device | Component status |

```mermaid
flowchart LR
  Owner[Home Owner] --> Latest[View latest sensors]
  Owner --> History[View history and events]
  Owner --> Control[Control Laser ON/OFF]
  Resident --> Alert[View safety alerts]
  Admin[Administrator] --> Diagnose[Configure and diagnose]
```

## 2. System architecture

```mermaid
flowchart LR
  Sensors[DHT11 / MQ-2 / Flame / Water / LDR] --> ESP[ESP32 + OLED]
  ESP -->|Wi-Fi / MQTT telemetry| MQTT[Mosquitto]
  MQTT --> APP[FastAPI collector and REST API]
  APP --> DB[(MongoDB)]
  DB --> APP
  APP -->|HTTP JSON| WEB[React Dashboard]
  WEB -->|POST command| APP
  APP -->|MQTT laser/set| MQTT
  MQTT --> ESP
  ESP --> LASER[KY-008 Laser]
  ESP -->|laser/status ack| MQTT
```

เส้นทางข้อมูลเป็น Sensor -> ESP32 -> MQTT -> Application -> MongoDB/API -> Dashboard ส่วนเส้นทางควบคุมย้อนกลับจาก Dashboard -> API -> MQTT -> ESP32 -> Laser

## 3. Network design

ค่าต่อไปนี้ตรวจจากระบบที่กำลังทำงานวันที่ 16 กันยายน 2026 และอาจเปลี่ยนเมื่อ DHCP หรือเครือข่ายเปลี่ยน

| รายการ | ค่าปัจจุบัน |
|---|---|
| Private Wi-Fi subnet | `10.53.249.0/24` |
| Docker host / Server IP | `10.53.249.1` |
| ESP32 IP | `10.53.249.133` (DHCP; ยืนยันจาก MAC `78-E3-6D-18-41-64`) |
| MQTT | `10.53.249.1:1883` |
| Dashboard / HTTP API | `http://10.53.249.1:8000` หรือ `http://localhost:8000` บนเครื่อง Server |
| Docker network | `termproject_default`, subnet `172.22.0.0/16`, gateway `172.22.0.1` |
| Internal service names | `mqtt:1883`, `database:27017`, `application:8000` |

```mermaid
flowchart LR
  ESP["ESP32\n10.53.249.133 (DHCP)"] -->|"MQTT :1883"| HOST["Docker Host\n10.53.249.1"]
  BROWSER[Browser] -->|"HTTP :8000"| HOST
  subgraph Docker["termproject_default 172.22.0.0/16"]
    MQTT[Mosquitto]
    APP[Application]
    DB[(MongoDB)]
    MQTT <--> APP
    APP <--> DB
  end
  HOST --> Docker
```

MongoDB ไม่เปิด port สู่ LAN ส่วน MQTT และ HTTP เปิดเฉพาะ port ที่ต้องใช้ในการสาธิต

