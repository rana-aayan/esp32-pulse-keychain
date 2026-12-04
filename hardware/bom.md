# Bill of Materials (BOM) — `esp32-pulse-keychain`

This document specifies every electronic, mechanical, and consumable component required to build **1 unit** or a **paired set of 2 units**.

---

## 1. Electronic & Mechanical BOM

| # | Component | Exact Specification / Dimensions | Qty (1 Unit) | Qty (2 Units) | Notes |
| :-: | :--- | :--- | :-: | :-: | :--- |
| 1 | **MCU Board** | **ESP32-C3 Super Mini** (`18.0 × 22.52 mm`, USB-C, onboard 3.3V LDO) | 1 | 2 | Flash via native USB-C (`ARDUINO_USB_CDC_ON_BOOT=1`) |
| 2 | **OLED Display** | **0.96" SSD1306 I2C OLED** (`128 × 64`, 4-pin, `27.3 × 27.8 mm`, addr `0x3C`) | 1 | 2 | `VCC` (3.3V), `GND`, `SCL` (`GPIO7`), `SDA` (`GPIO6`) |
| 3 | **LiPo Charger** | **TP4056 Type-C Module with DW01A Protection** (`17.0 × 28.0 mm`) | 1 | 2 | **Mandatory `R3` mod:** replace `1.2 kΩ` with `3.9 kΩ` or `4.7 kΩ` |
| 4 | **LiPo Battery** | **3.7V 400 mAh Protected Pouch (`602626`)** (`6.0 × 26.0 × 26.0 mm`) | 1 | 2 | Built-in protection PCB; fits beneath `>= 1.2 mm` isolation deck |
| 5 | **Haptic Motor** | **10 × 3 mm 3V Coin ERM Vibration Motor** (~`60–85 mA` stall/run) | 1 | 2 | Adhesive-backed; never drive directly from GPIO |
| 6 | **NPN Transistor** | **2N2222 / PN2222A** (`TO-92` or `SOT-23`) | 1 | 2 | Low-side motor switch |
| 7 | **Base Resistor** | **1 kΩ** (`1/4 W` axial or `0603`/`0805` SMD) | 1 | 2 | Limits `GPIO4` base drive current to `~2.6 mA` |
| 8 | **Flyback Diode** | **1N5819 Schottky Diode** (`40V 1A`, low `V_f`) | 1 | 2 | Reverse-biased across motor leads to clamp inductive kickback |
| 9 | **`R_PROG` Resistor** | **3.9 kΩ or 4.7 kΩ** (`0603` SMD or `1/4 W` axial) | 1 | 2 | Replaces stock `1.2 kΩ` `R3` on TP4056 |
| 10 | **Push Button** | **`6 × 6 mm` Tactile Momentary Switch** (4-pin, `5–7 mm` actuator) | 1 | 2 | Wired to `GPIO3` and `GND` |
| 11 | **Power Switch** | **`SS12D00G3` Mini SPDT Slide Switch** (`8.5 × 3.5 mm`, 3-pin) | 1 | 2 | Inline between `TP4056 OUT+` and `ESP32-C3 5V/VIN` |
| 12 | **Hookup Wire** | **`28–30 AWG` Stranded Silicone Wire** (red, black, 2 signal colors) | ~0.5 m | ~1.0 m | Flexible insulation resists routing fatigue inside `35 × 39 × 21.6 mm` shell |
| 13 | **Optional Battery Sense** | **2 × 100 kΩ 1% Resistors** | 2 (opt) | 4 (opt) | Voltage divider to `GPIO0` (`ADC1`) if battery telemetry is enabled |
| 14 | **Hardware / Enclosure** | 3D-printed shell (`PLA+` / `PETG`) + keyring split ring + Kapton tape | 1 set | 2 sets | Generated from `cad/keychain_enclosure.scad` |

---

## 2. Mandatory TP4056 `R3` Charge-Current Modification

Stock TP4056 Type-C modules ship with `R3` (`R_PROG` on pin 2 of the TP4056 IC) populated as **`1.2 kΩ`** (`122`), which sets a **`1000 mA` (`2.5C`)** constant-current charge rate. Charging a `400 mAh` `602626` LiPo at `1000 mA` causes excessive heating, accelerates capacity degradation, and risks swelling inside a sealed keychain shell.

The TP4056 datasheet defines the programmed constant-current charge rate as:

$$I_{BAT} = \frac{1200}{R_{PROG}}$$

where $I_{BAT}$ is in amperes (A) and $R_{PROG}$ is in ohms ($\Omega$)—equivalently, $I_{BAT}\text{ (mA)} = \frac{1200}{R_{PROG}\text{ (k}\Omega\text{)}} \times 1000$:

| `R3` (`R_PROG`) Value | Calculated $I_{BAT}$ | C-Rate on `400 mAh` Cell | Verdict |
| :--- | :--- | :--- | :--- |
| `1.2 kΩ` (stock `122`) | $\frac{1200}{1200} = 1.000\text{ A}$ (`1000 mA`) | `2.50C` | **UNSAFE — Do NOT use** |
| **`3.9 kΩ`** (`392`) | $\frac{1200}{3900} \approx 0.308\text{ A}$ (**`~307 mA`**) | **`0.77C`** | **Approved (fast safe charge)** |
| **`4.7 kΩ`** (`472`) | $\frac{1200}{4700} \approx 0.255\text{ A}$ (**`~255 mA`**) | **`0.64C`** | **Approved (coolest, longest cell life)** |

### Bench Procedure
1. Locate `R3` adjacent to TP4056 pin 2 (`PROG`)—marked `122` (`1.2 kΩ`).
2. Desolder `1.2 kΩ` with hot air or a fine chisel tip and clean the pads.
3. Solder a **`3.9 kΩ`** or **`4.7 kΩ`** resistor across the `R3` pads (a `1/4 W` axial resistor with trimmed leads works if `0603` SMD stock is unavailable).
4. Verify with a USB-C inline current meter and a partially discharged (`~3.7–3.8 V`) cell that steady CC charge current measures between **`250 mA` and `310 mA`** before installing into the enclosure.
