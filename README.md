# esp32-pulse-keychain

Pocket-sized, rechargeable **OLED & haptic keychains** built on the **ESP32-C3** across a unified 3-phase product evolution:

1. **v1.0 Standalone Pocket Gadget (Firmware Complete & Bench-Verified):** Single ESP32-C3 Super Mini unit with realistic 30 FPS animated OLED eyes (`HAPPY`, `IDLE`, `LOVE`, `CURIOUS`, `WINK`, `SAD`, `LETHARGIC`, `SLEEPY`, `EXCITED`, `ACK`), a commercial digital Clock + Battery `%` + BLE Status screen (`GPIO0` `2 × 100 kΩ` ADC divider), LEDC PWM haptics, ESP32-C3 `GPIO3` deep sleep, and a playable 30 FPS **Chrome Dino Runner** mini-game with persistent NVS high score (`Preferences.h`).
2. **v1.5 Paired Long-Distance Keychain:** Inside a **`40.0 × 50.0 × 25.5 mm`** v1.1 4-part support-free easy drop-in 3D-printed shell (`front_body`, `mid_tray`, `back_cover`, `battery_divider`; dual-case print plate, zero-desolder open U-notches), each keychain auto-connects over **Bluetooth Low Energy (BLE)** (`h2zero/NimBLE-Arduino`) to its **React Native / Expo** companion mobile app, which relays encrypted pings over cellular/Wi-Fi via **Supabase Realtime / Push** so pressing Unit A instantly vibrates and animates Unit B anywhere in the world.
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
|  GPIO0 Bat ADC     |                      |                    |                           |                    |                      |  GPIO0 Bat ADC     |
+--------------------+                      +--------------------+                           +--------------------+                      +--------------------+
```

---

## Hardware BOM Summary (Per Unit)

| Component | Specification | Notes |
| :--- | :--- | :--- |
| **MCU** | ESP32-C3 Super Mini | `18.0 × 22.52 mm`, BLE 5.0, native USB-C CDC |
| **Display** | 0.96" Dual-Color SSD1306 I2C OLED | `128 × 64` (yellow `y=0..15`, blue `y=16..63`), addr `0x3C`, `27.3 × 27.8 mm` |
| **Charger** | Type-C TP4056 Module | `17 × 28 mm`, **`R3` swapped to `4.7 kΩ` through-hole (`~255 mA`, `~0.5C`)** |
| **Battery** | `PowerMaster PM-6510` 3.7V 500 mAh LiPo (`502535`) | `5.0 × 25.0 × 35.0 mm`, protected pouch cell (test-fitted in `back_cover`) |
| **Haptics** | 10 × 3 mm 3V Coin ERM Motor | Switched via `2N2222A` / `MPS 2222` NPN + `1 kΩ` + `1N5819` |
| **Controls** | `6 × 6 mm` Tactile + `MSK-12C02`-class Mini Slide Switch | Direct-fit `3.8 mm` button stem (no printed plunger) + parameterized `7.0 × 3.0 × 3.6 mm` power slide switch |
| **Battery Sense** | `2 × 100 kΩ` Resistors (`GPIO0`) | 3-point divider (`switched 5V/VIN` → `100 kΩ` → `GPIO0` → `100 kΩ` → `GND`) |

> [!CAUTION]
> **TP4056 `R3` Safety Modification:** Stock TP4056 modules ship with `R3 = 1.2 kΩ` (`1000 mA` charge current), which exceeds safe limits for a `500 mAh` cell (`2.0C`). **You MUST replace `R3` with `3.9 kΩ` (`~307 mA`, `~0.61C`) or `4.7 kΩ` (`~255 mA`, `~0.51C`)** before connecting the LiPo. Unit A is bench-verified with a **`4.7 kΩ` through-hole resistor** (`~0.5C`). See [`hardware/bom.md`](hardware/bom.md) and [`docs/assembly_guide.md`](docs/assembly_guide.md).

### Locked ESP32-C3 Pinout

| Function | ESP32-C3 Pin | Notes |
| :--- | :--- | :--- |
| **Push Button (UI / Dino / Wake)** | `GPIO3` | RTC-capable wake pin, `INPUT_PULLUP` (active LOW) |
| **Vibration Motor (PWM)** | `GPIO4` | Drives `2N2222A` / `MPS 2222` base via `1 kΩ` resistor (LEDC PWM) |
| **OLED I2C SDA** | `GPIO6` | Non-strapping I2C data line |
| **OLED I2C SCL** | `GPIO7` | Non-strapping I2C clock line |
| **Battery Sense (ADC)** | `GPIO0` | ADC1 channel (`2 × 100 kΩ` divider downstream of `SS12D00G3`) |

*(Strapping pins `GPIO2`, `GPIO8`, and `GPIO9` are strictly avoided.)*

---

## v1.0 Firmware Features & One-Button UX

Built with modular non-blocking C++ (`firmware/src/display_ui.*`, `game_dino.*`, `haptics.*`, `ble_link.*`, `power_mgr.*`, `main.cpp`):

### 3-Page Carousel & Controls
| Action | Behavior |
| :--- | :--- |
| **Default Home (`EYES`)** | Realistic 30 FPS squircle eyes with dual catchlights, natural saccades, blinks, and emotional decay: **`HAPPY` (smiling after interaction) → `IDLE` (35 s) → `SAD` (75 s) → `SLEEPY` + dim OLED (105 s) → `OLED OFF` (135 s) → `GPIO3` Deep Sleep (150 s standalone on battery)**. |
| **Low Battery (`<= 20%`)** | Eyes automatically become **dim, heavy, and lethargic/sad** with a subtle blinking low-battery indicator in the top yellow strip. |
| **1st Short Press (from Eyes)** | Switches to **`STATUS` screen**: custom rounded-segment digital clock (`HH:MM` + blinking `:`, `AM/PM`, `:SS`), graphical battery icon + `%` + live voltage / `USB` badge, and BLE status glyph. |
| **2nd Short Press (from Status)** | Switches to **`DINO` Lobby**: shows `"DINO RUNNER"` + persistent NVS high score (`HI`) in the upper yellow strip. |
| **3rd Short Press (from Dino Lobby)** | Returns to **`EYES`**. |
| **10 s Inactivity (any non-playing page)** | Automatically returns to **`EYES`**. |
| **Hold `2.0 s` (any page)** | Yellow top progress bar fills smoothly → launches **30 FPS Chrome Dino Runner** with a `LAUNCH_BUZZ` haptic ramp. |
| **Tap during Dino Runner** | Instant zero-latency jump (+ 110 ms jump buffer) with `15 ms` haptic tap; milestone buzz every 100 pts; collision triggers double-buzz and saves all-time `HI` score to ESP32 NVS (`Preferences.h`). Hold `2.0 s` to exit back to `EYES`. |
| **Double Press on `EYES` (BLE connected)** | Sends `HEARTBEAT` (`0x01`) + battery `%` to the paired phone app; incoming BLE pings wake the OLED, trigger matching expressions + PWM haptic patterns, and send `ACK` (`0x04`). |

### USB Serial CLI (`115200` baud)
- `r` — Full system status (`OLED`, `BLE`, `GPIO0` raw mV / `Vbat` / `%`, RTC clock, `GPIO3`, Dino `HI`)
- `T HH:MM[:SS]` or `E <unix_epoch>` — Sync wall-clock RTC (persisted to NVS & preserved across deep sleep)
- `p1`..`p4` — Simulate incoming BLE pings (`HEARTBEAT`, `THINKING_OF_YOU`, `URGENT_BUZZ`, `ACK`)
- `b <0..100|off>` — Simulate battery percentage (e.g., `b 12` previews low-battery lethargic eyes)
- `g` — Launch Dino Runner | `m` / `v` — Motor test patterns | `0..9` — Preview eye moods | `z` — Test immediate `GPIO3` deep sleep

---

## Shared BLE GATT Contract

Defined identically in [`firmware/include/ble_protocol.h`](firmware/include/ble_protocol.h) and [`mobile/src/constants/bleProtocol.ts`](mobile/src/constants/bleProtocol.ts):

- **Advertising Names:** `PulseKey-A` / `PulseKey-B`
- **Service UUID:** `4fafc201-1fb5-459e-8fcc-c5c9c331914b`
- **`TX_NOTIFY` (Keychain → Phone):** `beb5483e-36e1-4688-b7f5-ea07361b26a8` (`NOTIFY | READ`) — `[event_code, battery_pct]`
- **`RX_WRITE` (Phone → Keychain):** `cba1d466-344c-4be3-ab3f-189f80dd7518` (`WRITE | WRITE_NR`) — `[ping_type, pattern_id]` *(plus optional 5-byte `[0xFE, unix_epoch_le32]` wall-clock sync extension)*
- **Event / Ping Codes:** `0x01` Heartbeat, `0x02` Thinking of You (double press), `0x03` Urgent Buzz (long press), `0x04` Delivery ACK

---

## Build & Flash (`PlatformIO`)

```powershell
# Build both paired targets
pio run -d firmware -e unit_a -e unit_b

# Flash Unit A (keep SS12D00G3 power switch OFF when plugging USB-C into ESP32-C3!)
pio run -d firmware -e unit_a -t upload
```

---

## Milestone Roadmap

- **M1: Mechanical CAD & Enclosure Fabrication (`DONE — v1.1 Drop-In Redesign`)** — Upgraded from v1.0 (`36.0 × 45.0 × 22.0 mm`) to a roomier **`40.0 × 50.0 × 25.5 mm`** 4-part support-free drop-in shell (`front_body`, `mid_tray`, `back_cover`, `battery_divider`, `unit_count = 2` dual-case plate) with zero-desolder open U-notches, `2.5–3.0 mm` solid rear stoppers, and `45°` slide-switch thumb scallop (PR #27).
- **M2: Hardware Prep, Power Safety & Wiring (`IN PROGRESS — Unit A Wired`)** — TP4056 `R3` swap (`4.7 kΩ`, `~255 mA`), OLED + button + `GPIO0` battery divider + `MPS 2222` motor stage verified on bench (pending motor power-lead re-solder & final shell closure; see [`docs/assembly_guide.md`](docs/assembly_guide.md)).
- **M3: ESP32-C3 Peripheral, Mini-Game & BLE Firmware (`DONE — Verified on Unit A`)** — Full commercial 3-page OLED UI, non-blocking PWM haptics, 30 FPS Chrome Dino Runner + NVS high score, `GPIO0` battery ADC + lethargic low-battery eyes, `GPIO3` deep-sleep wake, and NimBLE auto-advertising GATT server (`unit_a` & `unit_b`).
- **M4: Companion Mobile App & Cloud Relay** — React Native / Expo Dev Client (`react-native-ble-plx`), background auto-reconnect, Android foreground service, and Supabase Realtime / Push relay.
- **M5: BLE Power Optimization & Telemetry** — Measured idle/active/deep-sleep current draw in [`docs/power_budget.md`](docs/power_budget.md).
- **M6: Final Assembly, Field Test & v1.0 Release** — Shell integration, cross-network 4G/5G field tests, and `v1.0.0` release.
- **M7: v2 Commercial Hardware — Custom 4-Layer KiCad PCB** — Integrated `ESP32-C3-MINI-1` schematic (`MCP73831`/`BQ24074`, `AP2112K-3.3`, `USBLC6-2SC6`, `5.1 kΩ` CC, `GPIO0` divider), 4-layer layout with RF keep-out, DRC/Gerbers, and slim ~15 mm v2 enclosure.
