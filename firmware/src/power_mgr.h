#pragma once

#include <cstdint>
#include <ctime>

#include "ble_protocol.h"

namespace pulse_power {

enum class IdleStage : uint8_t {
    ACTIVE_HAPPY = 0,  ///< Just interacted / picked up -> warm smiling eyes
    CALM_IDLE,         ///< Normal living expressions
    LONELY_SAD,        ///< Untouched for a while -> sad eyes
    SLEEPY_DIM,        ///< Drowsy + dimmed OLED
    OLED_OFF,          ///< Display powered down (BLE stays alive if connected)
    DEEP_SLEEP_READY   ///< Ready for ESP32-C3 GPIO3 deep sleep (standalone on battery)
};

struct WallClock {
    uint8_t hour24;
    uint8_t minute;
    uint8_t second;
    bool synced;  ///< True if synced via Serial/BLE or preserved across deep sleep
};

/// Battery ADC monitor (GPIO0 2x100k divider), persistent RTC wall clock,
/// emotional idle decay, and ESP32-C3 GPIO3 deep-sleep controller.
class PowerMgr {
public:
    void begin(uint32_t nowMs);
    void update(uint32_t nowMs, bool bleConnected, bool blockSleep);

    void noteActivity(uint32_t nowMs);
    uint32_t idleDurationMs(uint32_t nowMs) const { return nowMs - lastActivityMs_; }
    IdleStage idleStage() const { return idleStage_; }

    /// Battery telemetry
    uint16_t rawAdcMilliVolts() const { return rawAdcMv_; }
    uint16_t batteryMilliVolts() const { return batteryMv_; }
    uint8_t batteryPercent() const { return effectiveBatteryPct(); }
    bool isBatteryValid() const { return batteryValid_; }
    bool isUsbPowered() const { return usbPowered_; }
    bool isLowBattery() const { return lowBattery_; }

    /// Debug override for testing low-battery lethargic eyes over USB (255 = clear)
    void setDebugBatteryOverride(uint8_t pct);

    /// Wall clock (survives deep sleep via internal RTC + NVS checkpointing)
    WallClock getClock() const;
    void setWallTimeHHMM(uint8_t hour24, uint8_t minute, uint8_t second = 0);
    void setUnixEpoch(uint32_t epochSec);
    void saveClockCheckpoint();

    /// Boot / wake metadata
    uint32_t bootCount() const { return bootCount_; }
    bool wokeFromDeepSleep() const { return wokeFromDeepSleep_; }
    bool isNvsOk() const { return nvsOk_; }

    /// Enter ESP32-C3 deep sleep with GPIO3 active-LOW wakeup (does not return).
    [[noreturn]] void enterDeepSleep();

private:
    void sampleBattery(bool firstSample);
    uint8_t effectiveBatteryPct() const;
    static uint8_t voltageToPercent(uint16_t mv);
    static uint32_t buildCompileEpoch();

    bool nvsOk_ = false;
    bool wokeFromDeepSleep_ = false;
    uint32_t bootCount_ = 0;

    uint32_t lastActivityMs_ = 0;
    uint32_t lastBatSampleMs_ = 0;
    uint32_t lastClockSaveMs_ = 0;
    IdleStage idleStage_ = IdleStage::ACTIVE_HAPPY;

    uint16_t rawAdcMv_ = 0;
    uint16_t batteryMv_ = 0;
    float filteredBatMv_ = 0.0f;
    uint8_t batteryPct_ = pulse_ble::BATTERY_UNKNOWN;
    bool batteryValid_ = false;
    bool usbPowered_ = false;
    bool lowBattery_ = false;
    uint8_t debugBatteryOverride_ = pulse_ble::BATTERY_UNKNOWN;

    bool clockSynced_ = false;
};

}  // namespace pulse_power
