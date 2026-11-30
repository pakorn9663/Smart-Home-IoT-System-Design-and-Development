# Database Design

Database name: `smarthome` (MongoDB)

## 1. Collections and fields

### sensor_readings

| Field | Type | Description |
|---|---|---|
| device_id | string | Device identity |
| boot_id | string | Boot session identity |
| seq | integer | Sequence ภายใน boot |
| uptime_ms | integer | ESP32 uptime |
| laser | boolean | Applied Laser state |
| readings | object | Temperature, humidity และ ADC raw values |
| states | object | Boolean sensor states |
| quality | object | VALID, INVALID, UNKNOWN หรือ WARMING_UP |
| received_at | date | UTC server receive time |

Indexes: unique `device_id + boot_id + seq`, และ `device_id + received_at`

### device_status

| Field | Type | Description |
|---|---|---|
| device_id | string | Unique device |
| online | boolean | MQTT/LWT state |
| boot_id | string | Current boot |
| last_seen | date | Last MQTT activity |
| last_telemetry_at | date | Last telemetry |
| latest_sample | object | Latest complete telemetry |
| laser | boolean | Latest applied Laser state |

Index: unique `device_id`

### event_logs

| Field | Type | Description |
|---|---|---|
| event_id | string | UUID |
| device_id | string | Source device |
| type | string | gas_warning, flame_detected, water_detected, dark หรือ laser_beam_broken |
| active | boolean | true=ENTERED, false=CLEARED |
| value | number/null | ADC raw ที่เกี่ยวข้อง |
| received_at | date | UTC event time |

Indexes: unique `event_id`, และ `device_id + received_at`

### commands

| Field | Type | Description |
|---|---|---|
| command_id | string | UUID ที่ผูก request กับ ack |
| device_id | string | Target device |
| command | string | ON หรือ OFF |
| status | string | pending, applied, failed หรือ timeout |
| requested_at | date | Request time |
| ack_at | date/null | ESP32 acknowledgement time |
| error | string/null | Failure detail |

Index: unique `command_id`

## 2. Example documents

```json
{
  "device_id": "esp32-01",
  "boot_id": "186DE378-437D3AD2",
  "seq": 120,
  "readings": {"temperature_c": 29.3, "humidity_pct": 40, "mq2_raw": 134, "water_raw": 4095, "ldr_raw": 411},
  "states": {"gas_warning": false, "flame_detected": false, "water_detected": false, "dark": false, "laser_beam_broken": false},
  "quality": {"dht": "VALID", "mq2": "VALID", "flame": "VALID", "water": "VALID", "ldr": "VALID"},
  "laser": true,
  "received_at": "2026-09-16T10:26:07.248Z"
}
```

```json
{
  "event_id": "550e8400-e29b-41d4-a716-446655440000",
  "device_id": "esp32-01",
  "type": "laser_beam_broken",
  "active": true,
  "value": 1750,
  "received_at": "2026-09-16T10:26:07.248Z"
}
```

State transition ถูก insert เมื่อ boolean state เปลี่ยนเท่านั้น จึงไม่สร้าง event ซ้ำทุก telemetry

