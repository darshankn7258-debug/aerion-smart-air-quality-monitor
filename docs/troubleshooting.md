# AERION – Troubleshooting Guide

## 1. Exhaust Fan & Relay Issues

### Relay stays ON continuously when `VCC = VIN (5V)`
- **Cause:** Most 5V relay modules are **Active-LOW**. ESP32 `HIGH` is `3.3 V`, leaving `5 V - 3.3 V = 1.7 V` across `IN`, which keeps the relay latched ON.
- **Fix:** Use the **`2N2222` NPN transistor + `1 kΩ` resistor** circuit in [wiring-guide.md](wiring-guide.md), or move the relay board's `H/L` jumper (if present) to **`H` (`HIGH`)**.

### Relay clicks at `VCC = 3.3V`, but fan doesn't spin
- **Cause:** `3.3 V` is too weak to firmly close a `5 V` relay coil.
- **Fix:** Power Relay `VCC` from **`VIN (5V)`** and use the `2N2222` transistor on `IN`.

### Relay clicks, but fan never spins
- Verify the fan works by touching **Battery `+` → Fan `RED`** and **Battery `-` → Fan `BLACK`**.
- Confirm the wires are in **`COM`** and **`NO`** (not `NO` and `NC`, and not clamping plastic insulation).
- Confirm the battery voltage matches the fan label (`5 V` vs `12 V` DC).

---

## 2. 16x2 I2C LCD Issues

### Screen lights up, but no text appears
- Slowly turn the **blue contrast potentiometer** on the back of the I2C module.
- Try changing the I2C address from `0x27` to `0x3F`:
  ```cpp
  LiquidCrystal_I2C lcd(0x3F, 16, 2);
  ```

### Backlight is completely off
- Check `VCC` → `VIN (5V)` and `GND` → `GND`.
- Ensure the `LED` jumper cap on the back of the I2C board is installed.
- Confirm `SDA` → `GPIO 21` and `SCL` → `GPIO 22` are not swapped.

---

## 3. LEDs Not Turning On
- All 3 LEDs stay OFF if **`PMS5003` is not sending valid data** (`pmsValid == false`).
- Open **Serial Monitor at `115200` baud** and verify `PM2.5` is printing.
- If `PMS5003: NO DATA` appears:
  - Check `PMS_TXD` → `GPIO 16` (`PMS_RX`) and `PMS_RXD` → `GPIO 17` (`PMS_TX`).
  - Confirm `PMS5003` `VCC` is connected to **`5 V` (`VIN`)** (the internal fan must spin).
- Check LED polarity: long leg (`+`) → `GPIO 25/26/27` via resistor, short leg (`-`) → `GND`.

---

## 4. Compilation Warnings / Errors
- **`WARNING: library LiquidCrystal I2C claims to run on avr architecture(s)...`** — Harmless warning; compiles and runs normally on ESP32.
- **`expected '}' at end of input` or `undefined reference to setup()`** — Sketch copy-paste was incomplete or empty; re-open [`firmware/aerion_blynk/aerion_blynk.ino`](../firmware/aerion_blynk/aerion_blynk.ino) directly in Arduino IDE.
