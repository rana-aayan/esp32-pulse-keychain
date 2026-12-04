# AGENTS.md — esp32-pulse-keychain

## 1. Project Overview
`esp32-pulse-keychain` is a paired, pocket-sized, rechargeable haptic & OLED keychain built on the **ESP32-C3 Super Mini**. Each keychain auto-connects over **Bluetooth Low Energy (BLE)** (`h2zero/NimBLE-Arduino`) to a lightweight **React Native / Expo (custom dev build)** companion mobile app, which relays encrypted pings over cellular/Wi-Fi via **Supabase Realtime / Push** so pressing Unit A instantly vibrates and animates Unit B anywhere in the world.

## 2. Single Source of Truth — Hardware & Pinout
Never alter pin assignments or hardware assumptions without updating `hardware/wiring.md` and `firmware/include/config.h`.

### Target BOM (Per Unit)
* **MCU:** ESP32-C3 Super Mini (`18.0 × 22.52 mm`, Bluetooth 5.0 LE)
* **Display:** 0.96" SSD1306 I2C OLED (`128 × 64`, 4-pin, `27.3 × 27.8 mm`, addr `0x3C`)
* **Charger:** Type-C TP4056 module (`17 × 28 mm`) (**MUST swap `R3` from `1.2 kΩ` to `3.9 kΩ` or `4.7 kΩ`** to cap charge current at `~250–300 mA`)
* **Battery:** `3.7 V 400 mAh` protected LiPo pouch (`602626`, `6 × 26 × 26 mm`)
* **Haptics:** `10 × 3 mm` 3V coin ERM vibration motor driven via `2N2222` NPN + `1 kΩ` base resistor + `1N5819` flyback diode
* **Controls:** `6 × 6 mm` tactile push button + `SS12D00G3` mini SPDT power slide switch

### Locked ESP32-C3 Super Mini Pinout
> **Critical ESP32-C3 Hardware Rules:**
> 1. Only **GPIO0–GPIO5** support deep-sleep wakeup (`esp_deep_sleep_enable_gpio_wakeup`). Keep the button on `GPIO3`.
> 2. Avoid strapping pins (**GPIO2, GPIO8, GPIO9**) for active peripherals to prevent boot lockups.
> 3. Never drive the vibration motor directly from a GPIO pin—always switch low-side via `2N2222` + `1N5819` flyback diode.

| Function | ESP32-C3 Pin | Notes |
| :--- | :--- | :--- |
| **Push Button (Ping / Wake)** | `GPIO3` | RTC-capable; wired to `GND` with `INPUT_PULLUP` (active LOW) |
| **Vibration Motor (PWM)** | `GPIO4` | Drives `2N2222` base via `1 kΩ` resistor (LEDC PWM) |
| **OLED I2C SDA** | `GPIO6` | Non-strapping I2C data line |
| **OLED I2C SCL** | `GPIO7` | Non-strapping I2C clock line |
| **Optional Battery Sense** | `GPIO0` | ADC1 channel (reserved for optional `2 × 100 kΩ` voltage divider) |

## 3. Shared BLE GATT Contract
Keep `firmware/include/ble_protocol.h` and `mobile/src/constants/bleProtocol.ts` strictly in sync.
* **Device Advertising Name:** `PulseKey-A` / `PulseKey-B` (set via `BLE_DEVICE_NAME`)
* **Service UUID:** `4fafc201-1fb5-459e-8fcc-c5c9c331914b`
* **`TX_NOTIFY` Char UUID (Keychain → Phone):** `beb5483e-36e1-4688-b7f5-ea07361b26a8` (`NOTIFY`) — 2-byte packet: `[event_code, battery_pct]`
* **`RX_WRITE` Char UUID (Phone → Keychain):** `cba1d466-344c-4be3-ab3f-189f80dd7518` (`WRITE`, `WRITE_NR`) — 2-byte packet: `[ping_type, pattern_id]`
* **Event / Ping Codes:** `0x01` Heartbeat, `0x02` Thinking of You (double press), `0x03` Urgent Buzz (long press), `0x04` Delivery ACK.

## 4. Repository Structure
```text
esp32-pulse-keychain/
├── AGENTS.md
├── README.md
├── .gitignore
├── cad/
│   ├── keychain_enclosure.scad     # Parametric OpenSCAD shell (35×39×21.6 mm)
│   └── exports/                    # Exported STL / 3MF print plates
├── hardware/
│   ├── bom.md                      # Part specs & TP4056 R3 charge-current math
│   ├── wiring.md                   # Pinout, motor driver schematic, power path
│   └── kicad/                      # Reserved for optional v2 custom PCB
├── firmware/
│   ├── platformio.ini              # NimBLE-Arduino + native USB CDC build flags
│   ├── include/
│   │   ├── config.h                # Pinout, BLE timing, OLED timeouts
│   │   └── ble_protocol.h          # Shared UUIDs & 2-byte packet enums
│   └── src/
│       ├── main.cpp                # State machine entry point only
│       ├── display_ui.h / .cpp     # SSD1306 idle eyes, BLE icon, ping animations
│       ├── haptics.h / .cpp        # Non-blocking PWM vibration patterns
│       ├── ble_link.h / .cpp       # NimBLE GATT server & auto-advertising
│       └── power_mgr.h / .cpp      # OLED dim/off, BLE conn params, light/deep sleep
├── mobile/                         # React Native (Expo Dev Client) BLE-to-Cloud bridge
│   ├── README.md                   # Setup & custom APK build instructions
│   ├── .env.example                # Cloud relay template (.env is gitignored)
│   └── src/
│       ├── constants/bleProtocol.ts
│       ├── services/bleManager.ts  # Auto-scan, auto-reconnect, background bridge
│       └── services/cloudRelay.ts  # Supabase Realtime / Push notification relay
└── docs/
    ├── power_budget.md             # Measured BLE idle/active current & runtime
    └── assembly_guide.md           # Enclosure prep & soldering sequence
```

## 5. Firmware Rules (PlatformIO + NimBLE)
* **Board & USB CDC:** Use `platform = espressif32`, `board = esp32-c3-devkitm-1`, `framework = arduino`, and always include `-D ARDUINO_USB_MODE=1 -D ARDUINO_USB_CDC_ON_BOOT=1` so `Serial` logs over the native USB-C port.
* **BLE Stack & Dual Targets:** Use `h2zero/NimBLE-Arduino`. Maintain dual environments `[env:unit_a]` (`-D BLE_DEVICE_NAME=\"PulseKey-A\"`) and `[env:unit_b]` (`-D BLE_DEVICE_NAME=\"PulseKey-B\"`).
* **Non-Blocking State Machines:** All OLED animations, LEDC PWM haptic patterns, button debouncing/gestures, and BLE state handling must use non-blocking `millis()` state machines—never block `loop()` with long `delay()` calls.
* **Auto-Advertising:** Immediately restart NimBLE advertising in `onDisconnect` so the companion phone app can auto-reconnect without user intervention.

## 6. Mobile Companion App Rules (React Native / Expo)
* **Language & BLE Library:** Write all app code in **TypeScript** using **`react-native-ble-plx`**.
* **Custom Dev Build Required:** Use **Expo Prebuild / custom Dev Client APK** (`npx expo prebuild` / `eas build`), never Expo Go (native BLE modules are unsupported in Expo Go).
* **Background Keep-Alive:** Run an **Android Foreground Service** with persistent notification so BLE auto-scan, auto-reconnect, and cloud relay subscriptions survive screen-off and app backgrounding.
* **Secrets Hygiene:** Keep `.env` and `*.env` gitignored; document all required keys (`EXPO_PUBLIC_SUPABASE_URL`, `EXPO_PUBLIC_SUPABASE_ANON_KEY`, `EXPO_PUBLIC_PAIR_ROOM_ID`) in `mobile/.env.example`.

## 7. CAD & Windows PowerShell / `gh` CLI Workflow Rules
* **CAD Rules:** Parameterize fit clearances with `tol = 0.22` mm; provide a support-free `print_plate` render mode; enforce a `>= 1.2 mm` LiPo isolation deck above the `602626` cell; include a rigid rear backstop behind the TP4056 USB-C connector.
* **PowerShell-Safe Commands:** Use Windows PowerShell 5.1 syntax (`;` + `$LASTEXITCODE` checks, `@' ... '@`, `--body-file`). Never use Bash heredocs (`<< 'EOF'`), `&&`/`||`, or POSIX-only utilities.
* **Git & Releases:** Use [Conventional Commits](https://www.conventionalcommits.org/), work on `feat/issue-<X>-<slug>` branches targeting `main`, and never force-push (`git push --force`) `main`.
