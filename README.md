# esp32-pulse-keychain

Paired, pocket-sized, rechargeable **BLE haptic & OLED keychains** built on the **ESP32-C3 Super Mini** inside a `35 × 39 × 21.6 mm` 3D-printed shell. As soon as a keychain is switched on, it auto-connects over **Bluetooth Low Energy (BLE)** to its companion mobile app, which bridges pings over cellular/Wi-Fi via a cloud backend so pressing Unit A vibrates and animates Unit B anywhere in the world.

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
| **Charger** | Type-C TP4056 Module | `17 × 28 mm`, **mandatory `R3` swap (`3.9–4.7 kΩ`)** |
| **Battery** | 3.7V 400 mAh LiPo (`602626`) | `6 × 26 × 26 mm`, protected pouch cell |
| **Haptics** | 10 × 3 mm 3V Coin ERM Motor | Switched via `2N2222` NPN + `1 kΩ` + `1N5819` |
| **Controls** | `6 × 6 mm` Tactile + `SS12D00G3` | Momentary wake/ping button + SPDT power switch |

> [!CAUTION]
> **TP4056 `R3` Safety Modification:** Stock TP4056 modules ship with `R3 = 1.2 kΩ` (`1000 mA` charge current), which exceeds safe limits for a `400 mAh` cell (`2.5C`). **You MUST replace `R3` with `3.9 kΩ` (`~307 mA`) or `4.7 kΩ` (`~255 mA`)** before connecting the LiPo. See [`hardware/bom.md`](hardware/bom.md).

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

## Milestone Roadmap

- **M1: Mechanical CAD & Enclosure Fabrication** — Parametric OpenSCAD shell (`tol = 0.22`), `>= 1.2 mm` LiPo isolation deck, and support-free 3D prints.
- **M2: Hardware Prep, Power Safety & Wiring** — TP4056 `R3` swap (`3.9–4.7 kΩ`), bench charge verification, and peripheral wiring.
- **M3: ESP32-C3 Peripheral & BLE Firmware** — SSD1306 animations, non-blocking PWM haptics, button gestures, and NimBLE auto-advertising GATT server.
- **M4: Companion Mobile App & Cloud Relay** — React Native / Expo Dev Client (`react-native-ble-plx`), background auto-reconnect, Android foreground service, and Supabase Realtime / Push relay.
- **M5: BLE Power Optimization & Telemetry** — BLE connection interval tuning, OLED auto-sleep, `GPIO3` deep-sleep wake, and measured power budget.
- **M6: Final Assembly, Field Test & v1.0 Release** — Shell integration, cross-network 4G/5G field tests, assembly guide, and `v1.0.0` release.
