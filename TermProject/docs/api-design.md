# REST Web API Design

Base URL: `http://<server-ip>:8000`

## 1. Endpoints

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/api/health` | Application, MongoDB และ MQTT health |
| GET | `/api/devices` | รายการ devices |
| GET | `/api/devices/{device_id}` | Device detail/status |
| GET | `/api/sensors/latest?device_id=...` | Latest readings, states, quality และ freshness |
| GET | `/api/sensors/history?device_id=...&metric=...&limit=60` | Sensor history 1-1000 records |
| GET | `/api/events?device_id=...&limit=20` | Event transitions |
| POST | `/api/devices/{device_id}/command` | ส่ง Laser ON/OFF |
| GET | `/api/commands/{command_id}` | Poll pending/applied/failed/timeout |

## 2. Command flow

Request:

```json
{"command":"ON"}
```

Accepted response (`202`):

```json
{"command_id":"550e8400-e29b-41d4-a716-446655440000","status":"pending"}
```

Acknowledged status:

```json
{
  "command_id":"550e8400-e29b-41d4-a716-446655440000",
  "device_id":"esp32-01",
  "command":"ON",
  "status":"applied",
  "requested_at":"2026-09-16T10:26:06Z",
  "ack_at":"2026-09-16T10:26:07Z",
  "error":null
}
```

API ตรวจว่า device online และไม่ stale ก่อน publish จากนั้น client poll command status จนได้ acknowledgement หรือ timeout 5 วินาที

## 3. Error responses

| HTTP | Condition |
|---:|---|
| 404 | Device หรือ command ไม่พบ |
| 409 | ESP32 offline/stale |
| 422 | Command ไม่ใช่ ON/OFF หรือ query ไม่ถูกต้อง |
| 503 | MQTT publish ไม่สำเร็จ |

Latest endpoint คืน `online=false`, ปิด active states และรายงาน Laser OFF เมื่อ telemetry เก่ากว่า 10 วินาที เพื่อไม่แสดงข้อมูล cached เป็นสถานะสด

