# AERION – Complete Hardware Wiring Guide

## 1. Master ESP32 Pinout Table

| Component | Component Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **PMS5003** | `VCC` | `VIN (5V)` | Needs 5V for internal fan & laser |
| **PMS5003** | `GND` | `GND` | Common ground |
| **PMS5003** | `TXD` | **`GPIO 16` (`PMS_RX`)** | Sensor TX → ESP32 RX2 |
| **PMS5003** | `RXD` | **`GPIO 17` (`PMS_TX`)** | Sensor RX → ESP32 TX2 |
| **DHT11** | `VCC` | `3V3` (or `5V`) | 3.3V recommended for ESP32 |
| **DHT11** | `DATA` | **`GPIO 4`** | Use 10 kΩ pull-up if bare sensor |
| **DHT11** | `GND` | `GND` | Common ground |
| **MQ135** | `VCC` | `VIN (5V)` | Heater requires 5V |
| **MQ135** | `A0` (Analog Out) | **`GPIO 34`** | Use voltage divider if A0 can exceed 3.3V |
| **MQ135** | `GND` | `GND` | Common ground |
| **16x2 I2C LCD** | `VCC` | `VIN (5V)` | Backlight & contrast need 5V |
| **16x2 I2C LCD** | `GND` | `GND` | Common ground |
| **16x2 I2C LCD** | `SDA` | **`GPIO 21`** | I2C Data |
| **16x2 I2C LCD** | `SCL` | **`GPIO 22`** | I2C Clock |
| **Green LED** | Anode (`+` long leg) | **`GPIO 25`** | Via 220 Ω–330 Ω resistor; short leg → `GND` |
| **Yellow LED** | Anode (`+` long leg) | **`GPIO 26`** | Via 220 Ω–330 Ω resistor; short leg → `GND` |
| **Red LED** | Anode (`+` long leg) | **`GPIO 27`** | Via 220 Ω–330 Ω resistor; short leg → `GND` |
| **Buzzer** | `+` | **`GPIO 18`** | `-` → `GND` |
| **Exhaust Fan Driver** | Control Input | **`GPIO 23`** | Via `1 kΩ` resistor → `2N2222` Base (`B`) |

---

## 2. Exhaust Fan + 5V Relay + `2N2222` Transistor Wiring

Most 1-channel 5V relay modules are **Active-LOW** (`IN` pulled to `GND` turns the relay ON). Because the ESP32 outputs `3.3 V` for `HIGH`, powering the relay at `5 V` (`VIN`) leaves a `1.7 V` drop (`5 V - 3.3 V`), which can keep an Active-LOW relay stuck ON. Adding a **`2N2222` NPN transistor** solves this cleanly.

### `2N2222` Pinout (TO-92, flat face toward you, legs down)

```text
   ___
  |   |   (flat side facing you)
  |___|
  | | |
  E B C   (2N2222 / 2N2222A / PN2222)
```

*(Note: `P2N2222A` has `C - B - E` reversed. If `B` is disconnected and the relay stays ON, swap `E` and `C`.)*

### Control Side (ESP32 → `2N2222` → Relay)

| From | To |
| :--- | :--- |
| ESP32 **`GPIO 23`** | **`1 kΩ` resistor** → `2N2222` **Base (`B`)** |
| `2N2222` **Emitter (`E`)** | ESP32 **`GND`** |
| `2N2222` **Collector (`C`)** | Relay **`IN`** |
| Relay **`VCC`** | ESP32 **`VIN (5V)`** |
| Relay **`GND`** | ESP32 **`GND`** |

### Load Side (Battery → Relay → 3-Wire DC Exhaust Fan)

Standard 3-wire DC cooling fans use **Red (`+`)**, **Black (`-`)**, and **White (RPM tachometer signal)**.

| From | To |
| :--- | :--- |
| **Battery `+`** (5V or 12V matching fan label) | Relay **`COM`** |
| Relay **`NO`** (Normally Open) | Exhaust Fan **Red (`+`)** |
| **Battery `-`** | Exhaust Fan **Black (`-`)** |
| Exhaust Fan **White** | **Leave disconnected** (insulate tip with tape) |

```text
ESP32                 2N2222               5V Relay Module
-----                 ------               ---------------
VIN (5V) --------------------------------> VCC
GND      ------+-------------------------> GND
               |
GPIO 23 --[1kΩ]-- B (Base)
               +-- E (Emitter)
                   C (Collector) --------> IN

External Battery (+5V / +12V)
  (+) -----------------------------------> COM
                                           NO --------> Fan RED (+)
  (-) ------------------------------------------------> Fan BLACK (-)
                                                        Fan WHITE (unused)
```

> **Safety:** Never connect the external battery `+` directly to any ESP32 pin. With a relay module, the battery/fan circuit is isolated from the ESP32.
