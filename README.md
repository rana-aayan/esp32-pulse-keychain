# esp32-pulse-keychain

Pocket-sized, rechargeable **OLED & haptic keychains** built on the **ESP32-C3** across a unified 3-phase product evolution:

1. **v1.0 Standalone Pocket Gadget:** Single ESP32-C3 Super Mini unit with animated OLED faces, PWM haptics, and a playable 30 FPS **Chrome Dino Runner** mini-game with persistent NVS high score (`Preferences.h`) so Unit A is fun right away.
2. **v1.5 Paired Long-Distance Keychain:** Inside a `36.0 × 45.0 × 22.0 mm` 5-part support-free 3D-printed shell (`front_body`, `mid_tray`, `back_cover`, `battery_divider`, `button_cap`), each keychain auto-connects over **Bluetooth Low Energy (BLE)** (`h2zero/NimBLE-Arduino`) to its **React Native / Expo** companion mobile app, which relays encrypted pings over cellular/Wi-Fi via **Supabase Realtime / Push** so pressing Unit A vibrates and animates Unit B anywhere in the world.
3. **v2.0 Commercial-Ready Hardware:** Custom 4-layer KiCad PCB (`ESP32-C3-MINI-1`, `MCP73831` or `BQ24074` safe charger, `AP2112K-3.3` LDO, `USBLC6-2SC6` ESD, `5.1 kΩ` CC1/CC2 resistors, `GPIO0` battery voltage divider) inside a slim ~15 mm v2 enclosure.

---

## End-to-End System Architecture

```text
+--------------------+     BLE (NimBLE)     +--------------------+     Supabase Realtime     +--------------------+     BLE (NimBLE)     +--------------------+
|    Keychain A      | ===================> |   Companion App A  | ------------------------> |   Companion App B  | ===================> |    Keychain B      |
|  ("PulseKey-A")    |   TX_NOTIFY (2 B)    |  (Expo / ble-plx)  |   Push / Cloud Relay      |  (Expo / ble-plx)  |    RX_WRITE (2 B)    |  ("PulseKey-B")    |
|                    | <=================== |                    | <------------------------ |                    | <=================== |                    |
|  GPIO3 Button      |    RX_WRITE ACK      |  Android FG Svc    |     Encrypted Ping        |  Android FG Svc    |   TX_NOTIFY ACK      |  GPIO4 Haptic PWM  |
|  GPIO6/7 OLED      |                      |  Auto-Reconnect    |                           |  Auto-Reconnect    |                      |  GPIO6/7 OLED      |
+--------------------+                      +--------------------+                           +--------------------+                      +--------------------+
```

---

## Hardware BOM Summary (Per Unit)

| Component | Specification | Notes |
| :--- | :--- | :--- |
| **MCU** | ESP32-C3 Super Mini | `18.0 × 22.52 mm`, BLE 5.0, native USB-C CDC |
| **Display** | 0.96" SSD1306 I2C OLED | `128 × 64`, addr `0x3C`, `27.3 × 27.8 mm` |
| **Charger** | Type-C TP4056 Module | `17 × 28 mm`, **`R3` swapped to `4.7 kΩ` through-hole (`~255 mA`, `~0.5C`)** |
| **Battery** | `PowerMaster PM-6510` 3.7V 500 mAh LiPo (`502535`) | `5.0 × 25.0 × 35.0 mm`, protected pouch cell (test-fitted in `back_cover`) |
| **Haptics** | 10 × 3 mm 3V Coin ERM Motor | Switched via `2N2222` NPN + `1 kΩ` + `1N5819` |
| **Controls** | `6 × 6 mm` Tactile + `SS12D00G3` | Momentary wake/ping button + SPDT power switch |

> [!CAUTION]
> **TP4056 `R3` Safety Modification:** Stock TP4056 modules ship with `R3 = 1.2 kΩ` (`1000 mA` charge current), which exceeds safe limits for a `500 mAh` cell (`2.0C`). **You MUST replace `R3` with `3.9 kΩ` (`~307 mA`, `~0.61C`) or `4.7 kΩ` (`~255 mA`, `~0.51C`)** before connecting the LiPo. Unit A is bench-verified with a **`4.7 kΩ` through-hole resistor** (`~0.5C`). See [`hardware/bom.md`](hardware/bom.md).

### Locked ESP32-C3 Pinout

| Function | ESP32-C3 Pin | Notes |
| :--- | :--- | :--- |
| **Push Button (Ping / Wake)** | `GPIO3` | RTC-capable wake pin, `INPUT_PULLUP` (active LOW) |
| **Vibration Motor (PWM)** | `GPIO4` | Drives `2N2222` base via `1 kΩ` resistor (LEDC PWM) |
| **OLED I2C SDA** | `GPIO6` | Non-strapping I2C data line |
| **OLED I2C SCL** | `GPIO7` | Non-strapping I2C clock line |
| **Optional Battery Sense** | `GPIO0` | ADC1 channel (`2 × 100 kΩ` divider) |

*(Strapping pins `GPIO2`, `GPIO8`, and `GPIO9` are strictly avoided.)*

---

## Shared BLE GATT Contract

Defined identically in [`firmware/include/ble_protocol.h`](firmware/include/ble_protocol.h) and [`mobile/src/constants/bleProtocol.ts`](mobile/src/constants/bleProtocol.ts):

- **Advertising Names:** `PulseKey-A` / `PulseKey-B`
- **Service UUID:** `4fafc201-1fb5-459e-8fcc-c5c9c331914b`
- **`TX_NOTIFY` (Keychain → Phone):** `beb5483e-36e1-4688-b7f5-ea07361b26a8` (`NOTIFY`) — `[event_code, battery_pct]`
- **`RX_WRITE` (Phone → Keychain):** `cba1d466-344c-4be3-ab3f-189f80dd7518` (`WRITE`, `WRITE_NR`) — `[ping_type, pattern_id]`
- **Event / Ping Codes:** `0x01` Heartbeat, `0x02` Thinking of You (double press), `0x03` Urgent Buzz (long press), `0x04` Delivery ACK

---

### One-Button UX

| Mode | Short Press | Long Press (`1.5 s`) |
| :--- | :--- | :--- |
| **Companion Mode** | Send BLE ping (or cycle OLED expressions standalone) | Launch **Dino Runner Game Mode** |
| **Dino Runner Game Mode** | Instant jump + `15 ms` haptic tap | Exit back to **Companion Mode** |

*(In Game Mode, colliding with an obstacle triggers a double-buzz haptic pattern and persists the all-time high score to ESP32 NVS via `Preferences.h`.)*

---

## Milestone Roadmap

- **M1: Mechanical CAD & Enclosure Fabrication** — Parametric `36.0 × 45.0 × 22.0 mm` 5-part OpenSCAD sandwich (`front_body`, `mid_tray`, `back_cover`, `battery_divider`, `button_cap`, `tol = 0.22`), `>= 1.2 mm` LiPo isolation deck, and support-free 3D prints.
- **M2: Hardware Prep, Power Safety & Wiring** — TP4056 `R3` swap (`4.7 kΩ` through-hole, `~255 mA`), bench charge verification, and peripheral wiring.
- **M3: ESP32-C3 Peripheral, Mini-Game & BLE Firmware** — SSD1306 animations, non-blocking PWM haptics, button gestures, standalone 30 FPS Dino Runner mini-game with NVS high score (`Preferences.h`), single-button mode switcher, and NimBLE auto-advertising GATT server.
- **M4: Companion Mobile App & Cloud Relay** — React Native / Expo Dev Client (`react-native-ble-plx`), background auto-reconnect, Android foreground service, and Supabase Realtime / Push relay.
- **M5: BLE Power Optimization & Telemetry** — BLE connection interval tuning, OLED auto-sleep, `GPIO3` deep-sleep wake, and measured power budget.
- **M6: Final Assembly, Field Test & v1.0 Release** — Shell integration, cross-network 4G/5G field tests, assembly guide, and `v1.0.0` release.
- **M7: v2 Commercial Hardware — Custom 4-Layer KiCad PCB** — Integrated `ESP32-C3-MINI-1` schematic (`MCP73831`/`BQ24074`, `AP2112K-3.3`, `USBLC6-2SC6`, `5.1 kΩ` CC, `GPIO0` divider), 4-layer layout with RF keep-out, DRC/Gerbers, and slim ~15 mm v2 enclosure.
