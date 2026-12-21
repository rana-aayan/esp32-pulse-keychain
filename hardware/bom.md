# Bill of Materials (BOM) — `esp32-pulse-keychain`

Exact component list for building **1 keychain unit** or a **paired set of 2 units**.

---

## 1. Electronic & Mechanical BOM

| # | Component | Exact Specification / Physical Dimensions | Qty (1 Unit) | Qty (2 Units) | Notes |
| :-: | :--- | :--- | :-: | :-: | :--- |
| 1 | **MCU Board** | **ESP32-C3 Super Mini** (`18.0 × 22.52 mm`, BLE 5.0, onboard 3.3V LDO) | 1 | 2 | Native USB-C CDC (`ARDUINO_USB_CDC_ON_BOOT=1`) |
| 2 | **OLED Display** | **0.96" SSD1306 I2C OLED** (`128 × 64`, 4-pin, `27.3 × 27.8 mm`, addr `0x3C`) | 1 | 2 | `VCC` (3.3V), `GND`, `SCL` (`GPIO7`), `SDA` (`GPIO6`) |
| 3 | **LiPo Charger** | **TP4056 Type-C Module with DW01A Protection** (`17.0 × 28.0 mm`) | 1 | 2 | **Mandatory `R3` mod:** swapped `1.2 kΩ` -> `4.7 kΩ` through-hole (`~255 mA`, `~0.5C`) |
| 4 | **LiPo Battery** | **`PowerMaster PM-6510` 3.7V 500 mAh Protected LiPo (`502535`)** (`5.0 × 25.0 × 35.0 mm`) | 1 | 2 | Physically test-fitted in printed `back_cover` beneath `>= 1.2 mm` `battery_divider` deck |
| 5 | **Haptic Motor** | **10 × 3 mm 3V Coin ERM Vibration Motor** (`~60–85 mA`) | 1 | 2 | Switched low-side; never connect directly to GPIO |
| 6 | **NPN Transistor** | **2N2222 / PN2222A / MPS 2222** (`TO-92` or `SOT-23`) | 1 | 2 | Low-side motor switch (`MPS 2222` `E–B–C` verified on Unit A) |
| 7 | **Base Resistor** | **1 kΩ** (`1/4 W` axial or `0603`/`0805` SMD) | 1 | 2 | Limits `GPIO4` base drive to `~2.6 mA` |
| 8 | **Flyback Diode** | **1N5819 Schottky Diode** (`40V 1A`) | 1 | 2 | Reverse-biased across motor leads |
| 9 | **`R_PROG` Resistor** | **4.7 kΩ** (`1/4 W` through-hole axial — installed) or `3.9 kΩ` (`0603` SMD / axial) | 1 | 2 | Replaces stock `1.2 kΩ` `R3` on TP4056 (caps CC current at `~255 mA`) |
| 10 | **Push Button** | **`6 × 6 mm` Tactile Momentary Switch** (4-pin, direct-fit stem) | 1 | 2 | Wired to `GPIO3` and `GND`; stem passes directly through `3.8 mm` wall bore (no printed plunger needed) |
| 11 | **Power Switch** | **`MSK-12C02`-Class Miniature SPDT Slide Switch** (`7.0 × 3.0 × 3.6 mm`) | 1 | 2 | Inline between `TP4056 OUT+` and `ESP32-C3 5V/VIN`; parameterized in `keychain_enclosure.scad` (replaces larger `SS12D00G3` in v1.1 shell) |
| 12 | **Hookup Wire** | **`24–30 AWG` Stranded Silicone Wire** | ~0.5 m | ~1.0 m | Flexible routing inside `40.0 × 50.0 × 25.5 mm` v1.1 shell |
| 13 | **Battery Sense** | **2 × 100 kΩ 1% Resistors** *(optional `100 nF` cap)* | 2 | 4 | **Installed on Unit A:** 3-point divider (`switched 5V/VIN -> 100 kΩ -> GPIO0 -> 100 kΩ -> GND`) |
| 14 | **Enclosure & Hardware** | 3D-printed `40.0 × 50.0 × 25.5 mm` v1.1 4-part drop-in shell (`PLA+`/`PETG`), keyring split ring, Kapton tape | 1 set | 2 sets | `front_body`, `mid_tray`, `back_cover`, `battery_divider` (`cad/keychain_enclosure.scad`, dual-case `166 × 122 mm` plate) |

---

## 2. Mandatory TP4056 `R3` Charge-Current Math

Stock TP4056 modules ship with `R3` (`R_PROG`) populated as **`1.2 kΩ`** (`122`), setting a **`1000 mA` (`2.0C`)** charge current—unsafe for a `500 mAh` `502535` LiPo pouch (`PowerMaster PM-6510`).

Per the TP4056 datasheet, constant-current charge current is set by:

$$I_{BAT} = \frac{1200}{R_{PROG}}$$

where $I_{BAT}$ is in amperes (A) and $R_{PROG}$ is in ohms ($\Omega$):

| `R3` (`R_PROG`) Resistor | Calculated $I_{BAT}$ | C-Rate on `500 mAh` Cell | Status |
| :--- | :--- | :--- | :--- |
| `1.2 kΩ` (stock `122`) | `1200 / 1200 = 1.000 A` (`1000 mA`) | `2.00C` | **UNSAFE — Replace immediately** |
| **`3.9 kΩ`** (`392`) | `1200 / 3900 ≈ 0.308 A` (**`~307 mA`**) | **`0.61C`** | **Approved** |
| **`4.7 kΩ`** (through-hole / `472`) | `1200 / 4700 ≈ 0.255 A` (**`~255 mA`**) | **`0.51C` (`~0.5C`)** | **Installed & Bench-Verified (coolest, longest cell life)** |

### Bench Verification (Unit A Verified)
1. Desolder stock `1.2 kΩ` (`122`) `R3` adjacent to TP4056 `U1` pin 2 (`PROG`).
2. Solder a **`4.7 kΩ`** through-hole resistor across the `R3` pads and verify cold resistance (`U1` Pin 2 `PROG` to USB-C `GND` = `4.7 kΩ`).
3. Verify no-load `B+`/`B-` voltage (`~4.1 V`) before connecting the `PowerMaster PM-6510` `502535` `500 mAh` cell.
4. Under live charging (Unit A at `4.1 V` battery voltage in CV taper phase): `V_PROG` (Pin 2 to `GND`) measured **`0.6 V`** (`~130–155 mA`), `U1` stayed mildly warm (normal linear dissipation), and the `502535` LiPo remained cold.
