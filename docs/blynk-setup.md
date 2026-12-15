# AERION – Blynk IoT Setup Guide

## 1. Install Required Libraries (Arduino IDE)
Open **Sketch → Include Library → Manage Libraries…** and install:
1. **`Blynk`** by *Volodymyr Shymanskyy*
2. **`DHT sensor library`** by *Adafruit* (plus **`Adafruit Unified Sensor`**)
3. **`LiquidCrystal I2C`** by *Frank de Brabander*

Select board: **ESP32 Dev Module** (under *ESP32 Arduino*).

---

## 2. Create Template & Datastreams in Blynk Cloud
1. Log in to [blynk.cloud](https://blynk.cloud).
2. Create a **New Template**:
   - **Name:** `AERION Smart Air Quality Monitor 2`
   - **Hardware:** `ESP32`
   - **Connection Type:** `WiFi`
3. Under **Datastreams → New Datastream → Virtual Pin**, create `V0`–`V5` matching the dashboard layout:

| Virtual Pin | Name | Data Type | Min – Max | Widget |
| :--- | :--- | :--- | :--- | :--- |
| **`V0`** | Temperature | Double | `0 – 60` | Gauge |
| **`V1`** | Humidity | Double | `0 – 100` | Gauge |
| **`V2`** | PM2.5 | Integer | `0 – 500` | Gauge |
| **`V3`** | PM10 | Integer | `0 – 500` | Gauge |
| **`V4`** | Gas Sensor | Integer | `0 – 4095` | Gauge |
| **`V5`** | Fan | Integer | `0 – 1` | Switch |

---

## 3. Configure Credentials in Firmware
Open [`firmware/aerion_blynk/aerion_blynk.ino`](../firmware/aerion_blynk/aerion_blynk.ino) and update:

```cpp
#define BLYNK_TEMPLATE_ID   "TMPL3iIYgdJ-s"
#define BLYNK_TEMPLATE_NAME "AERION Smart Air Quality Monitor 2"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

char ssid[] = "YOUR_WIFI_NAME";
char pass[] = "YOUR_WIFI_PASSWORD";
```

---

## 4. Fan Control Modes
- **Automatic:** When `PM2.5 > 35`, the Red LED, Buzzer, and Exhaust Fan turn ON automatically (`V5` updates to `1`).
- **Manual Override (`V5` Switch):** Toggling the **Fan** switch ON in the Blynk app forces the exhaust fan ON regardless of `PM2.5`. Toggling it OFF returns the fan to automatic air-quality control.
