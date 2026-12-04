# esp32-pulse-keychain

Paired, pocket-sized, rechargeable IoT haptic & OLED keychains built around the **ESP32-C3 Super Mini**. Pressing the button on Unit A sends an encrypted cloud MQTT ping so Unit B wakes its `0.96"` OLED with an expressive animation and plays a haptic vibration pattern—and vice versa—from anywhere with Wi-Fi, all packed inside a `35 × 39 × 21.6 mm` 3D-printed shell.

---

## System Architecture

```text
+----------------------------------+          TLS MQTT (Port 8883)          +----------------------------------+
|             UNIT A               |       HiveMQ Cloud / EMQX Broker       |             UNIT B               |
|                                  |                                        |                                  |
|  [GPIO3 Button]                  |   pub: pulse-keychain/unit_b/inbox     |                  [GPIO3 Button]  |
|        |                         | -------------------------------------> |                        |         |
|        v                         |                                        |                        v         |
|  [ESP32-C3 Super Mini]           |   pub: pulse-keychain/unit_a/inbox     |           [ESP32-C3 Super Mini]  |
|   |- GPIO6/7 I2C -> [SSD1306]    | <------------------------------------- |    [SSD1306] <- GPIO6/7 I2C -|   |
|   |- GPIO4 PWM   -> [2N2222]     |                                        |     [2N2222] <- GPIO4 PWM   -|   |
|   |                  +-> [Motor] |   status: pulse-keychain/<id>/status   |    [Motor] <-+               |   |
+----------------------------------+                                        +----------------------------------+
         ^                                                                                    ^
         | 3.7V 400mAh LiPo -> TP4056 (R3=3.9-4.7k) -> SS12D00G3 Switch                       |
```

---

## Hardware Summary (Per Unit)

| Component | Specification | Notes |
| :--- | :--- | :--- |
| **MCU** | ESP32-C3 Super Mini | `18.0 × 22.52 mm`, native USB-C CDC |
| **Display** | 0.96" SSD1306 OLED | `128 × 64`, I2C (`0x3C`), `27.3 × 27.8 mm` |
| **Charger** | Type-C TP4056 Module | `17 × 28 mm`, **requires `R3` swap (`3.9–4.7 kΩ`)** |
| **Battery** | 3.7V 400 mAh LiPo (`602626`) | `6 × 26 × 26 mm`, integrated protection PCB |
| **Haptics** | 10 × 3 mm 3V Coin ERM Motor | Driven via `2N2222` NPN + `1 kΩ` + `1N5819` |
| **Controls** | `6 × 6 mm` Tactile + `SS12D00G3` | Momentary wake/ping button + SPDT power switch |

> [!CAUTION]
> **Mandatory TP4056 `R3` Modification:** Stock TP4056 boards ship with `R3 = 1.2 kΩ` (`1000 mA` charge current), which is unsafe for a `400 mAh` (`2.5C`) LiPo cell. **You MUST replace `R3` with `3.9 kΩ` (`~307 mA`) or `4.7 kΩ` (`~255 mA`)** before connecting the battery. See [`hardware/bom.md`](hardware/bom.md) for the exact math.

### Locked ESP32-C3 Pinout

| Function | GPIO | Notes |
| :--- | :--- | :--- |
| **Push Button (Wake / Ping)** | `GPIO3` | RTC-capable deep-sleep wake, `INPUT_PULLUP` (active LOW) |
| **Vibration Motor (PWM)** | `GPIO4` | Drives `2N2222` base through `1 kΩ` resistor (LEDC PWM) |
| **OLED I2C SDA** | `GPIO6` | Non-strapping I2C data line |
| **OLED I2C SCL** | `GPIO7` | Non-strapping I2C clock line |
| **Optional Battery Sense** | `GPIO0` | ADC1 channel (reserved for optional `2 × 100 kΩ` divider) |

*(Strapping pins `GPIO2`, `GPIO8`, and `GPIO9` are intentionally avoided.)*

---

## Repository Layout

```text
esp32-pulse-keychain/
├── AGENTS.md                       # Hardware, firmware, CAD & workflow rules
├── README.md                       # Project overview & milestone roadmap
├── .gitignore
├── cad/
│   ├── keychain_enclosure.scad     # Parametric OpenSCAD shell (35×39×21.6 mm)
│   └── exports/                    # Tracked STL / 3MF print plates
├── hardware/
│   ├── bom.md                      # 1-unit & 2-unit BOM + TP4056 R3 math
│   ├── wiring.md                   # Pinout, 2N2222 schematic & power path
│   └── kicad/                      # Reserved for optional v2 custom PCB
├── firmware/
│   ├── platformio.ini              # Shared [env] + unit_a / unit_b targets
│   ├── include/
│   │   ├── config.h                # Pinout & sleep constants
│   │   ├── protocol.h              # MQTT topic schema, PingType & JSON struct
│   │   └── secrets.example.h       # Credential template (secrets.h gitignored)
│   └── src/                        # Non-blocking firmware modules
└── docs/
    ├── power_budget.md             # Mode power draw & 400 mAh runtime estimates
    └── assembly_guide.md           # Enclosure prep & soldering guide
```

---

## Milestone Roadmap

- **M1: Mechanical CAD & Enclosure Fabrication** — Parametric OpenSCAD shell (`tol = 0.22`), LiPo isolation deck, and support-free 3D prints for both units.
- **M2: Hardware Prep, Power Safety & Wiring** — TP4056 `R3` swap (`3.9–4.7 kΩ`), bench charge verification, and motor/OLED harness bring-up.
- **M3: Core Peripheral Firmware** — PlatformIO USB-C CDC bring-up, SSD1306 eye/alert animations, non-blocking LEDC PWM haptics, and button gestures.
- **M4: Long-Distance IoT Networking** — JSON protocol serialization, WiFiManager captive portal setup, and TLS MQTT (`unit_a` ↔ `unit_b`) with ACK.
- **M5: Low-Power Optimization & Telemetry** — ESP32-C3 deep sleep with `GPIO3` RTC wake, configurable polling, and measured current budget.
- **M6: Final Assembly, Field Test & v1.0 Release** — Full enclosure integration, cross-network testing, assembly documentation, and `v1.0.0` release.
