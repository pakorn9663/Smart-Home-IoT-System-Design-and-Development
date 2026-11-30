# Requirement Traceability

## Functional requirements

| Requirement | Design | Implementation | Test |
|---|---|---|---|
| FR-01 DHT11 Temperature/Humidity | hardware.md | smart_home.ino | T01 |
| FR-02 LDR Bright/Dark | hardware.md | smart_home.ino, App.tsx | T02 |
| FR-03 MQ-2 warning | hardware.md | smart_home.ino, App.tsx | T03 |
| FR-04 Flame active LOW | hardware.md | smart_home.ino, App.tsx | T04 |
| FR-05 Water hysteresis | hardware.md | smart_home.ino, App.tsx | T05 |
| FR-06 OLED local display | hardware.md | smart_home.ino | T06 |
| FR-07 Laser Beam Barrier | hardware.md, dashboard-design.md | smart_home.ino, App.tsx, alert.mp3 | T07, T18 |
| FR-08 MQTT JSON telemetry | mqtt-design.md | smart_home.ino, app.py | T08 |
| FR-09 Online/offline freshness | mqtt-design.md, dashboard-design.md | smart_home.ino, app.py, App.tsx | T09 |
| FR-10 Database/history | database-design.md | app.py, MongoDB | T10 |
| FR-11 Dashboard latest/quality/time | dashboard-design.md | App.tsx | T11 |
| FR-12 Laser command + ack | mqtt-design.md, api-design.md | App.tsx, app.py, smart_home.ino | T12 |
| FR-13 History graph/event table | dashboard-design.md | App.tsx, app.py | T13 |
| FR-14 Transition events | database-design.md | app.py | T14 |
| FR-15 REST API | api-design.md | app.py | T15 |
| FR-16 Sensor-to-Dashboard E2E | design.md | all runtime components | T16 |
| FR-17 Dashboard-to-Laser E2E | design.md | App.tsx, app.py, smart_home.ino | T17 |

## Non-functional requirements

| Requirement | Implementation | Test/evidence |
|---|---|---|
| NFR-01 Update/ack latency | 500 ms firmware + web polling, 5 s timeout | N01 |
| NFR-02 MQTT reconnect | Wi-Fi/MQTT retry + Paho loop | N02 |
| NFR-03 Desktop/responsive UI | Mantine responsive SimpleGrid/AppShell | N03 |
| NFR-04 Docker Compose start | docker-compose.yml + Dockerfile | N04 |
| NFR-05 External configuration | .env/config.h ignored; example files supplied | N05 |
| NFR-06 Local loop during network loss | non-blocking reconnect in firmware loop | N06 |
| NFR-07 Stale/invalid handling | API 10 s stale guard + JSON null/quality | N07 |

Paths are relative to the project root: design files are under `docs/`, firmware under `esp32/smart_home/`, backend under `backend/`, and Dashboard under `web/src/`.
