#include "power_mgr.h"

#include <Arduino.h>
#include <Preferences.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <sys/time.h>

#include "config.h"

namespace pulse_power {
namespace {

constexpr const char* kPrefsNs = "pulse_sys";
constexpr uint32_t kMinValidEpoch = 1700000000UL;  // Nov 2023
constexpr uint32_t kClockSaveIntervalMs = 15UL * 60UL * 1000UL;

// Realistic LiPo discharge curve (under light ESP32-C3 load)
struct VoltPoint {
    uint16_t mv;
    uint8_t pct;
};

constexpr VoltPoint kLipoCurve[] = {
    {4200, 100},
    {4120,  95},
    {4050,  88},
    {3980,  80},
    {3910,  70},
    {3850,  60},
    {3800,  50},
    {3760,  40},
    {3720,  30},
    {3680,  20},
    {3620,  12},
    {3540,   5},
    {3300,   0}
};

int parseMonth(const char* m) {
    static constexpr const char* kMonths[12] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    for (int i = 0; i < 12; ++i) {
        if (std::strncmp(m, kMonths[i], 3) == 0) {
            return i;
        }
    }
    return 0;
}

}  // namespace

uint32_t PowerMgr::buildCompileEpoch() {
    char monStr[4] = {};
    int day = 1;
    int year = 2026;
    int hh = 12;
    int mm = 0;
    int ss = 0;
    std::sscanf(__DATE__, "%3s %d %d", monStr, &day, &year);
    std::sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss);

    struct tm t = {};
    t.tm_year = year - 1900;
    t.tm_mon = parseMonth(monStr);
    t.tm_mday = day;
    t.tm_hour = hh;
    t.tm_min = mm;
    t.tm_sec = ss;
    const time_t ep = mktime(&t);
    return (ep > 0) ? static_cast<uint32_t>(ep) : kMinValidEpoch;
}

void PowerMgr::begin(uint32_t nowMs) {
    lastActivityMs_ = nowMs;
    lastBatSampleMs_ = nowMs;
    lastClockSaveMs_ = nowMs;
    idleStage_ = IdleStage::ACTIVE_HAPPY;

    wokeFromDeepSleep_ = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO);

    // Configure GPIO0 ADC1 with 11 dB attenuation (full ~0..3.1 V range)
    analogReadResolution(12);
    analogSetPinAttenuation(pulse_cfg::PIN_BAT_ADC, ADC_11db);

    // Open NVS for boot count & persisted wall-clock fallback
    Preferences prefs;
    uint32_t savedEpoch = 0;
    if (prefs.begin(kPrefsNs, false)) {
        nvsOk_ = true;
        bootCount_ = prefs.getUInt("boot_cnt", 0) + 1;
        prefs.putUInt("boot_cnt", bootCount_);
        savedEpoch = prefs.getUInt("epoch", 0);
        prefs.end();
    } else {
        nvsOk_ = false;
    }

    // Check if internal RTC survived deep sleep
    struct timeval tv = {};
    gettimeofday(&tv, nullptr);
    if (static_cast<uint32_t>(tv.tv_sec) >= kMinValidEpoch) {
        clockSynced_ = true;
    } else {
        const uint32_t compileEpoch = buildCompileEpoch();
        const uint32_t seedEpoch = (savedEpoch > compileEpoch) ? savedEpoch : compileEpoch;
        struct timeval initTv = {};
        initTv.tv_sec = static_cast<time_t>(seedEpoch);
        initTv.tv_usec = 0;
        settimeofday(&initTv, nullptr);
        clockSynced_ = (savedEpoch >= kMinValidEpoch);
    }

    sampleBattery(true);
}

void PowerMgr::noteActivity(uint32_t nowMs) {
    lastActivityMs_ = nowMs;
    idleStage_ = IdleStage::ACTIVE_HAPPY;
}

void PowerMgr::setDebugBatteryOverride(uint8_t pct) {
    debugBatteryOverride_ = pct;
    const uint8_t eff = effectiveBatteryPct();
    if (eff != pulse_ble::BATTERY_UNKNOWN) {
        lowBattery_ = (eff <= pulse_cfg::BAT_LOW_THRESHOLD_PCT);
    }
}

uint8_t PowerMgr::effectiveBatteryPct() const {
    if (debugBatteryOverride_ <= 100) {
        return debugBatteryOverride_;
    }
    return batteryPct_;
}

uint8_t PowerMgr::voltageToPercent(uint16_t mv) {
    if (mv >= kLipoCurve[0].mv) {
        return 100;
    }
    constexpr size_t kCount = sizeof(kLipoCurve) / sizeof(kLipoCurve[0]);
    if (mv <= kLipoCurve[kCount - 1].mv) {
        return 0;
    }

    for (size_t i = 0; i + 1 < kCount; ++i) {
        const VoltPoint hi = kLipoCurve[i];
        const VoltPoint lo = kLipoCurve[i + 1];
        if (mv >= lo.mv && mv <= hi.mv) {
            const float frac = static_cast<float>(mv - lo.mv) / static_cast<float>(hi.mv - lo.mv);
            return static_cast<uint8_t>(lo.pct + frac * (hi.pct - lo.pct) + 0.5f);
        }
    }
    return 0;
}

void PowerMgr::sampleBattery(bool firstSample) {
    constexpr int kSamples = 16;
    uint16_t buf[kSamples];
    for (int i = 0; i < kSamples; ++i) {
        buf[i] = static_cast<uint16_t>(analogReadMilliVolts(pulse_cfg::PIN_BAT_ADC));
    }
    std::sort(buf, buf + kSamples);

    // Trimmed mean (drop 2 lowest & 2 highest readings to reject PWM/BLE spikes)
    uint32_t sum = 0;
    for (int i = 2; i < kSamples - 2; ++i) {
        sum += buf[i];
    }
    rawAdcMv_ = static_cast<uint16_t>(sum / (kSamples - 4));
    const float instantMv = static_cast<float>(rawAdcMv_) * pulse_cfg::BAT_DIVIDER_RATIO;

    if (firstSample || filteredBatMv_ <= 1.0f) {
        filteredBatMv_ = instantMv;
    } else {
        filteredBatMv_ = filteredBatMv_ * 0.80f + instantMv * 0.20f;
    }

    batteryMv_ = static_cast<uint16_t>(filteredBatMv_ + 0.5f);

    if (batteryMv_ < pulse_cfg::BAT_MIN_VALID_MV) {
        batteryValid_ = false;
        usbPowered_ = false;
        batteryPct_ = pulse_ble::BATTERY_UNKNOWN;
        if (debugBatteryOverride_ > 100) {
            lowBattery_ = false;
        }
        return;
    }

    batteryValid_ = true;
    usbPowered_ = (batteryMv_ >= pulse_cfg::BAT_USB_THRESHOLD_MV);
    batteryPct_ = usbPowered_ ? 100 : voltageToPercent(batteryMv_);

    if (debugBatteryOverride_ > 100) {
        if (usbPowered_) {
            lowBattery_ = false;
        } else if (!lowBattery_ && batteryPct_ <= pulse_cfg::BAT_LOW_THRESHOLD_PCT) {
            lowBattery_ = true;
        } else if (lowBattery_ && batteryPct_ >= pulse_cfg::BAT_LOW_RECOVER_PCT) {
            lowBattery_ = false;
        }
    }
}

void PowerMgr::update(uint32_t nowMs, bool bleConnected, bool blockSleep) {
    if (nowMs - lastBatSampleMs_ >= pulse_cfg::BAT_SAMPLE_INTERVAL_MS) {
        lastBatSampleMs_ = nowMs;
        sampleBattery(false);
    }

    if (nowMs - lastClockSaveMs_ >= kClockSaveIntervalMs) {
        lastClockSaveMs_ = nowMs;
        saveClockCheckpoint();
    }

    if (blockSleep) {
        idleStage_ = IdleStage::ACTIVE_HAPPY;
        return;
    }

    const uint32_t idleMs = nowMs - lastActivityMs_;

    if (idleMs < pulse_cfg::MOOD_HAPPY_HOLD_MS) {
        idleStage_ = IdleStage::ACTIVE_HAPPY;
    } else if (idleMs < pulse_cfg::MOOD_SAD_IDLE_MS) {
        idleStage_ = IdleStage::CALM_IDLE;
    } else if (idleMs < pulse_cfg::OLED_DIM_TIMEOUT_MS) {
        idleStage_ = IdleStage::LONELY_SAD;
    } else if (idleMs < pulse_cfg::OLED_OFF_TIMEOUT_MS) {
        idleStage_ = IdleStage::SLEEPY_DIM;
    } else if (idleMs < pulse_cfg::DEEP_SLEEP_TIMEOUT_MS || bleConnected || usbPowered_) {
        // Keep BLE link alive when connected, and keep USB serial alive while plugged into PC
        idleStage_ = IdleStage::OLED_OFF;
    } else {
        idleStage_ = IdleStage::DEEP_SLEEP_READY;
    }
}

WallClock PowerMgr::getClock() const {
    struct timeval tv = {};
    gettimeofday(&tv, nullptr);
    time_t nowSec = tv.tv_sec;
    struct tm t = {};
    localtime_r(&nowSec, &t);

    WallClock wc = {};
    wc.hour24 = static_cast<uint8_t>(t.tm_hour);
    wc.minute = static_cast<uint8_t>(t.tm_min);
    wc.second = static_cast<uint8_t>(t.tm_sec);
    wc.synced = clockSynced_;
    return wc;
}

void PowerMgr::setWallTimeHHMM(uint8_t hour24, uint8_t minute, uint8_t second) {
    if (hour24 > 23 || minute > 59 || second > 59) {
        return;
    }
    struct timeval tv = {};
    gettimeofday(&tv, nullptr);
    time_t nowSec = tv.tv_sec;
    struct tm t = {};
    localtime_r(&nowSec, &t);
    t.tm_hour = hour24;
    t.tm_min = minute;
    t.tm_sec = second;
    const time_t updated = mktime(&t);
    if (updated > 0) {
        tv.tv_sec = updated;
        tv.tv_usec = 0;
        settimeofday(&tv, nullptr);
        clockSynced_ = true;
        saveClockCheckpoint();
    }
}

void PowerMgr::setUnixEpoch(uint32_t epochSec) {
    if (epochSec < kMinValidEpoch) {
        return;
    }
    struct timeval tv = {};
    tv.tv_sec = static_cast<time_t>(epochSec);
    tv.tv_usec = 0;
    settimeofday(&tv, nullptr);
    clockSynced_ = true;
    saveClockCheckpoint();
}

void PowerMgr::saveClockCheckpoint() {
    struct timeval tv = {};
    gettimeofday(&tv, nullptr);
    if (static_cast<uint32_t>(tv.tv_sec) < kMinValidEpoch) {
        return;
    }
    Preferences prefs;
    if (prefs.begin(kPrefsNs, false)) {
        prefs.putUInt("epoch", static_cast<uint32_t>(tv.tv_sec));
        prefs.end();
    }
}

[[noreturn]] void PowerMgr::enterDeepSleep() {
    saveClockCheckpoint();

    // Ensure motor is strictly OFF before sleeping
    pinMode(pulse_cfg::PIN_MOTOR_PWM, OUTPUT);
    digitalWrite(pulse_cfg::PIN_MOTOR_PWM, LOW);

    // Wait for button release so we don't wake immediately
    pinMode(pulse_cfg::PIN_BUTTON, INPUT_PULLUP);
    uint32_t waitStart = millis();
    while (digitalRead(pulse_cfg::PIN_BUTTON) == LOW && (millis() - waitStart < 3000)) {
        delay(10);
    }

    const gpio_num_t btnPin = static_cast<gpio_num_t>(pulse_cfg::PIN_BUTTON);
    gpio_pullup_en(btnPin);
    gpio_pulldown_dis(btnPin);
    esp_deep_sleep_enable_gpio_wakeup(1ULL << pulse_cfg::PIN_BUTTON, ESP_GPIO_WAKEUP_GPIO_LOW);

    delay(20);
    esp_deep_sleep_start();
    while (true) {
        delay(1000);
    }
}

}  // namespace pulse_power
