# AERION – Smart Air Quality Monitor

An **ESP32-based Smart Air Quality Monitoring & Automated Exhaust Control System** featuring real-time particulate matter (`PM1.0`, `PM2.5`, `PM10`), temperature, humidity, and gas monitoring with local **16x2 I2C LCD** pages, **status LEDs**, **buzzer alert**, **automated DC exhaust fan** (via `2N2222` + `5V` relay), and **Blynk IoT** cloud dashboard integration.

---

## System Architecture

```mermaid
flowchart LR
    PMS["PMS5003 (UART2: RX16, TX17)"] --> ESP["ESP32 Dev Module"]
    DHT["DHT11 (GPIO 4)"] --> ESP
    MQ["MQ135 Gas (ADC GPIO 34)"] --> ESP

    ESP --> LCD["16x2 I2C LCD (SDA 21, SCL 22)"]
    ESP --> LEDS["Green/Yellow/Red LEDs (25, 26, 27)"]
    ESP --> BUZ["Buzzer (GPIO 18)"]
    ESP -->|"GPIO 23 -> 1kΩ"| NPN["2N2222 NPN Transistor"]
    NPN --> RELAY["5V Relay Module"]
    BAT["External Battery (5V / 12V)"] --> RELAY
    RELAY --> FAN["3-Wire DC Exhaust Fan"]
    ESP <-->|"Wi-Fi (V0-V5)"| BLYNK["Blynk IoT Cloud & App"]
```

---

## Repository Structure

```text
aerion-smart-air-quality-monitor/
├── README.md
├── .gitignore
├── docs/
│   ├── wiring-guide.md          # Complete ESP32 pinout, LCD, 2N2222 + Relay + 3-wire Fan wiring
│   ├── blynk-setup.md           # Blynk Cloud template, V0-V5 datastreams & dashboard setup
│   └── troubleshooting.md       # Relay/fan, LCD contrast/address, PMS5003 & LED debugging
└── firmware/
    ├── aerion_blynk/
    │   └── aerion_blynk.ino     # Main ESP32 firmware with Blynk IoT (V0-V5) + manual fan switch
    ├── aerion_offline/
    │   └── aerion_offline.ino   # Standalone offline firmware (LCD + Serial Monitor only)
    └── fan_relay_test/
        └── fan_relay_test.ino   # 5-second relay & exhaust fan hardware verification sketch
```

---

## Hardware Components

| Component | Purpose |
| :--- | :--- |
| **ESP32 Dev Module** | Main microcontroller & Wi-Fi controller |
| **PMS5003** | Laser particulate matter sensor (`PM1.0`, `PM2.5`, `PM10`) |
| **DHT11** | Ambient temperature (`°C`) & relative humidity (`%`) |
| **MQ135** | Air quality / gas sensor (`0–4095` 12-bit ADC) |
| **16x2 I2C LCD (`0x27`)** | Cycles through Air Quality, Temp/Humidity, and Gas pages every 3s |
| **Green / Yellow / Red LEDs** | Visual air quality indicators (`GPIO 25`, `26`, `27`) |
| **Active Buzzer** | Audible alert when air quality is `POOR` (`GPIO 18`) |
| **1-Channel 5V Relay + `2N2222` + `1 kΩ`** | Isolates & switches external DC exhaust fan safely from `GPIO 23` |
| **3-Wire DC Exhaust Fan + Battery** | Automatic ventilation when `PM2.5 > 35` (or via Blynk switch) |

---

## Air Quality Thresholds (`PM2.5`)

| `PM2.5` Range | Status | LED | Buzzer | Exhaust Fan |
| :--- | :--- | :--- | :--- | :--- |
| **`0 – 15`** | `GOOD` | Green (`GPIO 25`) | OFF | OFF |
| **`16 – 35`** | `MODERATE` | Yellow (`GPIO 26`) | OFF | OFF |
| **Above `35`** | `POOR` | Red (`GPIO 27`) | **ON** | **ON** |
| **No PMS Data** | `NO PMS` | All OFF | OFF | OFF *(unless manual `V5` is ON)* |

---

## Quick Start

1. **Wire the hardware** using [docs/wiring-guide.md](docs/wiring-guide.md).
2. *(Optional)* Test the relay & fan first by uploading [`firmware/fan_relay_test/fan_relay_test.ino`](firmware/fan_relay_test/fan_relay_test.ino).
3. **Configure Blynk** (`V0`–`V5`) following [docs/blynk-setup.md](docs/blynk-setup.md).
4. Open [`firmware/aerion_blynk/aerion_blynk.ino`](firmware/aerion_blynk/aerion_blynk.ino), fill in `BLYNK_AUTH_TOKEN`, `ssid`, and `pass`, and upload to **ESP32 Dev Module**.
5. Open **Serial Monitor at `115200` baud** to inspect live readings.
6. If anything behaves unexpectedly, see [docs/troubleshooting.md](docs/troubleshooting.md).
