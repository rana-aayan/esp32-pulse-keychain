# Assembly Guide & Unit A Bench Log — `esp32-pulse-keychain`

> **Last Updated:** 2026-12-21  
> **Single Source of Truth:** Pinout & power path match [`AGENTS.md`](../AGENTS.md), [`hardware/wiring.md`](../hardware/wiring.md), and [`firmware/include/config.h`](../firmware/include/config.h).

---

## 1. Unit A Current Build Status Snapshot (Resume Here Next Session)

| Item | Status | Notes |
| :--- | :--- | :--- |
| **TP4056 `R3` mod** | **DONE** | Swapped `1.2 kΩ` → `4.7 kΩ` through-hole (`~255 mA`, `~0.5C`); bench-verified |
| **LiPo → TP4056 (`B+`/`B-`)** | **DONE** | `PowerMaster PM-6510` `502535` `3.7 V 500 mAh` |
| **Power path (`OUT+/OUT-`, `SS12D00G3`)** | **DONE** | Verified running OLED on battery |
| **ESP32-C3 Super Mini** | **PASS** | `COM11`, `MAC: 44:bd:8d:46:5e:a0`, `boot:0xd (SPI_FAST_FLASH_BOOT)`, `NVS=OK`, `180 KB` free heap |
| **BLE (`PulseKey-A`)** | **PASS** | `ADVERTISING` cleanly via NimBLE |
| **0.96" SSD1306 OLED (`0x3C`)** | **PASS** | `READY @ 400 kHz` on **`GPIO6` (SDA) / `GPIO7` (SCL)** (fixed after moving `SDA` off strapping pin `GPIO8`) |
| **Motor driver (`GPIO4` → `1 kΩ` → `MPS 2222` → `1N5819` → coin motor)** | **RE-SOLDER POWER LEAD** | Driver verified earlier (`5 s` buzz + `120 ms` button tap passed cleanly); motor power wire broke during bench handling and needs re-soldering before sealing the shell |
| **Tactile button (`GPIO3` → `GND`)** | **PASS** | Verified with full v1.0 firmware (page carousel, 2 s Dino hold, Dino jump) |
| **`GPIO0` Battery Voltage Divider (`2 × 100 kΩ`)** | **PASS** | Wired (`5V/VIN` → `100 kΩ` → `GPIO0` → `100 kΩ` → `GND`) and verified on Unit A with full v1.0 firmware |
| **v1.0 Full Firmware (`unit_a`)** | **FLASHED & VERIFIED** | 3-page UI (Eyes + Status Clock/Battery/BLE + 30 FPS Dino Runner + NVS `HI`), `haptics`, `ble_link`, `power_mgr` (`GPIO3` deep sleep & low-battery lethargic eyes); `unit_a` & `unit_b` both compile cleanly (`RAM 7.8%`, `Flash 52.7%`) |
| **Enclosure closure** | **READY AFTER MOTOR WIRE FIX** | Re-solder broken motor power wire, confirm buzz on button press/Dino jump, then close 5-part shell |

### Local Build & Test Environment
- **PlatformIO CLI:** `C:\Users\hp\.platformio\penv\Scripts\pio.exe` (not in system `PATH`)
- **Serial Port:** `COM11` @ `115200` (open with `DTR=false, RTS=false` to avoid dropping ESP32-C3 into `USB_BOOT`)
- **Current Flashed Firmware:** Full commercial v1.0 firmware (`unit_a`) across [`firmware/src/display_ui.cpp`](../firmware/src/display_ui.cpp), [`firmware/src/game_dino.cpp`](../firmware/src/game_dino.cpp), [`firmware/src/haptics.cpp`](../firmware/src/haptics.cpp), [`firmware/src/ble_link.cpp`](../firmware/src/ble_link.cpp), [`firmware/src/power_mgr.cpp`](../firmware/src/power_mgr.cpp), and [`firmware/src/main.cpp`](../firmware/src/main.cpp).
  - Serial CLI: `r` (status), `T HH:MM[:SS]` / `E <epoch>` (clock sync), `p1..p4` (simulate BLE ping), `b <0..100|off>` (simulate battery `%`), `g` (Dino), `m`/`v` (motor test), `0..9` (moods), `z` (deep sleep).

### Issues Found & Resolved During Unit A Bench Bring-Up
1. **OLED dead + intermittent `boot:0x0 (USB_BOOT)`:** `OLED SDA` was accidentally soldered to strapping pin **`GPIO8`** (near `GPIO9` `BOOT`). Moving `SDA` to **`GPIO6`** (with `SCL` on **`GPIO7`**) immediately fixed both `USB_BOOT` and OLED boot-up on battery (`0x3C @ 400 kHz`).
2. **Smoked `1N5819` flyback diode + dead `2N2222A`:** During initial motor testing, the `1N5819` smoked and the `2N2222A` failed partially shorted (`C–E = 14 Ω`; combined with `~26 Ω` motor coil = `40 Ω` across `3V3–GND`). Replaced the diode with a fresh `1N5819` (silver stripe → `+3.3 V`) and replaced the `2N2222A` with a drop-in **`MPS 2222`** (`E–B–C`). Both `5 s` buzz and `120 ms` button tap now pass cleanly.

### Immediate Next Steps
1. **Re-solder the broken coin motor `+` power wire** (`ESP32-C3 3V3` → `Motor (+)` + `1N5819` silver stripe) and confirm crisp haptic feedback on page clicks, 2 s Dino launch, and Dino jumps.
2. **Sync local wall clock** via USB Serial (`T HH:MM:SS`, switch `SS12D00G3` OFF) or future BLE companion app.
3. **Final enclosure assembly** (Section 3 below), then start **M4 (Companion Mobile App & Cloud Relay)**.

---

## 2. Locked Soldering Sequence & Critical Checks

> **Safety Rules:**
> - Cover TP4056 `B+`/`B-` and LiPo tabs with Kapton tape before soldering peripherals.
> - **Always slide `SS12D00G3` OFF** before plugging USB-C into the ESP32-C3 (prevents USB `5 V` back-feeding the LiPo). Charge only via the TP4056 USB-C port.
> - **Never** use multimeter continuity/beep mode while powered. Use `Ω` mode while unplugged.
> - **Never** install pin headers on OLED or ESP32-C3 (only `~4 mm` clearance above the Tier 2 shelf).

1. **Power path (`28 AWG`):** `TP4056 OUT+` → `SS12D00G3` outer pin; `SS12D00G3` middle (common) → `ESP32-C3 5V/VIN`; `TP4056 OUT-` → `ESP32-C3 GND`.
2. **Motor driver (inline / Kapton-wrapped):**
   - `ESP32-C3 3V3` → `Motor (+)` + `1N5819` **silver stripe (cathode)**
   - `2N2222A` / `MPS 2222` (**flat face toward you, legs down: `E – B – C`**):
     - **Left (`E`)** → `GND`
     - **Middle (`B`)** → `1 kΩ` → `ESP32-C3 GPIO4`
     - **Right (`C`)** → `Motor (-)` + `1N5819` **unmarked end (anode)**
   - Unplugged `Ω` sanity check before power-on: `3V3 ↔ GND` = high `kΩ` / `OL` (NOT `~40 Ω`), `C ↔ GND` = `OL` (NOT `~14 Ω`).
3. **Tactile button (`30 AWG`):** `6 × 6 mm` switch between **`GPIO3`** and **`GND`** (verify with continuity only while pressed; clip 2 unused legs).
4. **OLED (`30 AWG`, ~`45 mm`, ribbon-flat):** Read the PCB silkscreen (pin order varies!). Route all 4 wires through the `mid_tray` slot (`9.6 × 2.5 mm`) before soldering both ends: `VCC → 3V3`, `GND → GND`, `SDA → GPIO6`, `SCL → GPIO7`. Leave **`GPIO2`, `GPIO8`, `GPIO9`** unconnected.
5. **Battery sense voltage divider (3-point, downstream of `SS12D00G3`):**
   - `R1 (100 kΩ)`: `ESP32-C3 5V/VIN` → **`GPIO0`**
   - `R2 (100 kΩ)`: **`GPIO0`** → **`GND`**
   - *(Optional: `100 nF` ceramic cap across `GPIO0 ↔ GND`)*
   - Unplugged `Ω` check: `5V ↔ GND` ≈ `200 kΩ`, each leg to `GPIO0` ≈ `100 kΩ`. On battery, `GPIO0` reads half of cell voltage (`4.0 V` → `~2.0 V`).

---

## 3. 5-Part Enclosure Assembly (`36.0 × 45.0 × 22.0 mm`)

Reference: [`cad/keychain_enclosure.scad`](../cad/keychain_enclosure.scad) (front-to-back sandwich order):

1. **`front_body` + OLED:** Remove protective film, orient 4-pin pads toward the **top (keyring loop side)**, seat face-down in the `27.8 × 28.2 mm` pocket, secure edges with thin Kapton / double-sided tape (no pressure on flex ribbon).
2. **`button_cap`:** Insert from the **inside** into the middle right-wall hole (`Y = 22.5 mm`); tape lightly from outside while fitting `mid_tray`.
3. **`mid_tray` population:**
   - Pass the 4 OLED wires up through the `9.6 × 2.5 mm` slot (`Y_local = 29.1..31.6 mm`).
   - **TP4056 (Tier 1):** Kapton-tape **both** top and bottom (especially around `R3` leads); slide between left rails with USB-C facing bottom and rear pressed against the backstop wall (`Y_local = 28.0 mm`). Secure side edges with small dots of removable glue (hot glue / B-7000).
   - **Coin motor (top-right ring, `10.3 mm` ID):** Press flat into ring; exit wires straight down through the notch.
   - **Motor driver + `GPIO0` divider:** Wrap both in Kapton tape and tuck flat in the open right-side channel below the motor ring (`X_local ≈ 20..26 mm`).
   - **`6 × 6 mm` tactile switch:** Seat in mid-right U-bracket (`Y_local = 20.25 mm`), plunger pointing right; glue rear body only.
   - **`SS12D00G3` slide switch:** Seat in lower-right pocket (`Y_local = 8.75 mm`), slider pointing right; glue rear housing only.
   - **ESP32-C3 (Tier 2 shelf):** Kapton-tape underside; lay flat on top of TP4056 rails against right lip and rear backstop. Keep solder joints ultra-flat and tuck excess wire flat along outer channels (never on top of the chip).
4. **Drop `mid_tray` into `front_body`:** Route `B+`/`B-` wires out the top-left corner. Angle USB-C edge in first, align slide switch & button cap, verify smooth clicks and solid USB-C cable insertion against the backstop.
5. **`battery_divider` (`1.2 mm` plate):** Feed `B+`/`B-` through the `5.0 × 3.2 mm` stadium slot at the **top-left (keyring side)** and press plate flush above the electronics bay. Confirm zero sharp pins poke above it.
6. **`back_cover` + `502535` LiPo:** Use **thin double-sided tape** (not thick foam — only `0.6 mm` spare above the `5.0 mm` cell in `5.6 mm` cavity). Orient PCM/wire end toward the top-left slot, avoid creases/pinched wires, and snap shut around the top/bottom detents with **zero forcing or bulging**.
