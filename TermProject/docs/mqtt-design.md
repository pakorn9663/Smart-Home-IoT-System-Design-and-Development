# MQTT Topic and Payload Design

Root topic: `smarthome/home/esp32-01`

## 1. Topics

| Topic | Direction | QoS used | Retain | Purpose |
|---|---|---:|---|---|
| `/telemetry` | ESP32 -> Application | 0 | No | Sensor snapshot ทุก 500 ms |
| `/status` | ESP32/LWT -> Application | Publish 0, LWT 1 | Yes | Online/offline และ boot ID |
| `/laser/set` | Application -> ESP32 | 1 | No | Laser ON/OFF command |
| `/laser/status` | ESP32 -> Application | 0 | Yes | Applied Laser state และ command acknowledgement |

ไม่มี `/alert` topic ใน implementation ปัจจุบัน Backend สร้าง event จากการเปลี่ยนค่า boolean ใน telemetry แล้วเก็บลง `event_logs` เพื่อลด topic และไม่ส่ง event ซ้ำทุก sample

## 2. Telemetry payload

```json
{
  "schema_version": 1,
  "device_id": "esp32-01",
  "boot_id": "186DE378-437D3AD2",
  "seq": 120,
  "uptime_ms": 60000,
  "laser": true,
  "readings": {
    "temperature_c": 29.3,
    "humidity_pct": 40,
    "mq2_raw": 134,
    "water_raw": 4095,
    "ldr_raw": 411
  },
  "states": {
    "gas_warning": false,
    "flame_detected": false,
    "water_detected": false,
    "dark": false,
    "laser_beam_broken": false
  },
  "quality": {
    "dht": "VALID",
    "mq2": "VALID",
    "flame": "VALID",
    "water": "VALID",
    "ldr": "VALID"
  }
}
```

DHT ที่อ่านไม่ได้ส่ง `null` ไม่ส่ง NaN ค่า MQ-2, Water และ LDR เป็น ADC raw 0-4095

## 3. Status and command payloads

Online status:

```json
{"device_id":"esp32-01","boot_id":"186DE378-437D3AD2","online":true}
```

Laser command:

```json
{"command_id":"550e8400-e29b-41d4-a716-446655440000","command":"ON"}
```

Laser acknowledgement:

```json
{"device_id":"esp32-01","command_id":"550e8400-e29b-41d4-a716-446655440000","laser":true,"result":"applied"}
```

Command ไม่ retain เพื่อไม่ให้คำสั่งเก่าถูก replay หลัง reconnect ส่วน status และ applied state retain เพื่อให้ subscriber ใหม่เห็นสถานะล่าสุด Backend ใช้ server UTC `received_at`; `uptime_ms` ไม่ใช่เวลาปฏิทิน

