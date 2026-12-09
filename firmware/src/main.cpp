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

std::atomic<bool> g_bleConnected{false};
std::atomic<uint32_t> g_rxWriteCount{0};

uint32_t g_nvsBootCount = 0;
bool g_nvsOk = false;
bool g_bleOk = false;
bool g_pwmOk = false;
uint32_t g_pwmFreqActual = 0;
bool g_i2cBusOk = false;
bool g_oledDetected = false;
bool g_gpioWakeOk = false;
bool g_adcOk = false;
bool g_frameLoopOk = false;

uint32_t g_frameMinUs = 0;
uint32_t g_frameAvgUs = 0;
uint32_t g_frameMaxUs = 0;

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
    // Enable internal pull-ups gently before Wire.begin so floating lines do not stall the scan.
    pinMode(pulse_cfg::PIN_I2C_SDA, INPUT_PULLUP);
    pinMode(pulse_cfg::PIN_I2C_SCL, INPUT_PULLUP);
    if (!Wire.begin(pulse_cfg::PIN_I2C_SDA, pulse_cfg::PIN_I2C_SCL, pulse_cfg::OLED_I2C_CLOCK_HZ)) {
        return false;
    }
    Wire.setTimeOut(20);

    uint8_t foundCount = 0;
    for (uint8_t addr = 0x08; addr <= 0x77; ++addr) {
        Wire.beginTransmission(addr);
        const uint8_t err = Wire.endTransmission();
        if (err == 0) {
            foundCount++;
            if (addr == pulse_cfg::OLED_I2C_ADDR) {
                g_oledDetected = true;
            }
            Serial.printf("[I2C] Device ACK at 0x%02X\n", addr);
        }
    }
    if (foundCount == 0) {
        Serial.println("[I2C] Scan complete: 0 devices (expected when no OLED is wired)");
    }
    return true;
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
    Serial.printf("[5] I2C Bus Init (SDA=%u, SCL=%u)     : %s (OLED 0x3C: %s)\n",
                  pulse_cfg::PIN_I2C_SDA, pulse_cfg::PIN_I2C_SCL,
                  g_i2cBusOk ? "PASS" : "FAIL",
                  g_oledDetected ? "DETECTED" : "NOT WIRED");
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
    Serial.println("Tip: Send 'r' over serial to reprint report.");
    Serial.println();
}

uint16_t g_lastAdcRaw = 0;
uint32_t g_lastAdcMv = 0;
uint32_t g_lastHeartbeatMs = 0;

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
    g_lastHeartbeatMs = millis();
}

void loop() {
    while (Serial.available() > 0) {
        const int ch = Serial.read();
        if (ch == 'r' || ch == 'R') {
            testAdc(g_lastAdcRaw, g_lastAdcMv);
            printSanityReport(g_lastAdcRaw, g_lastAdcMv);
        }
    }

    const uint32_t now = millis();
    if (now - g_lastHeartbeatMs >= 5000) {
        g_lastHeartbeatMs = now;
        Serial.printf("[HEARTBEAT] %s | up=%lus | ble=%s | rx=%lu | gpio3=%d | heap=%lu\n",
                      BLE_DEVICE_NAME,
                      static_cast<unsigned long>(now / 1000),
                      g_bleConnected.load() ? "CONNECTED" : "ADVERTISING",
                      static_cast<unsigned long>(g_rxWriteCount.load()),
                      digitalRead(pulse_cfg::PIN_BUTTON),
                      static_cast<unsigned long>(ESP.getFreeHeap()));
    }
}
