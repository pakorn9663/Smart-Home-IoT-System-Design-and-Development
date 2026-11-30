# Hardware and Circuit Design

## 1. Hardware block diagram

```mermaid
flowchart LR
  DHT[DHT11] --> ESP[ESP32 DevKit V1]
  FL[KY-026 Flame] --> ESP
  W[Water Sensor] --> ESP
  G[MQ-2] --> ESP
  LDR[LDR] --> ESP
  ESP --> OLED[SSD1306 OLED]
  ESP --> LASER[KY-008 Laser]
  LASER -. beam .-> LDR
```

## 2. Pin assignment

| Device | Module pin | ESP32 / power | Interface |
|---|---|---|---|
| DHT11 | DATA / VCC / GND | GPIO4 / 3V3 / GND | Digital input |
| SSD1306 OLED | SDA / SCL / VCC / GND | GPIO21 / GPIO22 / 3V3 / GND | I2C 0x3C |
| KY-008 Laser | S / VCC / - | GPIO26 / 3V3 / GND | Digital output |
| KY-026 Flame | DO / VCC / GND | GPIO27 / 3V3 / GND | Digital input, active LOW |
| Water Sensor | AO / VCC / GND | GPIO32 / 3V3 / GND | ADC1 |
| MQ-2 | AO / VCC / GND | GPIO34 / 3V3 / GND | ADC1, input-only |
| LDR Module | AO / VCC / GND | GPIO35 / 3V3 / GND | ADC1, input-only |

GPIO25 ไม่ได้ใช้งาน เพราะ HC-SR501 PIR ถูกถอดออกจากระบบ

## 3. Wiring diagram

```mermaid
flowchart TB
  V3["ESP32 3V3"] --> RPLUS["Breadboard + rail"]
  GND["ESP32 GND"] --> RMINUS["Breadboard - rail"]

  RPLUS --> DHTV[DHT11 VCC]
  RPLUS --> OLEDV[OLED VCC]
  RPLUS --> LASERV[KY-008 VCC]
  RPLUS --> FLV[KY-026 VCC]
  RPLUS --> WV[Water VCC]
  RPLUS --> GV[MQ-2 VCC]
  RPLUS --> LV[LDR VCC]

  RMINUS --> DHTG[DHT11 GND]
  RMINUS --> OLEDG[OLED GND]
  RMINUS --> LASERG[KY-008 GND]
  RMINUS --> FLG[KY-026 GND]
  RMINUS --> WG[Water GND]
  RMINUS --> GG[MQ-2 GND]
  RMINUS --> LG[LDR GND]

  P4["GPIO4"] --- DHTD[DHT11 DATA]
  P21["GPIO21"] --- SDA[OLED SDA]
  P22["GPIO22"] --- SCL[OLED SCL]
  P26["GPIO26"] --- LS[KY-008 S]
  P27["GPIO27"] --- FDO[KY-026 DO]
  P32["GPIO32"] --- WAO[Water AO]
  P34["GPIO34"] --- GAO[MQ-2 AO]
  P35["GPIO35"] --- LAO[LDR AO]
```

ทุกโมดูลใช้ GND ร่วม รางไฟ breadboard บางรุ่นขาดกลางจึงต้องจัมป์รางหากใช้งานข้ามช่วง และแรงดันเข้าขา ESP32 ADC ต้องไม่เกิน 3.3V รายละเอียดการต่อจริงอยู่ใน `HARDWARE_TUTORIAL.md`

## 4. Calibration

| State | Threshold ปัจจุบัน |
|---|---|
| Water WET | ADC <= 2800 |
| Water DRY | ADC >= 3400 |
| Gas warning | ADC >= 800 หลัง warm-up 60 วินาที |
| Dark | LDR ADC >= 3300 |
| Laser beam OK | Laser ON และ LDR ADC < 1000 |
| Laser beam broken | Laser ON และ LDR ADC >= 1000 |

ค่าทั้งหมดมาจากชุดอุปกรณ์ปัจจุบันและต้องสอบเทียบใหม่เมื่อเปลี่ยน module, supply หรือตำแหน่ง Laser/LDR

