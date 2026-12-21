#pragma once

#include <cstdint>

#include "ble_protocol.h"

namespace pulse_haptics {

enum class Pattern : uint8_t {
    NONE = 0,
    TAP_LIGHT,        ///< 15 ms crisp jump / micro-click
    PAGE_TICK,        ///< 18 ms subtle UI page-switch tick
    LAUNCH_BUZZ,      ///< Ascending 2-stage game-launch buzz
    MILESTONE,        ///< Double micro-pip at every 100 Dino points
    GAME_OVER,        ///< Distinct collision double-buzz
    HEARTBEAT,        ///< Soft-strong lub-dub heartbeat (BLE 0x01)
    THINKING_OF_YOU,  ///< Warm triple wave (BLE 0x02)
    URGENT_BUZZ,      ///< Strong 3-burst alert (BLE 0x03)
    ACK,              ///< Crisp double confirmation (BLE 0x04)
    WAKE_GREET,       ///< Friendly gentle wake greeting
    TEST_5S           ///< 5-second continuous bench test
};

/// Non-blocking LEDC PWM haptic sequencer for the 10x3 mm coin ERM motor.
class Haptics {
public:
    struct Step {
        uint8_t duty;
        uint16_t durationMs;
    };

    void begin();
    void update(uint32_t nowMs);

    void play(Pattern pattern, uint32_t nowMs);
    void playForPing(pulse_ble::PingCode code, uint32_t nowMs);
    void stop();

    bool isActive() const { return active_; }
    bool isPwmReady() const { return pwmReady_; }
    uint8_t currentDuty() const { return currentDuty_; }

private:
    void setDuty(uint8_t duty);

    bool pwmReady_ = false;
    bool active_ = false;
    uint8_t currentDuty_ = 0;

    const Step* steps_ = nullptr;
    uint8_t stepCount_ = 0;
    uint8_t stepIndex_ = 0;
    uint32_t stepEndMs_ = 0;
};

}  // namespace pulse_haptics
