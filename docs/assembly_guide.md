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
1. **OLED dead + intermittent `boot:0x0 (USB_BOOT)`:** `OLED SDA` was accidentally soldered to strapping pin **`GPIO8`** (near `GPIO9` `BOOT`). Moving `SDA` to **`GPIO6`** (with `SCL` on **`GPIO7`**, leaving `GPIO2/8/9` empty) immediately fixed both `USB_BOOT` and OLED boot-up on battery (`0x3C @ 400 kHz`).
2. **Smoked `1N5819` flyback diode + dead `2N2222A`:** During initial motor testing (and a live continuity probe), the `1N5819` smoked and the `2N2222A` failed partially shorted (`C–E = 14 Ω`; combined with `~26 Ω` motor coil = `40 Ω` across `3V3–GND`). Replaced the diode with a fresh `1N5819` (silver stripe strictly on `+3.3 V`) and replaced the `2N2222A` with a drop-in **`MPS 2222`** (`E–B–C`). Both `5 s` continuous buzz and `120 ms` button tap passed cleanly without `3V3` brownout.
3. **Broken coin motor `+` wire:** Snapped during post-test bench handling; needs quick re-soldering to `3V3` / `1N5819` cathode before final assembly.
4. **v1.0 enclosure fit & wire-routing friction → v1.1 Drop-In Redesign (PR #27):** Physical dry-fit revealed that closed wire holes forced desoldering, tight wire space bowed `battery_divider`, and the TP4056/slide switch needed heavier rear backstops. Redesigned `cad/keychain_enclosure.scad` to v1.1 (`40.0 × 50.0 × 25.5 mm`, 4 parts, dual-case print plate, zero-desolder open U-notches, no printed `button_cap`, parameterized `MSK-12C02`-class slide switch).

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

## 3. v1.1 4-Part Zero-Desolder Drop-In Enclosure Assembly (`40.0 × 50.0 × 25.5 mm`)

Reference: [`cad/keychain_enclosure.scad`](../cad/keychain_enclosure.scad) (PR #27 — dual-case `166.0 × 122.0 mm` support-free print plate; designed so an **already-soldered harness drops straight in with zero resoldering**):

1. **`front_body` + OLED:** Remove protective film, orient 4-pin pads toward the **top (keyring loop side)**, seat face-down in the `27.8 × 28.2 mm` pocket (active glass centered at `Y = 24.9 mm`), and hold edges lightly with thin Kapton / double-sided tape (no pressure on flex ribbon).
2. **`mid_tray` drop-in population (`1.4 mm` rigid base):**
   - **OLED harness (zero desoldering):** Slide the already-soldered 4-wire OLED ribbon sideways into the **open top-edge U-notch** (`10.3 mm` wide, `X_local = 11.5..21.8 mm`).
   - **TP4056 (Tier 1):** Kapton-tape **both** top and bottom (especially around the flat bottom-left `4.7 kΩ` `R3` resistor); drop straight down into the `17.8 × 28.3 mm` bay (`2.0 mm` rails + `45°` `R3` inner relief), USB-C facing bottom and rear flush against the **`3.0 mm` solid rear backstop**. Route `B+`/`B-` and `OUT+`/`OUT-` cleanly through the dual `3.4 mm` open-top rear wire gates.
   - **Coin motor (top-right ring, `10.4 mm` ID, `3.2 mm` tall):** Press flat into ring; exit wires straight down through the `5.0 mm` bottom notch.
   - **Kapton-wrapped clusters (`MPS 2222` motor driver + `2 × 100 kΩ` battery divider):** Tuck flat into the generous **`11.5 × 14.2 × 11.7 mm` top-left bay** and open right-side gutter.
   - **`6 × 6 mm` tactile switch (direct-fit stem — no printed plunger):** Drop into the mid-right easy-fit 3-sided cradle (`6.8 × 5.7 mm`, backed by **`2.5 mm` solid rear backstop**), exiting diagonal soldered wires through the `2.6 mm` open corner notches.
   - **Miniature slide switch (`MSK-12C02` class, parameterized):** Drop into the lower-right easy-fit cradle (`7.6 × 3.5 mm`, backed by **`2.5 mm` solid rear backstop**), routing pins via the `1.6 mm` corner notches & `0.6 mm` floor groove.
   - **ESP32-C3 Super Mini (Tier 2 shelf at `6.2 mm` above tray floor):** Kapton-tape underside; set flat on the elevated left/right rails and `1.8 × 11.0 mm` rear backstop shelf (`18.4 mm` lip cradle, `1.7 mm` headroom under `battery_divider`).
3. **Drop `mid_tray` into `front_body`:** Route `B+`/`B-` leads up through the top-left bay. Angle USB-C edge in first, align the direct-fit button stem through the `3.8 mm` right-wall bore and the miniature slide-switch actuator through the `45°` thinned thumb scallop (`1.1 mm` wall). Verify crisp clicks and solid USB-C cable insertion against the `3.0 mm` backstop.
4. **`battery_divider` (`1.2 mm` plate, zero desoldering):** Slide the already-soldered LiPo `B+`/`B-` leads sideways into the **`6.0 × 7.0 mm` open top-left corner U-notch** and seat the plate flush above the electronics bay. Confirm zero sharp pins poke above it.
5. **`back_cover` + `502535` LiPo (`26.8 × 38.5 × 5.6 mm` pocket):** Use **thin double-sided tape** (not thick foam), orient PCM/wire end toward the top-left corner U-notch, avoid creases/pinched wires, and click the easy-snap lid (`lip_tol = 0.25 mm`) shut with **zero forcing or bulging**.
