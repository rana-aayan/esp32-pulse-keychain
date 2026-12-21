#pragma once

#include <Adafruit_SSD1306.h>
#include <cstdint>

#include "ble_protocol.h"
#include "game_dino.h"
#include "power_mgr.h"

namespace pulse_ui {

enum class ScreenMode : uint8_t {
    EYES = 0,    ///< Default expressive eyes screen
    STATUS,      ///< Commercial clock + battery % + BLE status page
    DINO         ///< Chrome Dino Runner (lobby / playing / game over)
};

/// Expressive eye moods rendered full-face on the SSD1306 OLED.
enum class Mood : uint8_t {
    IDLE = 0,       ///< Calm, realistic living eyes with smooth saccades & blinks
    HAPPY,          ///< Warm Duchenne smile (holding / just interacted)
    LOVE,           ///< Affectionate dilated pupils with warm lub-dub pulse
    CURIOUS,        ///< Subtle asymmetric inquisitive gaze & pupil dilation
    WINK,           ///< Smooth single-eye curved wink + warm smile cheek
    SLEEPY,         ///< Heavy curved upper eyelids with slow drowsy blink
    EXCITED,        ///< Wide attentive alert gaze (Urgent Buzz)
    ACK,            ///< Crisp, warm confirmation smile-blink
    SAD,            ///< Lonely drooping outer lids & glistening downward gaze
    LETHARGIC       ///< Exhausted low-battery eyes (slow heavy blinks, dim look)
};

/// Commercial-grade non-blocking 30 FPS SSD1306 OLED UI engine.
/// Owns the single I2C SSD1306 instance and renders Eyes, Status, and Dino screens.
class DisplayUI {
public:
    DisplayUI();

    bool begin(uint32_t nowMs);

    /// Advance animation / render active screen at ~30 FPS.
    void update(uint32_t nowMs, const pulse_game::GameDino* dino = nullptr);

    /// Screen & state setters
    void setScreenMode(ScreenMode mode, uint32_t nowMs);
    ScreenMode screenMode() const { return screenMode_; }

    void setBleConnected(bool connected);
    void setBatteryState(uint8_t batteryPct, uint16_t batteryMv, bool usbPowered, bool lowBattery);
    void setClock(const pulse_power::WallClock& clock);
    void setDeviceLabel(const char* label);
    void setHoldProgress(float progress01);

    void setAutoDemo(bool enabled);
    void setMood(Mood mood, uint32_t nowMs);
    void triggerPing(pulse_ble::PingCode code, uint32_t nowMs);

    /// Power / contrast control
    void setDim(bool dim);
    void displayOff();
    void wake(uint32_t nowMs);

    /// Diagnostic accessors
    bool isReady() const { return oledReady_; }
    bool isAwake() const { return awake_; }
    uint8_t i2cAddress() const { return oledAddr_; }
    uint32_t i2cClockHz() const { return activeClockHz_; }
    Mood currentMood() const { return activeMood_; }
    Adafruit_SSD1306& rawDisplay() { return display_; }

private:
    struct EyeState {
        float cx;
        float cy;
        float rx;
        float ry;
        float topLid;
        float bottomLid;
        float tilt;
        float pupilR;
        float glintScale;
    };

    struct FacePose {
        EyeState left;
        EyeState right;
        float pupilOffsetX;
        float pupilOffsetY;
    };

    bool probeAndInitDisplay(uint32_t nowMs);
    bool checkOledAlive();
    void applyContrast();

    void advanceEyeState(uint32_t nowMs, float dtSec);
    FacePose computeTargetPose(uint32_t nowMs) const;

    void renderEyesScreen(uint32_t nowMs);
    void renderStatusScreen(uint32_t nowMs);
    void drawRealisticEye(const EyeState& e, float pupilOffX, float pupilOffY, bool isLeft);
    void drawBigDigit(int16_t x, int16_t y, uint8_t digit);
    void drawBatteryIcon(int16_t x, int16_t y, uint8_t pct, bool usbPowered);
    void drawBleIcon(int16_t x, int16_t y, bool connected, uint32_t nowMs);
    void drawHoldBarYellow(const char* label);

    Adafruit_SSD1306 display_;
    bool wireStarted_ = false;
    bool oledReady_ = false;
    bool awake_ = true;
    bool dimmed_ = false;
    bool autoDemo_ = true;

    ScreenMode screenMode_ = ScreenMode::EYES;
    bool bleConnected_ = false;
    uint8_t batteryPct_ = pulse_ble::BATTERY_UNKNOWN;
    uint16_t batteryMv_ = 0;
    bool usbPowered_ = false;
    bool lowBattery_ = false;
    pulse_power::WallClock clock_ = {12, 0, 0, false};
    float holdProgress_ = 0.0f;

    uint8_t oledAddr_ = 0x3C;
    uint32_t activeClockHz_ = 400000;
    const char* deviceLabel_ = "PulseKey";

    Mood baseMood_ = Mood::HAPPY;
    Mood activeMood_ = Mood::HAPPY;
    bool transientActive_ = false;
    uint32_t transientUntilMs_ = 0;
    pulse_ble::PingCode lastPingCode_ = pulse_ble::PingCode::HEARTBEAT;

    uint32_t lastFrameMs_ = 0;
    uint32_t lastHealthCheckMs_ = 0;
    uint32_t lastRetryInitMs_ = 0;
    uint32_t moodChangedMs_ = 0;
    uint32_t nextDemoSwitchMs_ = 0;
    uint8_t demoIndex_ = 0;

    bool blinking_ = false;
    bool doubleBlinkQueued_ = false;
    uint32_t nextBlinkMs_ = 0;
    uint32_t blinkStartMs_ = 0;

    uint32_t nextSaccadeMs_ = 0;
    float gazeX_ = 0.0f;
    float gazeY_ = 0.0f;
    float gazeTargetX_ = 0.0f;
    float gazeTargetY_ = 0.0f;

    FacePose currentPose_;
};

}  // namespace pulse_ui
