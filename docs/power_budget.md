# Power Budget & Battery Runtime — `esp32-pulse-keychain`

Target Cell: **3.7V `400 mAh` (`1.48 Wh`) `602626` LiPo**
Usable Capacity Factor: `85%` (`~340 mAh` effective before `~3.4–3.5 V` LDO/cutoff floor)

> **Status:** Initial values below are design estimates (`[EST]`). Replace with bench-measured values (`[MEAS]`) using a Nordic PPK2 / INA219 / multimeter during **M5 (Issue #13)**.

---

## 1. Subsystem Current Draw Breakdown

| Subsystem / State | Estimated Draw | Measured Draw | Notes |
| :--- | :--- | :--- | :--- |
| **ESP32-C3 Active + Wi-Fi RX/TX** | `75–130 mA` (avg), `~250 mA` peak | `_TBD_ mA` | TX burst during MQTT publish/TLS handshake |
| **ESP32-C3 Wi-Fi Modem Sleep** | `18–30 mA` | `_TBD_ mA` | Associated to AP; listens for DTIM beacons |
| **ESP32-C3 Deep Sleep (`GPIO3` RTC wake)** | `45–150 µA` (+ board LDO `I_q`) | `_TBD_ µA` | Depends on Super Mini LDO & LED removal |
| **0.96" SSD1306 OLED (Active Eyes/Alert)** | `10–18 mA` | `_TBD_ mA` | Scales with lit pixel percentage |
| **0.96" SSD1306 OLED (`SSD1306_DISPLAYOFF`)** | `< 20 µA` | `_TBD_ µA` | Command `0xAE` sent before sleep |
| **Coin ERM Motor (`GPIO4` PWM 70–100%)** | `50–85 mA` | `_TBD_ mA` | Pulsed intermittently (`200–600 ms` bursts) |
| **TP4056 / DW01A Quiescent + Divider** | `< 15 µA` | `_TBD_ µA` | Optional `200 kΩ` divider adds `~19 µA` when ON |

---

## 2. Operating Mode Comparison (`400 mAh` Cell, `340 mAh` Usable)

| Operating Mode | Behavior | Avg. Current `[EST]` | Avg. Current `[MEAS]` | Projected Runtime `[EST]` | Projected Runtime `[MEAS]` |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1. Active TX / OLED** | Wi-Fi active, OLED awake, periodic haptic ping | `~95–120 mA` | `_TBD_ mA` | **`~2.8–3.5 hours`** | `_TBD_` |
| **2. Wi-Fi Modem Sleep (Instant Ping)** | Connected to Wi-Fi + MQTT keepalive; OLED off until ping arrives | `~22–28 mA` | `_TBD_ mA` | **`~12–15 hours`** | `_TBD_` |
| **3. Deep Sleep + Periodic Wake Polling (2–5 min)** | Deep sleep between wakes (`~0.15 mA`); wakes every `2–5 min` for `~3 s` Wi-Fi/TLS check + `GPIO3` instant wake-to-send | `~1.2–2.8 mA` (avg) | `_TBD_ mA` | **`~5–11 days`** | `_TBD_` |

---

## 3. Deep-Sleep Duty-Cycle Reference Formula

For periodic wake polling with period $T_{\text{cycle}}$ (seconds), active wake duration $t_{\text{wake}}$ (seconds) at average wake current $I_{\text{wake}}$, and deep-sleep current $I_{\text{sleep}}$:

$$I_{\text{avg}} = \frac{(I_{\text{wake}} \cdot t_{\text{wake}}) + \left(I_{\text{sleep}} \cdot (T_{\text{cycle}} - t_{\text{wake}})\right)}{T_{\text{cycle}}}$$

$$\text{Runtime (hours)} = \frac{340\text{ mAh}}{I_{\text{avg}}\text{ (mA)}}$$

### Example Estimates (assuming $I_{\text{wake}} \approx 90\text{ mA}$, $t_{\text{wake}} \approx 3.0\text{ s}$, $I_{\text{sleep}} \approx 0.15\text{ mA}$):
* **2-minute polling (`120 s`):** $I_{\text{avg}} \approx \frac{90 \times 3 + 0.15 \times 117}{120} \approx \mathbf{2.40\text{ mA}}$ → `~141 hours` (**`~5.9 days`**)
* **5-minute polling (`300 s`):** $I_{\text{avg}} \approx \frac{90 \times 3 + 0.15 \times 297}{300} \approx \mathbf{1.05\text{ mA}}$ → `~324 hours` (**`~13.5 days`**)

*(Actual `t_wake` depends on Wi-Fi BSSID/channel caching and TLS session resumption; see M5 Issue #12 & #13.)*
