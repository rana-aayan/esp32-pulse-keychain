# Wiring, Pinout & Power Path — `esp32-pulse-keychain`

> **Single Source of Truth:** Pin assignments here must stay synchronized with [`AGENTS.md`](../AGENTS.md) and [`firmware/include/config.h`](../firmware/include/config.h).

---

## 1. Locked ESP32-C3 Super Mini Pinout

| Function | ESP32-C3 Pin | Direction / Type | Connected To | Hardware Notes |
| :--- | :--- | :--- | :--- | :--- |
| **Push Button (Wake / Ping)** | `GPIO3` | Input (`INPUT_PULLUP`) | `6 × 6 mm` tactile switch -> `GND` | RTC-capable (`GPIO0–GPIO5`); active LOW wake from deep sleep |
| **Vibration Motor (PWM)** | `GPIO4` | Output (LEDC PWM) | `1 kΩ` -> `2N2222` Base | Never connect motor directly to `GPIO4` |
| **OLED I2C SDA** | `GPIO6` | Bidirectional I2C | SSD1306 `SDA` | Non-strapping pin |
| **OLED I2C SCL** | `GPIO7` | Output I2C | SSD1306 `SCL` | Non-strapping pin |
| **Battery Sense (Optional)** | `GPIO0` | Analog Input (`ADC1_CH0`) | `100 kΩ / 100 kΩ` divider | Midpoint of `BAT+` to `GND`; leave unconnected if unused |
| **OLED Power** | `3V3` / `GND` | Regulated `3.3 V` | SSD1306 `VCC` / `GND` | Fed by ESP32-C3 onboard `3.3 V` LDO |

### ESP32-C3 Strapping & Wake Constraints
* **Deep-Sleep Wake Pins:** Only `GPIO0`–`GPIO5` support `esp_deep_sleep_enable_gpio_wakeup()`. Keep the wake button on `GPIO3`.
* **Strapping Pins Avoided:** `GPIO2`, `GPIO8`, and `GPIO9` control boot mode (`SPI` / `Download` / `JTAG`). Leave them unconnected to peripherals to avoid boot lockups.

---

## 2. Low-Side Haptic Motor Driver Schematic

The `10 × 3 mm` 3V coin ERM motor draws `~60–85 mA` with inductive spikes on commutation and turn-off—well above an ESP32-C3 GPIO's `~20–40 mA` absolute limit. Use a `2N2222` NPN low-side switch with a `1N5819` Schottky flyback diode:

```text
                       +3.3V (ESP32-C3 3V3 rail)
                         |
               +---------+---------+
               |                   |
           [ - | + ]          [ Cathode (band) ]
          (  Motor  )             ---
          (  10x3mm )             / \   1N5819 Flyback Diode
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

### Motor Driver Design Notes
* **Diode Orientation:** The silver cathode band on the `1N5819` **must** connect to `+3.3 V` (and the motor `+` lead); the anode connects to the `2N2222` collector (motor `-` lead). Reversing the diode shorts `+3.3 V` to `GND` when `GPIO4` goes HIGH.
* **Base Current:** $(3.3\text{ V} - 0.7\text{ V}) / 1000\ \Omega \approx 2.6\text{ mA}$, saturating the `2N2222` cleanly for `< 100 mA` collector current.
* **Alternative Supply:** Powering the motor high side from `3V3` keeps it safely near its `3.0 V` nominal rating (especially when PWM-modulated).

---

## 3. Power Path & Regulated Rail Considerations

```text
  [602626 3.7V 400mAh LiPo]
       |  (+)        |  (-)
       v             v
    +-------------------+
    |  TP4056 Type-C    |  <-- R3 MUST be 3.9 kΩ (~307 mA) or 4.7 kΩ (~255 mA)
    |  B+ / B-  Charger |
    +-------------------+
       | OUT+        | OUT-
       |             +------------------------------------+
       v                                                  |
  [SS12D00G3 Slide Switch]                                |
    (Pin 1: OUT+, Pin 2/Common: ESP32-C3 5V/VIN,          |
     Pin 3: NC)                                           |
       |                                                  |
       v                                                  v
  [ESP32-C3 Super Mini 5V/VIN]                    [ESP32-C3 GND]
       |
       +--> Onboard 3.3V LDO --> [3V3 Rail] --> OLED VCC & Motor (+)
```

### Power Rail Engineering Notes
1. **Why `TP4056 OUT+` -> `SS12D00G3` -> `ESP32-C3 5V/VIN`:**
   * The ESP32-C3 Super Mini routes its `5V` (`VBUS`) pin through an onboard `3.3 V` LDO (typically `ME6211` or `AMS1117-3.3` with low dropout `~100–300 mV` on `ME6211` variants). Feeding `3.7–4.2 V` from `OUT+` into `5V/VIN` allows the onboard LDO to regulate `3.3 V` across the LiPo's usable `3.5–4.2 V` range.
   * **Verify LDO Dropout on Your Batch:** Before final soldering, bench-test your specific ESP32-C3 Super Mini board at `3.6 V` on `5V/VIN` and confirm `3V3` stays `>= 3.15 V` under a `~120 mA` Wi-Fi TX pulse. If a board uses a high-dropout `AMS1117` (`> 1.0 V` dropout), swap the board or bypass with an external low-`I_q` `3.3 V` LDO (`HT7333` / `MCP1700` / `ME6211C33`).
2. **USB-C Flashing Safety:**
   * **Never plug USB-C into the ESP32-C3 Super Mini while the LiPo is connected and the `SS12D00G3` switch is ON**, unless you verify an isolation Schottky diode exists between `VBUS` and `5V` on your board—otherwise `5 V` USB can back-feed `TP4056 OUT+` / the battery rail.
   * Always **slide `SS12D00G3` OFF** before connecting USB-C to the ESP32-C3 for flashing or serial monitoring. Charge the battery exclusively through the **TP4056 Type-C port**.
3. **Optional Battery Divider (`GPIO0`):**
   * Connect `2 × 100 kΩ` resistors in series from `OUT+` (switched `VIN`) to `GND`, tapping the midpoint to `GPIO0` (`V_GPIO0 = V_BAT / 2`, safely below `3.3 V`). Placing the divider *after* the `SS12D00G3` switch ensures zero quiescent drain when switched OFF.

---

## 4. Assembly Wire Gauge & Routing
* **Wire Gauge:** Use **`28–30 AWG` stranded silicone wire** throughout. Silicone jacket flexibility prevents solder-pad lift inside the tight `35 × 39 × 21.6 mm` enclosure.
* **Power & Motor Leads:** `28 AWG` recommended for `B+/B-`, `OUT+/OUT-`, `SS12D00G3`, and motor leads.
* **I2C & Button Signals:** `30 AWG` recommended for `GPIO3`, `GPIO4`, `GPIO6`, `GPIO7`, and optional `GPIO0`.
* **Insulation:** Cover all exposed TP4056 underside pads, `2N2222` legs, and solder joints with **Kapton tape** in addition to the `>= 1.2 mm` printed LiPo isolation deck.
