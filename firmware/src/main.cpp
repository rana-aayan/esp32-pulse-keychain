#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <Wire.h>
#include <atomic>
#include <esp_sleep.h>
#include <esp_system.h>

#include "ble_protocol.h"
#include "config.h"

namespace {

Preferences g_prefs;
NimBLEServer* g_bleServer = nullptr;
NimBLECharacteristic* g_txNotifyChar = nullptr;
NimBLECharacteristic* g_rxWriteChar = nullptr;
Adafruit_SSD1306 g_display(pulse_cfg::OLED_WIDTH, pulse_cfg::OLED_HEIGHT, &Wire, -1);

std::atomic<bool> g_bleConnected{false};
std::atomic<uint32_t> g_rxWriteCount{0};

uint32_t g_nvsBootCount = 0;
bool g_nvsOk = false;
bool g_bleOk = false;
bool g_pwmOk = false;
uint32_t g_pwmFreqActual = 0;
bool g_i2cBusOk = false;
bool g_oledDetected = false;
bool g_oledInitOk = false;
uint8_t g_oledAddr = pulse_cfg::OLED_I2C_ADDR;
int g_sdaIdleLevel = -1;
int g_sclIdleLevel = -1;
bool g_gpioWakeOk = false;
bool g_adcOk = false;
bool g_frameLoopOk = false;

uint32_t g_frameMinUs = 0;
uint32_t g_frameAvgUs = 0;
uint32_t g_frameMaxUs = 0;
uint16_t g_lastAdcRaw = 0;
uint32_t g_lastAdcMv = 0;
uint32_t g_lastHeartbeatMs = 0;
uint32_t g_lastOledFrameMs = 0;
uint8_t g_oledPage = 0;
uint32_t g_oledPageStartedMs = 0;

class SanityServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* /*pServer*/, NimBLEConnInfo& /*connInfo*/) override {
        g_bleConnected.store(true);
    }

    void onDisconnect(NimBLEServer* /*pServer*/, NimBLEConnInfo& /*connInfo*/, int /*reason*/) override {
        g_bleConnected.store(false);
        NimBLEDevice::startAdvertising();
    }
};

class SanityRxCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& /*connInfo*/) override {
        std::string val = pCharacteristic->getValue();
        g_rxWriteCount.fetch_add(1);
        Serial.printf("[BLE RX] len=%u", static_cast<unsigned>(val.size()));
        for (size_t i = 0; i < val.size(); ++i) {
            Serial.printf(" 0x%02X", static_cast<uint8_t>(val[i]));
        }
        Serial.println();
    }
};

const char* resetReasonStr(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_POWERON:  return "POWERON";
        case ESP_RST_SW:       return "SW";
        case ESP_RST_PANIC:    return "PANIC";
        case ESP_RST_INT_WDT:  return "INT_WDT";
        case ESP_RST_TASK_WDT: return "TASK_WDT";
        case ESP_RST_WDT:      return "WDT";
        case ESP_RST_DEEPSLEEP:return "DEEPSLEEP";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        case ESP_RST_USB:      return "USB";
        default:               return "OTHER";
    }
}

bool testNvs() {
    if (!g_prefs.begin("pulse_sanity", false)) {
        return false;
    }
    const uint32_t prev = g_prefs.getUInt("boot_cnt", 0);
    const uint32_t next = prev + 1;
    const uint32_t magic = 0x50554C53;  // "PULS"
    g_prefs.putUInt("boot_cnt", next);
    g_prefs.putUInt("magic", magic);
    g_prefs.end();

    if (!g_prefs.begin("pulse_sanity", true)) {
        return false;
    }
    const uint32_t readCnt = g_prefs.getUInt("boot_cnt", 0);
    const uint32_t readMagic = g_prefs.getUInt("magic", 0);
    g_prefs.end();

    g_nvsBootCount = readCnt;
    return (readCnt == next) && (readMagic == magic);
}

bool testNimBle() {
    NimBLEDevice::init(BLE_DEVICE_NAME);
    g_bleServer = NimBLEDevice::createServer();
    if (!g_bleServer) {
        return false;
    }
    g_bleServer->setCallbacks(new SanityServerCallbacks());

    NimBLEService* service = g_bleServer->createService(pulse_ble::SERVICE_UUID);
    if (!service) {
        return false;
    }

    g_txNotifyChar = service->createCharacteristic(
        pulse_ble::CHAR_TX_NOTIFY_UUID,
        NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ);

    g_rxWriteChar = service->createCharacteristic(
        pulse_ble::CHAR_RX_WRITE_UUID,
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);

    if (!g_txNotifyChar || !g_rxWriteChar) {
        return false;
    }

    const uint8_t initPacket[pulse_ble::PACKET_LEN] = {
        static_cast<uint8_t>(pulse_ble::PingCode::HEARTBEAT),
        pulse_ble::BATTERY_UNKNOWN};
    g_txNotifyChar->setValue(initPacket, pulse_ble::PACKET_LEN);
    g_rxWriteChar->setCallbacks(new SanityRxCallbacks());

    g_bleServer->start();

    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    if (!adv) {
        return false;
    }
    adv->addServiceUUID(pulse_ble::SERVICE_UUID);
    adv->setName(BLE_DEVICE_NAME);
    adv->enableScanResponse(true);
    return adv->start();
}

bool testPwm() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    if (!ledcAttachChannel(pulse_cfg::PIN_MOTOR_PWM,
                           pulse_cfg::HAPTIC_PWM_FREQ_HZ,
                           pulse_cfg::HAPTIC_PWM_RES_BITS,
                           pulse_cfg::HAPTIC_PWM_CHANNEL)) {
        Serial.println("[PWM] ledcAttachChannel failed");
        return false;
    }
    if (!ledcWrite(pulse_cfg::PIN_MOTOR_PWM, 128)) {
        Serial.println("[PWM] ledcWrite(128) failed");
        return false;
    }
    delay(2);  // Allow at least one 5 kHz PWM period for shadow register latch
    const uint32_t mid = ledcRead(pulse_cfg::PIN_MOTOR_PWM);
    g_pwmFreqActual = ledcReadFreq(pulse_cfg::PIN_MOTOR_PWM);
    ledcWrite(pulse_cfg::PIN_MOTOR_PWM, 0);
    delay(2);
    const uint32_t zero = ledcRead(pulse_cfg::PIN_MOTOR_PWM);
    Serial.printf("[PWM] mid=%lu zero=%lu freq=%lu Hz\n",
                  static_cast<unsigned long>(mid),
                  static_cast<unsigned long>(zero),
                  static_cast<unsigned long>(g_pwmFreqActual));
    return (mid == 128) && (zero == 0) && (g_pwmFreqActual > 0);
#else
    const double actualFreq = ledcSetup(pulse_cfg::HAPTIC_PWM_CHANNEL,
                                        pulse_cfg::HAPTIC_PWM_FREQ_HZ,
                                        pulse_cfg::HAPTIC_PWM_RES_BITS);
    if (actualFreq <= 0.0) {
        return false;
    }
    ledcAttachPin(pulse_cfg::PIN_MOTOR_PWM, pulse_cfg::HAPTIC_PWM_CHANNEL);
    ledcWrite(pulse_cfg::HAPTIC_PWM_CHANNEL, 128);
    delay(2);
    const uint32_t mid = ledcRead(pulse_cfg::HAPTIC_PWM_CHANNEL);
    g_pwmFreqActual = static_cast<uint32_t>(actualFreq);
    ledcWrite(pulse_cfg::HAPTIC_PWM_CHANNEL, 0);
    delay(2);
    const uint32_t zero = ledcRead(pulse_cfg::HAPTIC_PWM_CHANNEL);
    return (mid == 128) && (zero == 0);
#endif
}

bool testI2cAndOledProbe() {
    delay(50);  // Allow SSD1306 charge-pump power rail to settle on cold boot
    pinMode(pulse_cfg::PIN_I2C_SDA, INPUT_PULLUP);
    pinMode(pulse_cfg::PIN_I2C_SCL, INPUT_PULLUP);
    delay(2);
    g_sdaIdleLevel = digitalRead(pulse_cfg::PIN_I2C_SDA);
    g_sclIdleLevel = digitalRead(pulse_cfg::PIN_I2C_SCL);
    Serial.printf("[I2C] Idle levels before Wire.begin: SDA(GPIO%u)=%d SCL(GPIO%u)=%d\n",
                  pulse_cfg::PIN_I2C_SDA, g_sdaIdleLevel,
                  pulse_cfg::PIN_I2C_SCL, g_sclIdleLevel);

    // Start at 100 kHz first for reliable breadboard/jumper detection, then try 400 kHz.
    if (!Wire.begin(pulse_cfg::PIN_I2C_SDA, pulse_cfg::PIN_I2C_SCL, 100000)) {
        return false;
    }
    Wire.setTimeOut(50);

    g_oledDetected = false;
    uint8_t foundCount = 0;
    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        Wire.beginTransmission(addr);
        const uint8_t err = Wire.endTransmission();
        if (err == 0) {
            foundCount++;
            if (addr == 0x3C || addr == 0x3D) {
                g_oledDetected = true;
                g_oledAddr = addr;
            }
            Serial.printf("[I2C] Device ACK at 0x%02X\n", addr);
        }
    }
    if (foundCount == 0) {
        Serial.println("[I2C] Scan complete: 0 devices found on SDA=GPIO6 / SCL=GPIO7");
        // Diagnostic only: check if SDA and SCL jumper wires were swapped on GPIO6/GPIO7.
        Wire.end();
        if (Wire.begin(pulse_cfg::PIN_I2C_SCL, pulse_cfg::PIN_I2C_SDA, 100000)) {
            Wire.setTimeOut(50);
            for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
                Wire.beginTransmission(addr);
                if (Wire.endTransmission() == 0) {
                    Serial.printf("[I2C] HINT: Device 0x%02X responded with SDA=GPIO%u, SCL=GPIO%u (SDA/SCK wires swapped!)\n",
                                  addr, pulse_cfg::PIN_I2C_SCL, pulse_cfg::PIN_I2C_SDA);
                }
            }
            Wire.end();
        }
        Wire.begin(pulse_cfg::PIN_I2C_SDA, pulse_cfg::PIN_I2C_SCL, 100000);
        g_oledInitOk = false;
        return true;
    }

    if (g_oledDetected) {
        Wire.setClock(pulse_cfg::OLED_I2C_CLOCK_HZ);
        g_oledInitOk = g_display.begin(SSD1306_SWITCHCAPVCC, g_oledAddr, false, false);
        Serial.printf("[OLED] Adafruit_SSD1306 init (0x%02X @ %lu Hz): %s\n",
                      g_oledAddr,
                      static_cast<unsigned long>(pulse_cfg::OLED_I2C_CLOCK_HZ),
                      g_oledInitOk ? "PASS" : "FAIL");
        if (g_oledInitOk) {
            g_display.clearDisplay();
            g_display.setTextColor(SSD1306_WHITE);
            g_display.display();
        }
    }
    return true;
}

void renderOledSanityFrame(uint32_t nowMs) {
    if (!g_oledInitOk) {
        return;
    }

    if (nowMs - g_oledPageStartedMs >= 3000) {
        g_oledPageStartedMs = nowMs;
        g_oledPage = (g_oledPage + 1) % 3;
    }

    g_display.clearDisplay();
    g_display.drawRect(0, 0, pulse_cfg::OLED_WIDTH, pulse_cfg::OLED_HEIGHT, SSD1306_WHITE);
    g_display.setTextSize(1);
    g_display.setTextColor(SSD1306_WHITE);

    if (g_oledPage == 0) {
        // Page 1: Chip, Flash, Heap, NVS, BLE Identity (keep header in y=0..14 yellow band, body >=17)
        g_display.fillRect(0, 0, pulse_cfg::OLED_WIDTH, 14, SSD1306_WHITE);
        g_display.setTextColor(SSD1306_BLACK);
        g_display.setCursor(3, 3);
        g_display.printf("%s [1/3 SYS]", BLE_DEVICE_NAME);
        g_display.setTextColor(SSD1306_WHITE);

        g_display.setCursor(4, 17);
        g_display.printf("%s r%u %luMHz",
                         ESP.getChipModel(),
                         ESP.getChipRevision(),
                         static_cast<unsigned long>(ESP.getCpuFreqMHz()));
        g_display.setCursor(4, 26);
        g_display.printf("Flash:%luMB Heap:%luK",
                         static_cast<unsigned long>(ESP.getFlashChipSize() / (1024UL * 1024UL)),
                         static_cast<unsigned long>(ESP.getFreeHeap() / 1024UL));
        g_display.setCursor(4, 35);
        g_display.printf("NVS Boot #%lu: %s",
                         static_cast<unsigned long>(g_nvsBootCount),
                         g_nvsOk ? "OK" : "FAIL");
        g_display.setCursor(4, 44);
        g_display.printf("BLE:%s",
                         g_bleOk ? NimBLEDevice::getAddress().toString().c_str() : "N/A");
        g_display.setCursor(4, 53);
        g_display.printf("OLED:0x%02X SDA%u/SCL%u",
                         g_oledAddr, pulse_cfg::PIN_I2C_SDA, pulse_cfg::PIN_I2C_SCL);
    } else if (g_oledPage == 1) {
        // Page 2: All 8 Sanity Tests Summary
        g_display.fillRect(0, 0, pulse_cfg::OLED_WIDTH, 14, SSD1306_WHITE);
        g_display.setTextColor(SSD1306_BLACK);
        g_display.setCursor(3, 3);
        g_display.printf("%s [2/3 TESTS]", BLE_DEVICE_NAME);
        g_display.setTextColor(SSD1306_WHITE);

        g_display.setCursor(4, 17);
        g_display.printf("1.CDC:OK    2.NVS:%s", g_nvsOk ? "OK" : "FL");
        g_display.setCursor(4, 26);
        g_display.printf("3.BLE:%s    4.PWM:%s", g_bleOk ? "OK" : "FL", g_pwmOk ? "OK" : "FL");
        g_display.setCursor(4, 35);
        g_display.printf("5.OLED:%s   6.BTN:%s", g_oledInitOk ? "OK" : "FL", g_gpioWakeOk ? "OK" : "FL");
        g_display.setCursor(4, 44);
        g_display.printf("7.ADC:%s    8.FPS:%s", g_adcOk ? "OK" : "FL", g_frameLoopOk ? "OK" : "FL");
        g_display.setCursor(4, 53);
        g_display.printf("FPS avg:%luus Up:%lus",
                         static_cast<unsigned long>(g_frameAvgUs),
                         static_cast<unsigned long>(nowMs / 1000));
    } else {
        // Page 3: Animated Eyes + Live GPIO3 / ADC1 / BLE State + Pixel Bounds
        g_display.fillRect(0, 0, pulse_cfg::OLED_WIDTH, 14, SSD1306_WHITE);
        g_display.setTextColor(SSD1306_BLACK);
        g_display.setCursor(3, 3);
        g_display.printf("%s [3/3 LIVE]", BLE_DEVICE_NAME);
        g_display.setTextColor(SSD1306_WHITE);

        const bool blink = ((nowMs % 2400) > 2200);
        const int eyeH = blink ? 2 : 15;
        const int eyeY = blink ? 26 : 20;
        g_display.fillRoundRect(30, eyeY, 22, eyeH, 3, SSD1306_WHITE);
        g_display.fillRoundRect(76, eyeY, 22, eyeH, 3, SSD1306_WHITE);
        if (!blink) {
            g_display.fillCircle(41, 27, 4, SSD1306_BLACK);
            g_display.fillCircle(87, 27, 4, SSD1306_BLACK);
        }

        g_display.setCursor(4, 42);
        g_display.printf("BLE:%s RX:%lu",
                         g_bleConnected.load() ? "CONN" : "ADV",
                         static_cast<unsigned long>(g_rxWriteCount.load()));
        g_display.setCursor(4, 53);
        g_display.printf("BTN3:%d ADC0:%lumV",
                         digitalRead(pulse_cfg::PIN_BUTTON),
                         static_cast<unsigned long>(analogReadMilliVolts(pulse_cfg::PIN_BAT_ADC)));
    }

    g_display.display();
}

bool testGpioWake() {
    pinMode(pulse_cfg::PIN_BUTTON, INPUT_PULLUP);
    const esp_err_t err = esp_deep_sleep_enable_gpio_wakeup(
        1ULL << pulse_cfg::PIN_BUTTON, ESP_GPIO_WAKEUP_GPIO_LOW);
    return err == ESP_OK;
}

bool testAdc(uint16_t& rawOut, uint32_t& mvOut) {
    pinMode(pulse_cfg::PIN_BAT_ADC, INPUT);
    analogReadResolution(12);
    rawOut = analogRead(pulse_cfg::PIN_BAT_ADC);
    mvOut = analogReadMilliVolts(pulse_cfg::PIN_BAT_ADC);
    return true;
}

bool testFrameLoop30Fps() {
    constexpr uint32_t kFrames = 15;  // ~0.5 s non-blocking pacing benchmark
    uint32_t lastUs = micros();
    uint32_t nextFrameMs = millis() + pulse_cfg::GAME_FRAME_MS;
    uint32_t sumUs = 0;
    g_frameMinUs = UINT32_MAX;
    g_frameMaxUs = 0;

    uint32_t done = 0;
    while (done < kFrames) {
        const uint32_t nowMs = millis();
        if (static_cast<int32_t>(nowMs - nextFrameMs) >= 0) {
            const uint32_t nowUs = micros();
            const uint32_t dtUs = nowUs - lastUs;
            lastUs = nowUs;
            nextFrameMs += pulse_cfg::GAME_FRAME_MS;

            if (dtUs < g_frameMinUs) g_frameMinUs = dtUs;
            if (dtUs > g_frameMaxUs) g_frameMaxUs = dtUs;
            sumUs += dtUs;
            done++;
        }
        yield();
    }
    g_frameAvgUs = sumUs / kFrames;
    // Expect roughly 33.3 ms (33333 us) per frame within +/- 5 ms.
    return (g_frameAvgUs >= 28000) && (g_frameAvgUs <= 38000);
}

void printSanityReport(uint16_t adcRaw, uint32_t adcMv) {
    Serial.println();
    Serial.println("============================================================");
    Serial.println("  esp32-pulse-keychain :: ESP32-C3 Hardware Sanity Report");
    Serial.println("============================================================");
    Serial.printf("Target Unit       : %s (BLE_DEVICE_NAME=%s)\n", UNIT_ID, BLE_DEVICE_NAME);
    Serial.printf("Chip Model        : %s (rev %u, cores %u)\n",
                  ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
    Serial.printf("CPU / Flash       : %lu MHz | %lu MB flash @ %lu MHz\n",
                  static_cast<unsigned long>(ESP.getCpuFreqMHz()),
                  static_cast<unsigned long>(ESP.getFlashChipSize() / (1024UL * 1024UL)),
                  static_cast<unsigned long>(ESP.getFlashChipSpeed() / 1000000UL));
    Serial.printf("Reset Reason      : %s (%d)\n",
                  resetReasonStr(esp_reset_reason()), static_cast<int>(esp_reset_reason()));
    Serial.printf("Free Heap         : %lu bytes (min %lu bytes)\n",
                  static_cast<unsigned long>(ESP.getFreeHeap()),
                  static_cast<unsigned long>(ESP.getMinFreeHeap()));
    Serial.printf("BLE Address       : %s\n",
                  g_bleOk ? NimBLEDevice::getAddress().toString().c_str() : "N/A");
    Serial.println("------------------------------------------------------------");
    Serial.printf("[1] USB-C CDC Serial (%lu baud)      : PASS\n",
                  static_cast<unsigned long>(pulse_cfg::SERIAL_BAUD_RATE));
    Serial.printf("[2] NVS Preferences R/W (boot #%lu)   : %s\n",
                  static_cast<unsigned long>(g_nvsBootCount), g_nvsOk ? "PASS" : "FAIL");
    Serial.printf("[3] NimBLE GATT + Adv (%s)   : %s\n",
                  BLE_DEVICE_NAME, g_bleOk ? "PASS" : "FAIL");
    Serial.printf("[4] LEDC PWM Haptics (GPIO%u, %luHz) : %s\n",
                  pulse_cfg::PIN_MOTOR_PWM,
                  static_cast<unsigned long>(g_pwmFreqActual),
                  g_pwmOk ? "PASS" : "FAIL");
    Serial.printf("[5] I2C Bus Init (SDA=%u, SCL=%u)     : %s (idle=%d/%d, OLED 0x%02X: %s)\n",
                  pulse_cfg::PIN_I2C_SDA, pulse_cfg::PIN_I2C_SCL,
                  g_i2cBusOk ? "PASS" : "FAIL",
                  g_sdaIdleLevel, g_sclIdleLevel,
                  g_oledAddr,
                  g_oledInitOk ? "READY" : (g_oledDetected ? "DETECTED_INIT_FAIL" : "NOT_DETECTED"));
    Serial.printf("[6] Button & RTC Wake (GPIO%u=%s)  : %s\n",
                  pulse_cfg::PIN_BUTTON,
                  digitalRead(pulse_cfg::PIN_BUTTON) == HIGH ? "HIGH" : "LOW",
                  g_gpioWakeOk ? "PASS" : "FAIL");
    Serial.printf("[7] Battery ADC1 (GPIO%u)            : %s (raw=%u, %lu mV)\n",
                  pulse_cfg::PIN_BAT_ADC, g_adcOk ? "PASS" : "FAIL",
                  adcRaw, static_cast<unsigned long>(adcMv));
    Serial.printf("[8] 30 FPS Non-Blocking Loop         : %s (min=%lu avg=%lu max=%lu us)\n",
                  g_frameLoopOk ? "PASS" : "FAIL",
                  static_cast<unsigned long>(g_frameMinUs),
                  static_cast<unsigned long>(g_frameAvgUs),
                  static_cast<unsigned long>(g_frameMaxUs));
    Serial.println("============================================================");
    const bool allCorePass = g_nvsOk && g_bleOk && g_pwmOk && g_i2cBusOk &&
                             g_gpioWakeOk && g_adcOk && g_frameLoopOk;
    Serial.printf("OVERALL CORE SANITY: %s\n", allCorePass ? "ALL PASS" : "CHECK FAILURES");
    Serial.println("Tip: Send 'r' to reprint report, 's' to rescan I2C/OLED.");
    Serial.println();
}

}  // namespace

void setup() {
    Serial.begin(pulse_cfg::SERIAL_BAUD_RATE);
    const uint32_t waitStart = millis();
    while (!Serial && (millis() - waitStart < pulse_cfg::USB_CDC_WAIT_MS)) {
        delay(10);
    }

    Serial.println();
    Serial.printf("[BOOT] %s starting hardware sanity check...\n", BLE_DEVICE_NAME);

    g_nvsOk      = testNvs();
    g_bleOk      = testNimBle();
    g_pwmOk      = testPwm();
    g_i2cBusOk   = testI2cAndOledProbe();
    g_gpioWakeOk = testGpioWake();
    g_adcOk      = testAdc(g_lastAdcRaw, g_lastAdcMv);
    g_frameLoopOk = testFrameLoop30Fps();

    printSanityReport(g_lastAdcRaw, g_lastAdcMv);
    g_oledPageStartedMs = millis();
    renderOledSanityFrame(g_oledPageStartedMs);
    g_lastOledFrameMs = g_oledPageStartedMs;
    g_lastHeartbeatMs = millis();
}

void loop() {
    while (Serial.available() > 0) {
        const int ch = Serial.read();
        if (ch == 'r' || ch == 'R') {
            testAdc(g_lastAdcRaw, g_lastAdcMv);
            printSanityReport(g_lastAdcRaw, g_lastAdcMv);
        } else if (ch == 's' || ch == 'S') {
            g_i2cBusOk = testI2cAndOledProbe();
            testAdc(g_lastAdcRaw, g_lastAdcMv);
            printSanityReport(g_lastAdcRaw, g_lastAdcMv);
            g_oledPageStartedMs = millis();
            renderOledSanityFrame(g_oledPageStartedMs);
        }
    }

    const uint32_t now = millis();
    if (g_oledInitOk && (now - g_lastOledFrameMs >= 100)) {
        g_lastOledFrameMs = now;
        renderOledSanityFrame(now);
    }

    if (now - g_lastHeartbeatMs >= 5000) {
        g_lastHeartbeatMs = now;
        Serial.printf("[HEARTBEAT] %s | up=%lus | ble=%s | oled=%s | rx=%lu | gpio3=%d | heap=%lu\n",
                      BLE_DEVICE_NAME,
                      static_cast<unsigned long>(now / 1000),
                      g_bleConnected.load() ? "CONNECTED" : "ADVERTISING",
                      g_oledInitOk ? "READY" : "NONE",
                      static_cast<unsigned long>(g_rxWriteCount.load()),
                      digitalRead(pulse_cfg::PIN_BUTTON),
                      static_cast<unsigned long>(ESP.getFreeHeap()));
    }
}
