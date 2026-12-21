# Wiring, Pinout & Power Path — `esp32-pulse-keychain`

> **Single Source of Truth:** Keep this file synchronized with [`AGENTS.md`](../AGENTS.md) and [`firmware/include/config.h`](../firmware/include/config.h).

---

## 1. Locked ESP32-C3 Super Mini Pinout

| Function | ESP32-C3 Pin | Mode / Type | Connected To | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **Push Button (Ping / Wake)** | `GPIO3` | Input (`INPUT_PULLUP`) | `6 × 6 mm` tactile switch -> `GND` | RTC-capable (`GPIO0–GPIO5`); active LOW deep-sleep wake |
| **Vibration Motor (PWM)** | `GPIO4` | Output (LEDC PWM) | `1 kΩ` -> `2N2222A` / `MPS 2222` Base | Never drive motor directly from GPIO |
| **OLED I2C SDA** | `GPIO6` | Bidirectional I2C | SSD1306 `SDA` | Non-strapping pin |
| **OLED I2C SCL** | `GPIO7` | Output I2C | SSD1306 `SCL` | Non-strapping pin |
| **Battery Sense** | `GPIO0` | Analog Input (`ADC1_CH0`) | `100 kΩ / 100 kΩ` divider | Installed on Unit A; reports `battery_pct` in OLED Status & BLE `TX_NOTIFY` |
| **OLED Power** | `3V3` / `GND` | Regulated `3.3 V` | SSD1306 `VCC` / `GND` | Powered from onboard `3.3 V` LDO |

> **Critical ESP32-C3 Rules:**
> - Only `GPIO0–GPIO5` support `esp_deep_sleep_enable_gpio_wakeup()`. Keep the wake button on `GPIO3`.
> - Avoid strapping pins (`GPIO2`, `GPIO8`, `GPIO9`) for peripherals to prevent boot lockups.

---

## 2. Low-Side Haptic Motor Driver Schematic

```text
                       +3.3V (ESP32-C3 3V3 rail)
                         |
               +---------+---------+
               |                   |
           [ + | - ]          [ Cathode (band) ]
          (  Motor  )             ---
          ( 10x3 mm )             / \   1N5819 Flyback Diode
               |                  ---   (reverse-biased)
               |                   |
               +---------+---------+
                         |
                     Collector (C)
                       |/
  GPIO4 ----[ 1 kΩ ]---|   2N2222 (NPN)
                       |\
                     Emitter (E)
                         |
                        GND
```

* **Flyback Diode Orientation:** The silver cathode band of the `1N5819` connects to `+3.3 V` (motor `+`); the anode connects to the `2N2222` collector (motor `-`).
* **Base Resistor:** `1 kΩ` limits `GPIO4` draw to `~2.6 mA` while saturating the `2N2222` cleanly for `~60–85 mA` motor current.

---

## 3. Power Path

```text
  [PowerMaster PM-6510 502535 3.7V 500mAh LiPo]
       | (+)         | (-)
       v             v
    +-------------------+
    |  TP4056 Type-C    |  <-- R3 swapped to 4.7 kΩ through-hole (~255 mA, ~0.5C; verified)
    |  B+ / B-  Charger |
    +-------------------+
       | OUT+        | OUT-
       |             +------------------------------------+
       v                                                  |
  [SS12D00G3 Slide Switch]                                |
    (Pin 1: OUT+, Pin 2/Common: ESP32-C3 5V/VIN)          |
       |                                                  |
       v                                                  v
  [ESP32-C3 Super Mini 5V/VIN]                    [ESP32-C3 GND]
       |
       +--> Onboard 3.3V LDO --> [3V3 Rail] --> OLED VCC & Motor (+)
```

### Power & Flashing Safety Notes
1. **LDO Check:** Confirm your ESP32-C3 Super Mini batch's onboard `3.3 V` LDO maintains `>= 3.15 V` on `3V3` with `3.6 V` applied to `5V/VIN` under BLE TX load.
2. **USB-C Flashing:** Always slide `SS12D00G3` **OFF** before plugging USB-C directly into the ESP32-C3 Super Mini for flashing or serial logs, preventing USB `5 V` back-feed onto the LiPo rail. Charge solely through the TP4056 USB-C port.
3. **Optional `GPIO0` Divider:** Place the `2 × 100 kΩ` divider *downstream* of `SS12D00G3` (between switched `VIN` and `GND`, midpoint to `GPIO0`) so there is zero quiescent drain when switched OFF.

---

## 4. Wire Gauge & Insulation
* **Wire Gauge:** Use **`28–30 AWG` stranded silicone wire** (`28 AWG` for `B+/B-`, `OUT+/OUT-`, switch, and motor; `30 AWG` for `GPIO3`, `GPIO4`, `GPIO6`, `GPIO7`, `GPIO0`).
* **Insulation & Enclosure Stack:** Wrap all exposed solder pads on the TP4056 underside, `2N2222` leads, and switch pins with **Kapton tape** above the `>= 1.2 mm` printed `battery_divider` isolation deck inside the `36.0 × 45.0 × 22.0 mm` 5-part shell (`front_body`, `mid_tray`, `back_cover`, `battery_divider`, `button_cap`).
