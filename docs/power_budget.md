# Power Budget & Battery Runtime — `esp32-pulse-keychain`

Target Cell: **3.7V `400 mAh` (`1.48 Wh`) `502535` LiPo (`5.0 × 25.0 × 35.0 mm`)**
Effective Usable Capacity: `~340 mAh` (`85%` derating before `~3.4–3.5 V` LDO/cutoff floor)

> **Status:** Initial figures are engineering estimates (`[EST]`). Replace with bench-measured values (`[MEAS]`) during **M5 (Issue #14)** using an INA219 / Nordic PPK2 / bench multimeter.

---

## 1. Operating Mode Comparison (`400 mAh` Cell, `340 mAh` Usable)

| Operating Mode | Hardware State | Current Draw `[EST]` | Current Draw `[MEAS]` | Projected Runtime `[EST]` | Projected Runtime `[MEAS]` |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1. BLE Advertising** | NimBLE advertising (waiting for phone auto-connect), OLED idle/off | `~14–22 mA` | `_TBD_ mA` | **`~15–24 hours`** | `_TBD_` |
| **2. BLE Connected Idle (OLED off)** | Connected to companion phone with tuned BLE connection interval (`100–200 ms`) & slave latency; OLED off (`0xAE`) | `~8–15 mA` (modem/light sleep tuned) | `_TBD_ mA` | **`~22–42 hours`** | `_TBD_` |
| **3. Active Ping (OLED on + Coin Motor)** | BLE TX/RX notify/write + SSD1306 eye/heart animation (`12–18 mA`) + `10 × 3 mm` ERM motor (`55–85 mA` PWM) | `~85–125 mA` (burst) | `_TBD_ mA` | **`~2.7–4.0 hours`** *(continuous; negligible per `1–2 s` ping)* | `_TBD_` |
| **4. Deep Sleep (manual / timeout sleep)** | ESP32-C3 deep sleep with `GPIO3` RTC wakeup (`esp_deep_sleep_enable_gpio_wakeup`), OLED `DISPLAYOFF`, BLE off | `~50–180 µA` *(board LDO dependent)* | `_TBD_ µA` | **`~78–280 days`** *(shelf/standby)* | `_TBD_` |

---

## 2. Daily Mixed-Use Projection (Pocket Keychain Scenario)

Assuming **14 hours/day** BLE Connected Idle (OLED off, tuned BLE connection interval), **10 minutes/day** BLE Advertising/reconnect, **30 pings/day** (`~2 s` each of OLED + coin motor active burst), and **10 hours/day** Deep Sleep (overnight timeout or switch-off):

$$\text{Daily Charge} \approx (14\text{ h} \times 11\text{ mA}) + (0.17\text{ h} \times 18\text{ mA}) + (0.017\text{ h} \times 105\text{ mA}) + (10\text{ h} \times 0.15\text{ mA}) \approx \mathbf{160\text{ mAh/day}}$$

- **Projected Mixed-Use Battery Life `[EST]`:** **`~2.1 days`** per charge (`340 mAh / 160 mAh/day`) — rechargeable in `~1.5 hours` via TP4056 (`R3 = 3.9–4.7 kΩ`, `255–307 mA`).
- **Continuous All-Day Connected Idle `[EST]`:** **`~22–42 hours`** depending on ESP32-C3 light-sleep & BLE connection interval tuning (to be measured in M5).
