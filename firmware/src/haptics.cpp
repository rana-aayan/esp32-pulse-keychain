#include "haptics.h"

#include <Arduino.h>

#include "config.h"

namespace pulse_haptics {
namespace {

constexpr Haptics::Step kTapLight[]       = {{225, 15}};
constexpr Haptics::Step kPageTick[]       = {{185, 18}};
constexpr Haptics::Step kLaunchBuzz[]     = {{160, 65}, {255, 160}};
constexpr Haptics::Step kMilestone[]      = {{210, 26}, {0, 48}, {235, 28}};
constexpr Haptics::Step kGameOver[]       = {{245, 130}, {0, 90}, {255, 195}};
constexpr Haptics::Step kHeartbeat[]      = {{175, 85}, {0, 95}, {245, 120}, {0, 290}, {175, 85}, {0, 95}, {245, 120}};
constexpr Haptics::Step kThinkingOfYou[]  = {{190, 90}, {0, 80}, {225, 95}, {0, 80}, {255, 130}};
constexpr Haptics::Step kUrgentBuzz[]     = {{255, 165}, {0, 80}, {255, 165}, {0, 80}, {255, 210}};
constexpr Haptics::Step kAck[]            = {{200, 55}, {0, 65}, {220, 65}};
constexpr Haptics::Step kWakeGreet[]      = {{170, 35}, {0, 50}, {210, 50}};
constexpr Haptics::Step kTest5s[]         = {{255, 5000}};

template <size_t N>
void assignPattern(const Haptics::Step (&arr)[N], const Haptics::Step*& outPtr, uint8_t& outLen) {
    outPtr = arr;
    outLen = static_cast<uint8_t>(N);
}

}  // namespace

void Haptics::begin() {
    pinMode(pulse_cfg::PIN_MOTOR_PWM, OUTPUT);
    digitalWrite(pulse_cfg::PIN_MOTOR_PWM, LOW);

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    pwmReady_ = ledcAttach(
        pulse_cfg::PIN_MOTOR_PWM,
        pulse_cfg::HAPTIC_PWM_FREQ_HZ,
        pulse_cfg::HAPTIC_PWM_RES_BITS);
#else
    ledcSetup(
        pulse_cfg::HAPTIC_PWM_CHANNEL,
        pulse_cfg::HAPTIC_PWM_FREQ_HZ,
        pulse_cfg::HAPTIC_PWM_RES_BITS);
    ledcAttachPin(pulse_cfg::PIN_MOTOR_PWM, pulse_cfg::HAPTIC_PWM_CHANNEL);
    pwmReady_ = true;
#endif

    stop();
}

void Haptics::setDuty(uint8_t duty) {
    currentDuty_ = duty;
    if (pwmReady_) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcWrite(pulse_cfg::PIN_MOTOR_PWM, duty);
#else
        ledcWrite(pulse_cfg::HAPTIC_PWM_CHANNEL, duty);
#endif
    } else {
        digitalWrite(pulse_cfg::PIN_MOTOR_PWM, duty > 0 ? HIGH : LOW);
    }
}

void Haptics::stop() {
    active_ = false;
    steps_ = nullptr;
    stepCount_ = 0;
    stepIndex_ = 0;
    setDuty(0);
}

void Haptics::play(Pattern pattern, uint32_t nowMs) {
    const Step* seq = nullptr;
    uint8_t count = 0;

    switch (pattern) {
        case Pattern::TAP_LIGHT:       assignPattern(kTapLight, seq, count); break;
        case Pattern::PAGE_TICK:       assignPattern(kPageTick, seq, count); break;
        case Pattern::LAUNCH_BUZZ:     assignPattern(kLaunchBuzz, seq, count); break;
        case Pattern::MILESTONE:       assignPattern(kMilestone, seq, count); break;
        case Pattern::GAME_OVER:       assignPattern(kGameOver, seq, count); break;
        case Pattern::HEARTBEAT:       assignPattern(kHeartbeat, seq, count); break;
        case Pattern::THINKING_OF_YOU: assignPattern(kThinkingOfYou, seq, count); break;
        case Pattern::URGENT_BUZZ:     assignPattern(kUrgentBuzz, seq, count); break;
        case Pattern::ACK:             assignPattern(kAck, seq, count); break;
        case Pattern::WAKE_GREET:      assignPattern(kWakeGreet, seq, count); break;
        case Pattern::TEST_5S:         assignPattern(kTest5s, seq, count); break;
        case Pattern::NONE:
        default:
            stop();
            return;
    }

    steps_ = seq;
    stepCount_ = count;
    stepIndex_ = 0;
    active_ = true;
    setDuty(steps_[0].duty);
    stepEndMs_ = nowMs + steps_[0].durationMs;
}

void Haptics::playForPing(pulse_ble::PingCode code, uint32_t nowMs) {
    switch (code) {
        case pulse_ble::PingCode::HEARTBEAT:
            play(Pattern::HEARTBEAT, nowMs);
            break;
        case pulse_ble::PingCode::THINKING_OF_YOU:
            play(Pattern::THINKING_OF_YOU, nowMs);
            break;
        case pulse_ble::PingCode::URGENT_BUZZ:
            play(Pattern::URGENT_BUZZ, nowMs);
            break;
        case pulse_ble::PingCode::ACK:
            play(Pattern::ACK, nowMs);
            break;
        default:
            play(Pattern::TAP_LIGHT, nowMs);
            break;
    }
}

void Haptics::update(uint32_t nowMs) {
    if (!active_ || steps_ == nullptr || stepCount_ == 0) {
        return;
    }

    if (static_cast<int32_t>(nowMs - stepEndMs_) < 0) {
        return;
    }

    ++stepIndex_;
    if (stepIndex_ >= stepCount_) {
        stop();
        return;
    }

    setDuty(steps_[stepIndex_].duty);
    stepEndMs_ = nowMs + steps_[stepIndex_].durationMs;
}

}  // namespace pulse_haptics
