# AGENTS.md — esp32-pulse-keychain

## 1. Project Overview
`esp32-pulse-keychain` is a paired, pocket-sized, rechargeable IoT haptic keychain built around the **ESP32-C3 Super Mini**. Pressing the button on Unit A sends an encrypted cloud MQTT ping so Unit B wakes its `0.96"` OLED with a custom animation and plays a haptic vibration pattern—and vice versa—from anywhere with Wi-Fi.

## 2. Single Source of Truth — Hardware & Pinout
Never alter pin assignments or hardware assumptions without updating `hardware/wiring.md` and `firmware/include/config.h`.

### Target BOM (Per Unit)
* **MCU:** ESP32-C3 Super Mini (`18.0 × 22.52 mm`)
* **Display:** 0.96" SSD1306 I2C OLED (`128×64`, 4-pin, `27.3 × 27.8 mm`, I2C addr `0x3C`)
* **Charger:** Type-C TP4056 module (`17 × 28 mm`) — **MUST swap `R3` (`R_PROG`) from `1.2 kΩ` to `3.9 kΩ` or `4.7 kΩ`** to cap charge current at `~250–300 mA` (`~0.64C–0.77C` for a `400 mAh` cell)
* **Battery:** `3.7 V 400 mAh` protected LiPo pouch (`602626`, `6 × 26 × 26 mm`)
* **Haptics:** `10 × 3 mm` 3V coin ERM vibration motor driven via `2N2222` NPN transistor + `1 kΩ` base resistor + `1N5819` flyback diode
* **Controls:** `6 × 6 mm` tactile push button + `SS12D00G3` mini SPDT power slide switch

### Locked ESP32-C3 Super Mini Pinout
> **Critical ESP32-C3 Hardware Rules:**
> 1. Only **GPIO0–GPIO5** support deep-sleep wakeup (`esp_deep_sleep_enable_gpio_wakeup`). Keep the wake button on `GPIO3`.
> 2. Avoid strapping pins (**GPIO2, GPIO8, GPIO9**) for active peripherals to prevent boot-mode lockups.
> 3. Never drive the vibration motor directly from a GPIO pin—always switch low-side through the `2N2222` NPN + `1N5819` flyback diode.

| Function | ESP32-C3 Pin | Notes |
| :--- | :--- | :--- |
| **Push Button (Wake / Ping)** | `GPIO3` | RTC-capable; wired to `GND` with `INPUT_PULLUP` (active LOW) |
| **Vibration Motor (PWM)** | `GPIO4` | Drives `2N2222` base via `1 kΩ` resistor (LEDC PWM) |
| **OLED I2C SDA** | `GPIO6` | Non-strapping I2C data line |
| **OLED I2C SCL** | `GPIO7` | Non-strapping I2C clock line |
| **Optional Battery Sense** | `GPIO0` | ADC1 channel (reserved for optional `2 × 100 kΩ` voltage divider) |

## 3. Repository Structure
```text
esp32-pulse-keychain/
├── AGENTS.md
├── README.md
├── .gitignore
├── cad/
│   ├── keychain_enclosure.scad     # Parametric OpenSCAD shell (35×39×21.6 mm)
│   └── exports/                    # Exported STL / 3MF print plates
├── hardware/
│   ├── bom.md                      # Exact part list, specs, and TP4056 R3 math
│   ├── wiring.md                   # Pinout, motor driver schematic, power path
│   └── kicad/                      # Reserved for optional v2 custom PCB
├── firmware/
│   ├── platformio.ini              # Must include native USB CDC build flags
│   ├── include/
│   │   ├── config.h                # Pinout, sleep intervals, topic names
│   │   ├── protocol.h              # MQTT JSON payload schema & event enum
│   │   └── secrets.example.h       # Template ONLY (real secrets.h is gitignored)
│   └── src/
│       ├── main.cpp                # State machine entry point only
│       ├── display_ui.h / .cpp     # SSD1306 rendering & eye/alert animations
│       ├── haptics.h / .cpp        # Non-blocking PWM vibration patterns
│       ├── net_mqtt.h / .cpp       # Wi-Fi provisioning + TLS MQTT pub/sub
│       └── power_mgr.h / .cpp      # Deep sleep, RTC wake, power modes
└── docs/
    ├── power_budget.md             # Measured current draw & runtime estimates
    └── assembly_guide.md           # Enclosure prep & soldering sequence
```

## 4. PlatformIO & Firmware Rules
* **Target Board & USB CDC:** Use `board = esp32-c3-devkitm-1` under `platform = espressif32` with `framework = arduino`. Always include `-D ARDUINO_USB_MODE=1` and `-D ARDUINO_USB_CDC_ON_BOOT=1` so `Serial` routes over the ESP32-C3 native USB-C port.
* **Dual Unit Targets:** Maintain `[env:unit_a]` (`-D UNIT_ID=\"unit_a\" -D PEER_ID=\"unit_b\"`) and `[env:unit_b]` (`-D UNIT_ID=\"unit_b\" -D PEER_ID=\"unit_a\"`) inheriting shared settings from `[env]`.
* **Non-Blocking Architecture:** All OLED animations, haptic PWM patterns, button debouncing/gestures, and MQTT loops must use non-blocking `millis()` state machines—never block the main loop with long `delay()` calls.
* **Secrets Hygiene:** Never commit credentials. Keep `firmware/include/secrets.h` gitignored and update `firmware/include/secrets.example.h` whenever new credential macros are introduced.

## 5. OpenSCAD & Mechanical Rules
* **Clearance Tolerance:** Parameterize fit clearances with `tol = 0.22` (mm) so FDM prints assemble cleanly without post-print sanding.
* **Support-Free Printing:** Design a `print_plate` render mode that lays all shell parts flat so both units print completely support-free.
* **Battery Protection:** Maintain a solid `>= 1.2 mm` LiPo isolation deck separating the `602626` pouch cell from soldered pins and PCB leads above it.
* **Charger Retention:** Include a rigid rear backstop behind the TP4056 USB-C connector to absorb cable insertion forces.

## 6. Windows PowerShell & `gh` CLI Workflow Rules
* **PowerShell-Safe Commands:** All local automation runs in Windows PowerShell 5.1. Do not use Bash heredocs (`<< 'EOF'`), POSIX-only utilities, or `&&`/`||` chaining; use PowerShell-native syntax (`;` with `$LASTEXITCODE` checks, `@' ... '@`, or `--body-file`).
* **Commit Convention:** Follow [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `docs:`, `chore:`, `cad:`, `hw:`).
* **Branching & PRs:** Work on issue-scoped branches named `feat/issue-<X>-<short-slug>` (or `fix/issue-<X>-...`) and target `main`.
* **Protected History:** Never force-push (`git push --force`) or rewrite history on `main`.
