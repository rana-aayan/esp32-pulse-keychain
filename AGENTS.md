# AGENTS.md — esp32-pulse-keychain

## 1. Project Overview
`esp32-pulse-keychain` is a pocket-sized, rechargeable haptic & OLED keychain built on the **ESP32-C3** across a unified 3-phase product evolution:
* **v1.0 Standalone Pocket Gadget:** Single ESP32-C3 Super Mini unit with animated OLED faces, PWM haptics, and a playable 30 FPS Chrome Dino Runner mini-game with persistent NVS high score (`Preferences.h`) so Unit A is fun right away.
* **v1.5 Paired Long-Distance Keychain:** Auto-connects over **Bluetooth Low Energy (BLE)** (`h2zero/NimBLE-Arduino`) to a lightweight **React Native / Expo (custom dev build)** companion mobile app, which relays encrypted pings over cellular/Wi-Fi via **Supabase Realtime / Push** so pressing Unit A instantly vibrates and animates Unit B anywhere in the world.
* **v2.0 Commercial-Ready Hardware:** Custom 4-layer KiCad PCB (`ESP32-C3-MINI-1`, `MCP73831` or `BQ24074` safe charger, `AP2112K-3.3` LDO, `USBLC6-2SC6` ESD, `5.1 kΩ` CC1/CC2 resistors, `GPIO0` battery voltage divider) inside a slim ~15 mm v2 enclosure.

## 2. Single Source of Truth — Hardware & Pinout
Never alter pin assignments or hardware assumptions without updating `hardware/wiring.md` and `firmware/include/config.h`.

### Target BOM (Per Unit)
* **MCU:** ESP32-C3 Super Mini (`18.0 × 22.52 mm`, Bluetooth 5.0 LE)
* **Display:** 0.96" SSD1306 I2C OLED (`128 × 64`, 4-pin, `27.3 × 27.8 mm`, addr `0x3C`)
* **Charger:** Type-C TP4056 module (`17 × 28 mm`) (**`R3` swapped from `1.2 kΩ` to `4.7 kΩ` through-hole resistor** — caps CC charge current at `~255 mA`, `~0.5C` for the `500 mAh` cell; `3.9 kΩ` / `~307 mA` also acceptable)
* **Battery:** `PowerMaster PM-6510` `3.7 V 500 mAh` protected LiPo pouch (`502535`, `5.0 × 25.0 × 35.0 mm`) — physically test-fitted in the printed `back_cover`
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
│   ├── keychain_enclosure.scad     # Parametric 5-part OpenSCAD shell (36.0×45.0×22.0 mm)
│   └── exports/                    # Exported STL / 3MF print plates
├── hardware/
│   ├── bom.md                      # Part specs & TP4056 R3 charge-current math
│   ├── wiring.md                   # Pinout, motor driver schematic, power path
│   └── kicad/                      # v2.0 4-layer KiCad PCB project (ESP32-C3-MINI-1)
├── firmware/
│   ├── platformio.ini              # NimBLE-Arduino + native USB CDC build flags
│   ├── include/
│   │   ├── config.h                # Pinout, BLE timing, OLED timeouts
│   │   └── ble_protocol.h          # Shared UUIDs & 2-byte packet enums
│   └── src/
│       ├── main.cpp                # State machine entry point only
│       ├── display_ui.h / .cpp     # SSD1306 idle eyes, BLE icon, ping animations
│       ├── game_dino.h / .cpp      # Non-blocking 30 FPS Dino Runner + NVS high score (Preferences.h)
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
* **Single-Button Mode State Machine:**
  * **Companion Mode:** Short press sends a BLE ping (or cycles OLED expressions when standalone); long press (`1.5 s`) launches **Game Mode**.
  * **Game Mode (Dino Runner):** Short press triggers an instant jump + `15 ms` haptic tap; collision triggers a double-buzz and saves the all-time high score to NVS via `Preferences.h`; long press returns to **Companion Mode**.
* **Auto-Advertising:** Immediately restart NimBLE advertising in `onDisconnect` so the companion phone app can auto-reconnect without user intervention.

## 6. Mobile Companion App Rules (React Native / Expo)
* **Language & BLE Library:** Write all app code in **TypeScript** using **`react-native-ble-plx`**.
* **Custom Dev Build Required:** Use **Expo Prebuild / custom Dev Client APK** (`npx expo prebuild` / `eas build`), never Expo Go (native BLE modules are unsupported in Expo Go).
* **Background Keep-Alive:** Run an **Android Foreground Service** with persistent notification so BLE auto-scan, auto-reconnect, and cloud relay subscriptions survive screen-off and app backgrounding.
* **Secrets Hygiene:** Keep `.env` and `*.env` gitignored; document all required keys (`EXPO_PUBLIC_SUPABASE_URL`, `EXPO_PUBLIC_SUPABASE_ANON_KEY`, `EXPO_PUBLIC_PAIR_ROOM_ID`) in `mobile/.env.example`.

## 7. CAD Rules
* **OpenSCAD Constraints:** `36.0 × 45.0 × 22.0 mm` 5-part support-free sandwich (`front_body`, `mid_tray`, `back_cover`, `battery_divider`, `button_cap`); parameterize fit clearances with `tol = 0.22` mm; provide a support-free `print_plate` render mode; enforce a `>= 1.2 mm` LiPo isolation deck above the `502535` cell; include a rigid rear backstop behind the TP4056 USB-C connector.

## 7.5. v2 Custom PCB Rules (KiCad)
* **4-Layer Stackup & Footprint:** Use a 4-layer stackup (`Signal / GND / 3.3V / Signal`) sized to match the `27.3 × 27.8 mm` OLED footprint.
* **RF Module & Keep-Out:** Use the pre-certified **`ESP32-C3-MINI-1`** module with a strict copper keep-out zone on all layers underneath the PCB antenna.
* **Power Path & USB-C Protection:**
  * LiPo charger: **`MCP73831`** (`R_prog = 3.9 kΩ` for `~250 mA` charge current) or **`BQ24074`**.
  * Regulator: **`AP2112K-3.3`** 3.3V LDO.
  * USB-C interface: **`USBLC6-2SC6`** ESD protection IC and **`5.1 kΩ`** CC1/CC2 pull-down resistors for native USB-C sink detection.
  * Battery sense: **`GPIO0`** ADC voltage divider (`2 × 470 kΩ` + `100 nF` decoupling capacitor).

## 8. Autonomous Workflow & Safety Rules (`--dangerously-skip-permissions`)

### Strict Workspace & Privacy Boundaries
* **Stay Inside This Repo:** NEVER read, search, list, or modify any file or directory outside the `esp32-pulse-keychain` repository root. If a tool (`pio`, `openscad`, `node`, `gh`) is missing from `PATH`, stop and ask me for the path—never scan `C:\` or `F:\`.
* **No Destructive Commands:** Never run `Remove-Item -Recurse -Force` (or `rm -rf`) on parent directories, never wipe `git` history, and never touch system/user config files outside this repo.
* **Secrets Protection:** Never read, print, or commit `.env`, `*.env`, or live Supabase keys. Only edit `mobile/.env.example`.

### "Me-Friendly" Execution Style
* **Act Directly:** Edit files directly in the workspace, run local builds/checks (`pio run -e unit_a`, `pio run -e unit_b`, `npx tsc --noEmit` in `mobile/`), and fix any errors you introduce. Never give me code snippets to copy-paste manually.
* **Keep Summaries Tight:** After finishing a task, report only: (1) files changed, (2) build/test results, and (3) any hardware/pinout risks or decisions I need to confirm.
* **Hardware Sanity Check:** Never assume physical hardware is connected or powered. Flag any pin, voltage, or current conflict before changing `config.h` or `wiring.md`.

### Windows PowerShell 5.1 & Git / `gh` Rules
* **PowerShell-Safe Commands:** Use Windows PowerShell 5.1 syntax (`;` + `$LASTEXITCODE` checks, `@' ... '@`, `--body-file`). Never use Bash heredocs (`<< 'EOF'`), `&&`/`||`, or POSIX-only utilities. Avoid complex `gh api graphql` strings; prefer standard `gh issue`, `gh pr view`, and `gh pr create`.
* **Branching & Commits:** Use Conventional Commits on `feat/issue-<X>-<slug>` branches targeting `main`. Never force-push (`git push --force`) or push directly to `main`.
* **Mandatory Stop Gate:** Always STOP before running `git commit`, `git push`, `gh pr create`, or deleting tracked files. Show `git status` and a concise `git diff` summary and wait for my approval.