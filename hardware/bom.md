# Bill of Materials (BOM) — `esp32-pulse-keychain`

Exact component list for building **1 keychain unit** or a **paired set of 2 units**.

---

## 1. Electronic & Mechanical BOM

| # | Component | Exact Specification / Physical Dimensions | Qty (1 Unit) | Qty (2 Units) | Notes |
| :-: | :--- | :--- | :-: | :-: | :--- |
| 1 | **MCU Board** | **ESP32-C3 Super Mini** (`18.0 × 22.52 mm`, BLE 5.0, onboard 3.3V LDO) | 1 | 2 | Native USB-C CDC (`ARDUINO_USB_CDC_ON_BOOT=1`) |
| 2 | **OLED Display** | **0.96" SSD1306 I2C OLED** (`128 × 64`, 4-pin, `27.3 × 27.8 mm`, addr `0x3C`) | 1 | 2 | `VCC` (3.3V), `GND`, `SCL` (`GPIO7`), `SDA` (`GPIO6`) |
| 3 | **LiPo Charger** | **TP4056 Type-C Module with DW01A Protection** (`17.0 × 28.0 mm`) | 1 | 2 | **Mandatory `R3` mod:** swap `1.2 kΩ` -> `3.9 kΩ` or `4.7 kΩ` |
| 4 | **LiPo Battery** | **3.7V 400 mAh Protected Pouch (`502535`)** (`5.0 × 25.0 × 35.0 mm`) | 1 | 2 | Fits beneath `>= 1.2 mm` printed isolation deck |
| 5 | **Haptic Motor** | **10 × 3 mm 3V Coin ERM Vibration Motor** (`~60–85 mA`) | 1 | 2 | Switched low-side; never connect directly to GPIO |
| 6 | **NPN Transistor** | **2N2222 / PN2222A** (`TO-92` or `SOT-23`) | 1 | 2 | Low-side motor switch |
| 7 | **Base Resistor** | **1 kΩ** (`1/4 W` axial or `0603`/`0805` SMD) | 1 | 2 | Limits `GPIO4` base drive to `~2.6 mA` |
| 8 | **Flyback Diode** | **1N5819 Schottky Diode** (`40V 1A`) | 1 | 2 | Reverse-biased across motor leads |
| 9 | **`R_PROG` Resistor** | **3.9 kΩ or 4.7 kΩ** (`0603` SMD or `1/4 W` axial) | 1 | 2 | Replaces stock `1.2 kΩ` `R3` on TP4056 |
| 10 | **Push Button** | **`6 × 6 mm` Tactile Momentary Switch** (4-pin) | 1 | 2 | Wired to `GPIO3` and `GND` |
| 11 | **Power Switch** | **`SS12D00G3` Mini SPDT Slide Switch** (`8.5 × 3.5 mm`) | 1 | 2 | Inline between `TP4056 OUT+` and `ESP32-C3 5V/VIN` |
| 12 | **Hookup Wire** | **`28–30 AWG` Stranded Silicone Wire** | ~0.5 m | ~1.0 m | Flexible routing inside `36.0 × 45.0 × 22.0 mm` shell |
| 13 | **Optional Battery Sense** | **2 × 100 kΩ 1% Resistors** | 2 (opt) | 4 (opt) | Voltage divider to `GPIO0` (`ADC1`) for battery % telemetry |
| 14 | **Enclosure & Hardware** | 3D-printed shell (`PLA+`/`PETG`), keyring split ring, Kapton tape | 1 set | 2 sets | Exported from `cad/keychain_enclosure.scad` |

---

## 2. Mandatory TP4056 `R3` Charge-Current Math

Stock TP4056 modules ship with `R3` (`R_PROG`) populated as **`1.2 kΩ`** (`122`), setting a **`1000 mA` (`2.5C`)** charge current—unsafe for a `400 mAh` `502535` LiPo pouch.

Per the TP4056 datasheet, constant-current charge current is set by:

$$I_{BAT} = \frac{1200}{R_{PROG}}$$

where $I_{BAT}$ is in amperes (A) and $R_{PROG}$ is in ohms ($\Omega$):

| `R3` (`R_PROG`) Resistor | Calculated $I_{BAT}$ | C-Rate on `400 mAh` Cell | Status |
| :--- | :--- | :--- | :--- |
| `1.2 kΩ` (stock `122`) | `1200 / 1200 = 1.000 A` (`1000 mA`) | `2.50C` | **UNSAFE — Replace immediately** |
| **`3.9 kΩ`** (`392`) | `1200 / 3900 ≈ 0.308 A` (**`~307 mA`**) | **`0.77C`** | **Approved** |
| **`4.7 kΩ`** (`472`) | `1200 / 4700 ≈ 0.255 A` (**`~255 mA`**) | **`0.64C`** | **Approved (coolest, longest cell life)** |

### Bench Verification
1. Desolder stock `1.2 kΩ` (`122`) `R3` adjacent to TP4056 pin 2 (`PROG`).
2. Solder `3.9 kΩ` or `4.7 kΩ` across the `R3` pads.
3. Verify `250–310 mA` steady CC current using an inline USB-C power meter on a `~3.7–3.8 V` cell before final assembly.
