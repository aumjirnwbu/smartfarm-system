# 🌱 SmartFarm Plant1 — Auto Watering System

ระบบรดน้ำต้นไม้อัตโนมัติด้วย ESP32 + MQTT + Web Dashboard  
พัฒนาสำหรับวิชา **CS423 Internet of Things and Applications**

---

## 📋 ภาพรวมระบบ

ระบบนี้ทำการตรวจวัดความชื้นในดินแบบ Real-time และรดน้ำอัตโนมัติเมื่อความชื้นต่ำกว่าค่าที่กำหนด โดยสื่อสารผ่าน MQTT Broker และแสดงผลบน Web Dashboard

```
[ESP32 + Soil Sensor] ──MQTT──> [broker.hivemq.com] <──MQTT── [Web Dashboard]
         ↓                                                            ↓
   ควบคุม Relay/LED                                      แสดงกราฟ + ควบคุม
```

---

## 🗂️ โครงสร้างไฟล์

```
smartfarm-system/
├── sketch.ino          # โค้ด ESP32 (Arduino C++)
├── diagram.json        # วงจร Wokwi
├── wokwi.toml          # config สำหรับ Wokwi
├── libraries.txt       # รายการ Library ที่ใช้
└── index.html          # Web Dashboard (ใช้แยกต่างหาก)
```

---

## 🔧 อุปกรณ์และการเชื่อมต่อ (Wokwi)

| อุปกรณ์ | GPIO | หน้าที่ |
|---------|------|---------|
| Soil Moisture Sensor | 34 | อ่านค่าความชื้น (Analog) |
| Relay Module | 25 | ควบคุมปั๊มน้ำ |
| LED สีแดง (DRY) | 26 | แสดงสถานะดินแห้ง |
| LED สีเขียว (WET) | 27 | แสดงสถานะดินชื้น |
| LED สีฟ้า (PUMP) | 33 | แสดงสถานะปั๊มทำงาน |
| Push Button | 14 | รดน้ำแบบ Manual |

---

## 📡 MQTT Topics

| Topic | Direction | รูปแบบ | หน้าที่ |
|-------|-----------|--------|---------|
| `smartfarm/plant1/soil` | ESP32 → Dashboard | `{"moisture": 65, "pump": false}` | ส่งค่าความชื้น |
| `smartfarm/plant1/status` | ESP32 → Dashboard | `PUMP_ON` / `PUMP_OFF` | สถานะปั๊ม |
| `smartfarm/plant1/cmd` | Dashboard → ESP32 | `ON` | สั่งรดน้ำ |
| `smartfarm/plant1/config` | Dashboard → ESP32 | JSON | ปรับค่า threshold |
| `smartfarm/plant1/sim` | Dashboard → ESP32 | `MANUAL` / `DRY` / `WET` / `RESET` / ตัวเลข | จำลองความชื้น |

---

## 🚀 วิธีติดตั้งและใช้งาน

### ส่วนที่ 1: ESP32 บน Wokwi

1. เปิด [https://wokwi.com](https://wokwi.com) แล้วสร้าง Project ใหม่ (ESP32)
2. นำโค้ดจาก `sketch.ino` วางในช่อง Editor
3. นำเนื้อหาจาก `diagram.json` วางในแท็บ Diagram
4. ติดตั้ง Library ตาม `libraries.txt`:
   - `WiFi` (built-in)
   - `PubSubClient` by Nick O'Leary
5. กด **▶ Start Simulation**
6. ดู Serial Monitor จะเห็น:
   ```
   WiFi Connected!
   Connecting MQTT...connected
   | Moisture: 65
   { "moisture": 65, "pump": false }
   ```

### ส่วนที่ 2: Web Dashboard

1. เปิดไฟล์ `index.html` ด้วย Browser ใดก็ได้ (ไม่ต้องมี server)
2. ใส่ค่า Broker: `broker.hivemq.com` Port: `8884`
3. กด **Connect**
4. เมื่อเชื่อมต่อสำเร็จ Dashboard จะแสดงข้อมูลจาก Wokwi แบบ Real-time

---

## ⚙️ การปรับค่าพารามิเตอร์

ปรับได้จาก Dashboard โดยตรง:

| พารามิเตอร์ | ค่าเริ่มต้น | คำอธิบาย |
|------------|-----------|---------|
| Water below | 40% | รดน้ำเมื่อความชื้นต่ำกว่าค่านี้ |
| Stop above | 70% | หยุดรดน้ำเมื่อความชื้นสูงกว่าค่านี้ |
| Duration | 5s | ระยะเวลารดน้ำต่อรอบ |
| Drain Speed | 0.3%/tick | ความเร็วการลดลงของความชื้น (Sim) |
| Watering Boost | +25% | ความชื้นที่เพิ่มขึ้นหลังรดน้ำ (Sim) |

---

## 🎮 การใช้งาน Simulator

| ปุ่ม | หน้าที่ |
|------|---------|
| **ดินแห้ง** | ตั้งความชื้น → 10% (trigger รดน้ำอัตโนมัติ) |
| **ดินชื้น** | ตั้งความชื้น → 90% |
| **ดินปกติ** | Reset ความชื้น → 50% |
| **Slider** | ปรับความชื้นแบบ Manual |
| **Force Water Now** | สั่งรดน้ำทันที |

---

## 📊 ฟีเจอร์ของ Dashboard

- **Moisture History Chart** — กราฟแสดงประวัติความชื้นแบบ Real-time
- **Watering Event Log** — บันทึกทุกครั้งที่มีการรดน้ำ (Pre/Post/Delta)
- **Auto Analysis** — วิเคราะห์อัตราการรดน้ำ, Min / Max Moisture, Pump On Time Total
- **ETA** — คำนวณเวลาก่อนที่จะต้องรดน้ำครั้งถัดไป

---

## 🛠️ Library ที่ใช้

```
WiFi.h          — ESP32 WiFi (built-in)
PubSubClient    — MQTT Client สำหรับ ESP32
mqtt.js         — MQTT Client สำหรับ Browser (CDN)
Chart.js 4.4.1  — กราฟ Moisture History (CDN)
```

---

## 🌐 Infrastructure

```
Broker:   broker.hivemq.com (Public MQTT Broker)
Protocol: MQTT (ESP32), WSS port 8884 (Browser)
Frontend: HTML/CSS/JS (Static, ไม่ต้องมี Backend)
Simulation: Wokwi (https://wokwi.com)
```

---

## 👤 ผู้พัฒนา

- **aumjirnwbu** — CS423 Internet of Things and Applications
- Broker: HiveMQ Public Broker
- Simulation: Wokwi ESP32
