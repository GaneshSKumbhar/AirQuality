# AirSense — IoT Air Quality Monitor 🚀

## 🌟 Project Overview

Real-time **IoT Air Quality Monitoring System** built with:

- **ESP32** microcontroller
- **MQ135** gas sensor (CO₂, NH₃, Smoke, Benzene, Alcohol)
- **DHT11** temperature & humidity sensor
- **Passive Buzzer** for local alerts
- **Firebase Realtime Database** for cloud storage
- **Modern Web Dashboard** with live charts & gauges

**Key Features:**

- AQI calculation (0-500 scale: Good/Moderate/Dangerous)
- Live temperature/humidity monitoring
- Historical charts (last 20 readings)
- Visual/audible alerts when AQI > 300
- Data sync every **5 seconds**
- Zero external libraries for web (pure Firebase JS)

## 📋 Hardware Requirements

```
ESP32 Dev Board
├── MQ135 Gas Sensor    → GPIO34 (Analog)
├── DHT11 Temp/Hum      → GPIO4  (Digital)
├── Passive Buzzer      → GPIO26 (PWM Tone)
├── 10kΩ Pull-up (DHT11 Data)
└── Jumper Wires + Breadboard
```

**Power:** 3.3V/5V USB (ESP32 auto-regulates sensors)

## 🔧 Step-by-Step Setup

### 1. Hardware Wiring

Follow exact pins from `AirQualit.ino`:

| Sensor     | ESP32 Pin        | Notes                           |
| ---------- | ---------------- | ------------------------------- |
| MQ135 VCC  | 3.3V             |                                 |
| MQ135 GND  | GND              |                                 |
| MQ135 AO   | GPIO34           | **Analog Read**           |
| DHT11 VCC  | 3.3V             |                                 |
| DHT11 GND  | GND              |                                 |
| DHT11 Data | **GPIO4**  | **+10kΩ pull-up to VCC** |
| Buzzer +   | **GPIO26** | **Passive PWM Buzzer**    |
| Buzzer -   | GND              |                                 |

> ⚠️ **MQ135 needs 24h preheat** for accurate calibration.

### 2. Arduino IDE Setup & Code Upload

1. Install **Arduino IDE 2.x**
2. Add **ESP32 Board Package**:
   ```
   File → Preferences → Additional Boards: 
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Select **Tools → Board → ESP32 Arduino → ESP32 Dev Module**
4. **Install Libraries** (via Library Manager):
   - `Firebase ESP32 Client` (v4.4+)
   - `DHT sensor library` (Adafruit)
5. Open `AirQualit.ino` & **update credentials**:
   ```cpp
   #define WIFI_SSID      "YOUR_WIFI"
   #define WIFI_PASSWORD  "YOUR_PASS"
   #define USER_EMAIL     "your@email.com"
   #define USER_PASSWORD  "yourpass"
   ```
6. **Upload** (ESP32 in Boot mode: hold BOOT button)

![Arduino IDE Code](images/IDEcode.png)

### 3. Firebase Setup (5 mins)

1. Go to [Firebase Console](https://console.firebase.google.com/)
2. **Create New Project** → `airquality-yourname`
3. Enable **Realtime Database**:
   ```
   Project Settings → Realtime Database → Create Database
   Start in **test mode** (unlock for dev)
   ```
4. **Add Web App** (for config):
   - Get `firebaseConfig` → paste in `index.html`
5. **Authentication**:
   ```
   Authentication → Sign-in method → Email/Password → Enable
   Add user: ganeshkumbhar638@gmail.com / ganesh123
   ```
6. **Database Rules** (test mode OK):
   ```json
   {
     "rules": {
       ".read": "auth != null",
       ".write": "auth != null"
     }
   }
   ```
7. **Copy**:
   - `apiKey`
   - `databaseURL`

- Update `index.html` & `AirQualit.ino`

![Firebase Console](images/Firebase.png)

### 4. Test & Deploy Dashboard

1. Open `index.html` in browser (Live Server or `file://`)
2. **Auto-signs in** → Live data appears in **5s**
3. **Host Free**:
   - **GitHub Pages**: Push repo → Settings → Pages
   - **Netlify**: Drag `index.html` folder
   - **Firebase Hosting**: `firebase deploy`

![Live Dashboard Screenshot](images/Dashboard.png)

## 🎯 Thresholds & Alerts

| Metric             | Good  | Alert Trigger           |
| ------------------ | ----- | ----------------------- |
| **AQI**      | 0-149 | >300**Dangerous** |
| **Temp**     | -     | >40°C                  |
| **Humidity** | -     | >90%                    |

**Buzzer**: 3x beeps (300ms/100ms) every 5s on alert.

## 🐛 Troubleshooting

| Issue              | Fix                                       |
| ------------------ | ----------------------------------------- |
| No WiFi            | Check SSID/PASS, signal strength          |
| Firebase Auth Fail | Verify email/pass in Auth Users           |
| No Data            | Check DB paths:`/sensors`, `/history` |
| DHT NaN            | Add 10kΩ pull-up, check wiring           |
| Buzzer Silent      | Use**passive** buzzer, GPIO26 PWM   |
| AQI Stuck          | Preheat MQ135 24h, clean sensor           |

## 📱 Live Paths in Firebase

```
/sensors/*     ← Live readings
/history/*     ← Last 20 samples (charts)
/device/*      ← ESP32 status/IP
```

## 🚀 Next Steps

- [ ] Add PM2.5 (PMS5003)
- [ ] Mobile PWA alerts
- [ ] Multiple ESP32 rooms
- [ ] Weather API correlation

**Data every 5s • Built with ESP32 + Firebase • Zero server costs**

---

*AirSense v1.0 by Ganesh Kumbhar • ESP32 Core v3.x compatible*"
