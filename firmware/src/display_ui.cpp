#include "display_ui.h"

#include <Arduino.h>
#include <Wire.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "config.h"

namespace pulse_ui {
namespace {

// Pure blue-zone eye geometry (y=0..15 yellow strip stays clean during normal eyes)
constexpr float kLeftEyeX    = 36.0f;
constexpr float kRightEyeX   = 92.0f;
constexpr float kEyeCenterY  = 40.0f;
constexpr float kBaseRx      = 20.5f;
constexpr float kBaseRy      = 17.5f;
constexpr float kBasePupilR  = 8.4f;
constexpr int16_t kBlueTopY  = 16;

// Tiny 9x8 heart icon for incoming BLE ping in yellow bar
static const uint8_t kMiniHeart[] PROGMEM = {
    0x6C, 0x00,
    0xFE, 0x00,
    0xFE, 0x00,
    0x7C, 0x00,
    0x38, 0x00,
    0x10, 0x00
};

// Tiny 7x9 Bluetooth rune icon
static const uint8_t kBleGlyph[] PROGMEM = {
    0x18,  // ...##...
    0x14,  // ...#.#..
    0x52,  // .#.#..#.
    0x34,  // ..##.#..
    0x18,  // ...##...
    0x34,  // ..##.#..
    0x52,  // .#.#..#.
    0x14,  // ...#.#..
    0x18   // ...##...
};

// Sleek 7-segment bitmasks: bit0=A(top),1=B(TR),2=C(BR),3=D(bot),4=E(BL),5=F(TL),6=G(mid)
constexpr uint8_t kSegMask[10] = {
    0x3F,  // 0
    0x06,  // 1
    0x5B,  // 2
    0x4F,  // 3
    0x66,  // 4
    0x6D,  // 5
    0x7D,  // 6
    0x07,  // 7
    0x7F,  // 8
    0x6F   // 9
};

float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

uint32_t pseudoRand(uint32_t seed) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

}  // namespace

DisplayUI::DisplayUI()
    : display_(pulse_cfg::OLED_WIDTH, pulse_cfg::OLED_HEIGHT, &Wire, -1) {
    currentPose_.left  = {kLeftEyeX,  kEyeCenterY, kBaseRx, kBaseRy, 0.0f, 0.0f, 0.0f, kBasePupilR, 1.0f};
    currentPose_.right = {kRightEyeX, kEyeCenterY, kBaseRx, kBaseRy, 0.0f, 0.0f, 0.0f, kBasePupilR, 1.0f};
    currentPose_.pupilOffsetX = 0.0f;
    currentPose_.pupilOffsetY = 0.0f;
}

bool DisplayUI::begin(uint32_t nowMs) {
    lastFrameMs_ = nowMs;
    moodChangedMs_ = nowMs;
    nextBlinkMs_ = nowMs + 2200;
    nextSaccadeMs_ = nowMs + 1400;
    nextDemoSwitchMs_ = nowMs + 5500;
    lastHealthCheckMs_ = nowMs;
    lastRetryInitMs_ = nowMs;

    return probeAndInitDisplay(nowMs);
}

void DisplayUI::applyContrast() {
    if (!oledReady_ || !awake_) {
        return;
    }
    uint8_t contrast = 0xCF;
    if (dimmed_) {
        contrast = 0x10;
    } else if (lowBattery_ && screenMode_ == ScreenMode::EYES && !transientActive_) {
        contrast = 0x42;  // Noticeably tired / dim look on low battery
    }
    display_.ssd1306_command(SSD1306_SETCONTRAST);
    display_.ssd1306_command(contrast);
}

bool DisplayUI::probeAndInitDisplay(uint32_t nowMs) {
    if (!wireStarted_) {
        delay(25);
        if (!Wire.begin(pulse_cfg::PIN_I2C_SDA, pulse_cfg::PIN_I2C_SCL, 100000)) {
            oledReady_ = false;
            return false;
        }
        Wire.setTimeOut(25);
        wireStarted_ = true;
    } else {
        Wire.setClock(100000);
    }

    uint8_t foundAddr = 0;
    for (const uint8_t candidate : {pulse_cfg::OLED_I2C_ADDR, static_cast<uint8_t>(0x3D)}) {
        Wire.beginTransmission(candidate);
        if (Wire.endTransmission() == 0) {
            foundAddr = candidate;
            break;
        }
    }

    if (foundAddr == 0) {
        oledReady_ = false;
        return false;
    }

    oledAddr_ = foundAddr;

    activeClockHz_ = pulse_cfg::OLED_I2C_CLOCK_HZ;
    Wire.setClock(activeClockHz_);
    Wire.beginTransmission(oledAddr_);
    if (Wire.endTransmission() != 0) {
        activeClockHz_ = 100000;
        Wire.setClock(activeClockHz_);
    }

    if (!display_.begin(SSD1306_SWITCHCAPVCC, oledAddr_, false, false)) {
        if (activeClockHz_ != 100000) {
            activeClockHz_ = 100000;
            Wire.setClock(activeClockHz_);
            oledReady_ = display_.begin(SSD1306_SWITCHCAPVCC, oledAddr_, false, false);
        } else {
            oledReady_ = false;
        }
    } else {
        oledReady_ = true;
    }

    if (oledReady_) {
        if (!awake_) {
            display_.ssd1306_command(SSD1306_DISPLAYOFF);
        } else {
            display_.ssd1306_command(SSD1306_DISPLAYON);
            applyContrast();
            renderEyesScreen(nowMs);
        }
    }

    lastHealthCheckMs_ = nowMs;
    lastRetryInitMs_ = nowMs;
    return oledReady_;
}

bool DisplayUI::checkOledAlive() {
    if (!wireStarted_) {
        return false;
    }
    Wire.beginTransmission(oledAddr_);
    if (Wire.endTransmission() != 0) {
        return false;
    }

    if (awake_) {
        static constexpr uint8_t kRefreshSeq[] = {
            0x00, 0x8D, 0x14, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
            0x20, 0x00, 0xA1, 0xC8, 0xDA, 0x12, 0xA4, 0xA6, 0xAF
        };
        Wire.beginTransmission(oledAddr_);
        Wire.write(kRefreshSeq, sizeof(kRefreshSeq));
        if (Wire.endTransmission() != 0) {
            return false;
        }
        applyContrast();
    }
    return true;
}

void DisplayUI::setScreenMode(ScreenMode mode, uint32_t nowMs) {
    if (screenMode_ == mode) {
        return;
    }
    screenMode_ = mode;
    lastFrameMs_ = nowMs - pulse_cfg::GAME_FRAME_MS;  // Force immediate render next update
    applyContrast();
}

void DisplayUI::setBleConnected(bool connected) {
    bleConnected_ = connected;
}

void DisplayUI::setBatteryState(uint8_t batteryPct, uint16_t batteryMv, bool usbPowered, bool lowBattery) {
    const bool prevLow = lowBattery_;
    batteryPct_ = batteryPct;
    batteryMv_ = batteryMv;
    usbPowered_ = usbPowered;
    lowBattery_ = lowBattery;
    if (prevLow != lowBattery_) {
        applyContrast();
    }
}

void DisplayUI::setClock(const pulse_power::WallClock& clock) {
    clock_ = clock;
}

void DisplayUI::setDeviceLabel(const char* label) {
    if (label && label[0] != '\0') {
        deviceLabel_ = label;
    }
}

void DisplayUI::setHoldProgress(float progress01) {
    holdProgress_ = clampf(progress01, 0.0f, 1.0f);
}

void DisplayUI::setAutoDemo(bool enabled) {
    autoDemo_ = enabled;
}

void DisplayUI::setMood(Mood mood, uint32_t nowMs) {
    if (baseMood_ == mood) {
        return;
    }
    baseMood_ = mood;
    if (!transientActive_) {
        activeMood_ = mood;
        moodChangedMs_ = nowMs;
        nextDemoSwitchMs_ = nowMs + 4200;
    }
}

void DisplayUI::triggerPing(pulse_ble::PingCode code, uint32_t nowMs) {
    awake_ = true;
    dimmed_ = false;
    transientActive_ = true;
    lastPingCode_ = code;
    moodChangedMs_ = nowMs;

    switch (code) {
        case pulse_ble::PingCode::HEARTBEAT:
            activeMood_ = Mood::LOVE;
            transientUntilMs_ = nowMs + 4500;
            break;
        case pulse_ble::PingCode::THINKING_OF_YOU:
            activeMood_ = Mood::HAPPY;
            transientUntilMs_ = nowMs + 4500;
            break;
        case pulse_ble::PingCode::URGENT_BUZZ:
            activeMood_ = Mood::EXCITED;
            transientUntilMs_ = nowMs + 4000;
            break;
        case pulse_ble::PingCode::ACK:
            activeMood_ = Mood::ACK;
            transientUntilMs_ = nowMs + 2800;
            break;
        default:
            activeMood_ = Mood::HAPPY;
            transientUntilMs_ = nowMs + 3200;
            break;
    }

    if (oledReady_) {
        display_.ssd1306_command(SSD1306_DISPLAYON);
        applyContrast();
    }
}

void DisplayUI::setDim(bool dim) {
    if (dimmed_ == dim) {
        return;
    }
    dimmed_ = dim;
    applyContrast();
}

void DisplayUI::displayOff() {
    if (!awake_) {
        return;
    }
    awake_ = false;
    if (oledReady_) {
        display_.ssd1306_command(SSD1306_DISPLAYOFF);
    }
}

void DisplayUI::wake(uint32_t nowMs) {
    const bool wasOff = !awake_;
    awake_ = true;
    dimmed_ = false;
    if (oledReady_) {
        if (wasOff) {
            display_.ssd1306_command(SSD1306_DISPLAYON);
        }
        applyContrast();
    } else {
        probeAndInitDisplay(nowMs);
    }
}

void DisplayUI::update(uint32_t nowMs, const pulse_game::GameDino* dino) {
    if (!oledReady_) {
        if (nowMs - lastRetryInitMs_ >= 1500) {
            lastRetryInitMs_ = nowMs;
            probeAndInitDisplay(nowMs);
        }
        return;
    }

    if (nowMs - lastHealthCheckMs_ >= 1800) {
        lastHealthCheckMs_ = nowMs;
        if (!checkOledAlive()) {
            oledReady_ = false;
            lastRetryInitMs_ = nowMs;
            return;
        }
    }

    if (!awake_) {
        return;
    }

    if (static_cast<int32_t>(nowMs - lastFrameMs_) < static_cast<int32_t>(pulse_cfg::GAME_FRAME_MS)) {
        return;
    }

    const uint32_t dtMs = nowMs - lastFrameMs_;
    lastFrameMs_ = nowMs;
    const float dtSec = clampf(static_cast<float>(dtMs) / 1000.0f, 0.005f, 0.10f);

    if (screenMode_ == ScreenMode::EYES) {
        advanceEyeState(nowMs, dtSec);
        renderEyesScreen(nowMs);
    } else if (screenMode_ == ScreenMode::STATUS) {
        renderStatusScreen(nowMs);
    } else if (screenMode_ == ScreenMode::DINO && dino != nullptr) {
        display_.clearDisplay();
        dino->render(display_, nowMs, holdProgress_);
        display_.display();
    }
}

void DisplayUI::advanceEyeState(uint32_t nowMs, float dtSec) {
    if (transientActive_ && static_cast<int32_t>(nowMs - transientUntilMs_) >= 0) {
        transientActive_ = false;
        activeMood_ = baseMood_;
        moodChangedMs_ = nowMs;
        nextDemoSwitchMs_ = nowMs + 4500;
        applyContrast();
    }

    // Emotional cadence only runs when actively happy/calm (never overrides SAD / LETHARGIC / SLEEPY)
    const bool allowPlayfulCycle =
        autoDemo_ &&
        !transientActive_ &&
        (baseMood_ == Mood::HAPPY || baseMood_ == Mood::IDLE);

    if (allowPlayfulCycle && static_cast<int32_t>(nowMs - nextDemoSwitchMs_) >= 0) {
        if (baseMood_ == Mood::HAPPY) {
            // Holding / recently interacted: mostly warm smiling, playful winks & love
            static constexpr Mood kHappySequence[] = {
                Mood::HAPPY,
                Mood::HAPPY,
                Mood::WINK,
                Mood::HAPPY,
                Mood::LOVE,
                Mood::CURIOUS
            };
            demoIndex_ = (demoIndex_ + 1) % (sizeof(kHappySequence) / sizeof(kHappySequence[0]));
            activeMood_ = kHappySequence[demoIndex_];
        } else {
            // Calm living idle expressions
            static constexpr Mood kIdleSequence[] = {
                Mood::IDLE,
                Mood::CURIOUS,
                Mood::IDLE,
                Mood::HAPPY,
                Mood::WINK,
                Mood::IDLE
            };
            demoIndex_ = (demoIndex_ + 1) % (sizeof(kIdleSequence) / sizeof(kIdleSequence[0]));
            activeMood_ = kIdleSequence[demoIndex_];
        }
        moodChangedMs_ = nowMs;
        const uint32_t holdMs = (activeMood_ == Mood::WINK) ? 1800 : 4200;
        nextDemoSwitchMs_ = nowMs + holdMs;
    } else if (!allowPlayfulCycle && !transientActive_ && activeMood_ != baseMood_) {
        activeMood_ = baseMood_;
        moodChangedMs_ = nowMs;
    }

    // Realistic blink physics (sluggish when lethargic/sleepy/sad)
    if (!blinking_ && static_cast<int32_t>(nowMs - nextBlinkMs_) >= 0) {
        blinking_ = true;
        blinkStartMs_ = nowMs;
        if (!doubleBlinkQueued_ && (activeMood_ == Mood::IDLE || activeMood_ == Mood::HAPPY) &&
            (pseudoRand(nowMs) % 4) == 0) {
            doubleBlinkQueued_ = true;
        }
    }
    if (blinking_) {
        const uint32_t blinkDurMs = (activeMood_ == Mood::LETHARGIC) ? 520 :
                                    (activeMood_ == Mood::SLEEPY || activeMood_ == Mood::SAD) ? 380 : 230;
        if (nowMs - blinkStartMs_ >= blinkDurMs) {
            blinking_ = false;
            if (doubleBlinkQueued_) {
                doubleBlinkQueued_ = false;
                nextBlinkMs_ = nowMs + 180;
            } else {
                const uint32_t jitter = pseudoRand(nowMs ^ 0x5A3CU) % 2800;
                const uint32_t baseGap = (activeMood_ == Mood::LETHARGIC) ? 2100 :
                                         (activeMood_ == Mood::SLEEPY) ? 1900 : 2700;
                nextBlinkMs_ = nowMs + baseGap + jitter;
            }
        }
    }

    // Ballistic gaze saccades
    if (static_cast<int32_t>(nowMs - nextSaccadeMs_) >= 0) {
        const uint32_t r = pseudoRand(nowMs * 2654435761UL);
        if (activeMood_ == Mood::IDLE || activeMood_ == Mood::HAPPY) {
            const int8_t sx = static_cast<int8_t>((r % 7) - 3);
            const int8_t sy = static_cast<int8_t>(((r >> 5) % 5) - 2);
            if ((r % 3) == 0) {
                gazeTargetX_ = 0.0f;
                gazeTargetY_ = 0.0f;
            } else {
                gazeTargetX_ = static_cast<float>(sx) * 1.85f;
                gazeTargetY_ = static_cast<float>(sy) * 1.05f;
            }
            nextSaccadeMs_ = nowMs + 1500 + (r % 2100);
        } else if (activeMood_ == Mood::CURIOUS) {
            gazeTargetX_ = ((r & 1U) != 0) ? 4.8f : -4.8f;
            gazeTargetY_ = -1.2f;
            nextSaccadeMs_ = nowMs + 2100;
        } else if (activeMood_ == Mood::SAD) {
            gazeTargetX_ = (((r % 3) == 0) ? 0.0f : (((r & 1U) != 0) ? 1.8f : -1.8f));
            gazeTargetY_ = 2.4f;
            nextSaccadeMs_ = nowMs + 2800 + (r % 1600);
        } else if (activeMood_ == Mood::LETHARGIC || activeMood_ == Mood::SLEEPY) {
            gazeTargetX_ = 0.0f;
            gazeTargetY_ = 2.6f;
            nextSaccadeMs_ = nowMs + 3200;
        } else if (activeMood_ == Mood::EXCITED) {
            const int8_t sx = static_cast<int8_t>((r % 3) - 1);
            gazeTargetX_ = static_cast<float>(sx) * 3.5f;
            gazeTargetY_ = -1.0f;
            nextSaccadeMs_ = nowMs + 650;
        } else {
            gazeTargetX_ = 0.0f;
            gazeTargetY_ = 0.0f;
            nextSaccadeMs_ = nowMs + 1600;
        }
    }

    const float gazeRate = (activeMood_ == Mood::LETHARGIC || activeMood_ == Mood::SAD) ? 4.5f : 11.0f;
    const float gazeLerp = 1.0f - std::exp(-gazeRate * dtSec);
    gazeX_ = lerpf(gazeX_, gazeTargetX_, gazeLerp);
    gazeY_ = lerpf(gazeY_, gazeTargetY_, gazeLerp);

    const FacePose target = computeTargetPose(nowMs);
    const float lidSpeed = blinking_ ? ((activeMood_ == Mood::LETHARGIC) ? 18.0f : 34.0f) : 10.5f;
    const float bodySpeed = (activeMood_ == Mood::LETHARGIC) ? 5.5f : 12.0f;
    const float tLid = 1.0f - std::exp(-lidSpeed * dtSec);
    const float tBody = 1.0f - std::exp(-bodySpeed * dtSec);

    auto lerpEye = [&](EyeState& cur, const EyeState& dst) {
        cur.cx         = lerpf(cur.cx, dst.cx, tBody);
        cur.cy         = lerpf(cur.cy, dst.cy, tBody);
        cur.rx         = lerpf(cur.rx, dst.rx, tBody);
        cur.ry         = lerpf(cur.ry, dst.ry, tBody);
        cur.topLid     = lerpf(cur.topLid, dst.topLid, tLid);
        cur.bottomLid  = lerpf(cur.bottomLid, dst.bottomLid, tLid);
        cur.tilt       = lerpf(cur.tilt, dst.tilt, tBody);
        cur.pupilR     = lerpf(cur.pupilR, dst.pupilR, tBody);
        cur.glintScale = lerpf(cur.glintScale, dst.glintScale, tBody);
    };

    lerpEye(currentPose_.left, target.left);
    lerpEye(currentPose_.right, target.right);
    currentPose_.pupilOffsetX = lerpf(currentPose_.pupilOffsetX, target.pupilOffsetX, tBody);
    currentPose_.pupilOffsetY = lerpf(currentPose_.pupilOffsetY, target.pupilOffsetY, tBody);
}

DisplayUI::FacePose DisplayUI::computeTargetPose(uint32_t nowMs) const {
    const float phaseSec = static_cast<float>(nowMs - moodChangedMs_) / 1000.0f;

    const float socketX = gazeX_ * 0.42f;
    const float socketY = gazeY_ * 0.35f;

    const float gazeUpperDroop = clampf(gazeY_ * 0.055f, 0.0f, 0.16f);
    const float gazeLowerLift  = clampf(-gazeY_ * 0.035f, 0.0f, 0.10f);

    FacePose p;
    p.left  = {kLeftEyeX  + socketX, kEyeCenterY + socketY, kBaseRx, kBaseRy, gazeUpperDroop, gazeLowerLift, 0.0f, kBasePupilR, 1.0f};
    p.right = {kRightEyeX + socketX, kEyeCenterY + socketY, kBaseRx, kBaseRy, gazeUpperDroop, gazeLowerLift, 0.0f, kBasePupilR, 1.0f};
    p.pupilOffsetX = clampf(gazeX_ * 1.45f, -7.8f, 7.8f);
    p.pupilOffsetY = clampf(gazeY_ * 1.25f, -4.5f, 4.5f);

    switch (activeMood_) {
        case Mood::IDLE: {
            const float breath = std::sin(phaseSec * 1.9f) * 0.45f;
            p.left.cy  += breath;
            p.right.cy += breath;
            break;
        }
        case Mood::HAPPY: {
            const float lift = -std::sin(phaseSec * 3.6f) * 0.7f - 0.6f;
            p.left.cy  += lift;
            p.right.cy += lift;
            p.left.rx  = kBaseRx + 1.2f;
            p.right.rx = kBaseRx + 1.2f;
            p.left.bottomLid  = 0.56f;
            p.right.bottomLid = 0.56f;
            p.left.topLid     = 0.04f;
            p.right.topLid    = 0.04f;
            p.left.pupilR     = 9.0f;
            p.right.pupilR    = 9.0f;
            p.left.glintScale = 1.15f;
            p.right.glintScale = 1.15f;
            break;
        }
        case Mood::LOVE: {
            const float beat = std::fmod(phaseSec, 1.05f);
            float pulse = 0.0f;
            if (beat < 0.16f) {
                pulse = std::sin((beat / 0.16f) * 3.14159f);
            } else if (beat > 0.23f && beat < 0.39f) {
                pulse = std::sin(((beat - 0.23f) / 0.16f) * 3.14159f) * 0.65f;
            }
            p.left.ry  = kBaseRy + 0.8f + pulse * 0.8f;
            p.right.ry = kBaseRy + 0.8f + pulse * 0.8f;
            p.left.bottomLid  = 0.26f + pulse * 0.06f;
            p.right.bottomLid = 0.26f + pulse * 0.06f;
            p.left.tilt       = -0.22f;
            p.right.tilt      = -0.22f;
            p.left.pupilR     = 10.4f + pulse * 0.8f;
            p.right.pupilR    = 10.4f + pulse * 0.8f;
            p.left.glintScale  = 1.22f + pulse * 0.18f;
            p.right.glintScale = 1.22f + pulse * 0.18f;
            break;
        }
        case Mood::CURIOUS: {
            p.left.ry      = kBaseRy + 1.5f;
            p.left.topLid  = 0.0f;
            p.left.pupilR  = 9.6f;

            p.right.ry        = kBaseRy - 1.2f;
            p.right.topLid    = 0.24f;
            p.right.bottomLid = 0.16f;
            p.right.tilt      = -0.25f;
            p.right.pupilR    = 9.2f;
            break;
        }
        case Mood::WINK: {
            p.left.bottomLid  = 0.32f;
            p.left.pupilR     = 9.2f;
            p.left.glintScale = 1.15f;

            p.right.topLid    = 0.72f;
            p.right.bottomLid = 0.62f;
            break;
        }
        case Mood::SLEEPY: {
            const float drift = std::sin(phaseSec * 1.1f) * 0.8f;
            p.left.cy  += 1.6f + drift;
            p.right.cy += 1.6f + drift;
            p.left.topLid  = 0.52f;
            p.right.topLid = 0.52f;
            p.left.tilt    = -0.22f;
            p.right.tilt   = -0.22f;
            p.left.pupilR  = 7.8f;
            p.right.pupilR = 7.8f;
            break;
        }
        case Mood::SAD: {
            // Lonely puppy-dog drooping outer lids + slow sighing breath + glistening eyes
            const float sigh = std::sin(phaseSec * 1.2f) * 0.75f;
            p.left.cy  += 1.5f + sigh;
            p.right.cy += 1.5f + sigh;
            p.left.ry  = kBaseRy - 0.8f;
            p.right.ry = kBaseRy - 0.8f;
            p.left.topLid     = 0.34f;
            p.right.topLid    = 0.34f;
            p.left.bottomLid  = 0.18f;
            p.right.bottomLid = 0.18f;
            p.left.tilt       = -0.62f;  // Outer corners droop down
            p.right.tilt      = -0.62f;
            p.left.pupilR     = 9.2f;
            p.right.pupilR    = 9.2f;
            p.left.glintScale  = 0.88f;
            p.right.glintScale = 0.88f;
            break;
        }
        case Mood::LETHARGIC: {
            // Exhausted low-battery eyes: heavy sad half-closed lids, slow heavy droop
            const float droop = std::sin(phaseSec * 0.75f) * 1.1f;
            p.left.cy  += 2.4f + droop;
            p.right.cy += 2.4f + droop;
            p.left.ry  = kBaseRy - 1.5f;
            p.right.ry = kBaseRy - 1.5f;
            p.left.topLid     = 0.58f;
            p.right.topLid    = 0.58f;
            p.left.bottomLid  = 0.12f;
            p.right.bottomLid = 0.12f;
            p.left.tilt       = -0.52f;
            p.right.tilt      = -0.52f;
            p.left.pupilR     = 7.6f;
            p.right.pupilR    = 7.6f;
            p.left.glintScale  = 0.65f;
            p.right.glintScale = 0.65f;
            break;
        }
        case Mood::EXCITED: {
            p.left.rx      = kBaseRx + 1.0f;
            p.right.rx     = kBaseRx + 1.0f;
            p.left.ry      = kBaseRy + 2.0f;
            p.right.ry     = kBaseRy + 2.0f;
            p.left.topLid  = 0.0f;
            p.right.topLid = 0.0f;
            p.left.tilt    = 0.22f;
            p.right.tilt   = 0.22f;
            p.left.pupilR  = 7.2f;
            p.right.pupilR = 7.2f;
            p.left.glintScale  = 1.12f;
            p.right.glintScale = 1.12f;
            break;
        }
        case Mood::ACK: {
            p.left.bottomLid  = 0.68f;
            p.right.bottomLid = 0.68f;
            p.left.topLid     = 0.10f;
            p.right.topLid    = 0.10f;
            break;
        }
    }

    if (blinking_ && activeMood_ != Mood::WINK && activeMood_ != Mood::ACK) {
        const uint32_t elapsed = nowMs - blinkStartMs_;
        const uint32_t total = (activeMood_ == Mood::LETHARGIC) ? 520 :
                               (activeMood_ == Mood::SLEEPY || activeMood_ == Mood::SAD) ? 380 : 230;
        const uint32_t closeMs = total / 4;
        const uint32_t holdMs  = (total * 5) / 12;

        float blinkAmt = 0.0f;
        if (elapsed < closeMs) {
            blinkAmt = static_cast<float>(elapsed) / static_cast<float>(closeMs);
        } else if (elapsed < holdMs) {
            blinkAmt = 1.0f;
        } else {
            const float openFrac = static_cast<float>(elapsed - holdMs) / static_cast<float>(total - holdMs);
            blinkAmt = clampf(1.0f - openFrac, 0.0f, 1.0f);
        }

        p.left.topLid     = std::max(p.left.topLid, blinkAmt * 0.98f);
        p.right.topLid    = std::max(p.right.topLid, blinkAmt * 0.98f);
        p.left.bottomLid  = std::max(p.left.bottomLid, blinkAmt * 0.28f);
        p.right.bottomLid = std::max(p.right.bottomLid, blinkAmt * 0.28f);
    }

    return p;
}

void DisplayUI::drawHoldBarYellow(const char* label) {
    display_.setTextSize(1);
    display_.setTextColor(SSD1306_WHITE);
    display_.setCursor(2, 1);
    display_.print(label);
    display_.drawRoundRect(2, 10, 124, 5, 2, SSD1306_WHITE);
    const int16_t fillW = static_cast<int16_t>(holdProgress_ * 120.0f);
    if (fillW > 0) {
        display_.fillRect(4, 12, fillW, 1, SSD1306_WHITE);
    }
}

void DisplayUI::drawBleIcon(int16_t x, int16_t y, bool connected, uint32_t nowMs) {
    display_.drawBitmap(x, y, kBleGlyph, 7, 9, SSD1306_WHITE);
    if (connected) {
        display_.fillCircle(x + 10, y + 4, 2, SSD1306_WHITE);
    } else if (((nowMs / 650) & 1U) == 0U) {
        display_.drawCircle(x + 10, y + 4, 1, SSD1306_WHITE);
    }
}

void DisplayUI::drawBatteryIcon(int16_t x, int16_t y, uint8_t pct, bool usbPowered) {
    // 20x10 rounded battery shell + 2x4 positive terminal nub
    display_.drawRoundRect(x, y, 20, 10, 2, SSD1306_WHITE);
    display_.fillRect(x + 20, y + 3, 2, 4, SSD1306_WHITE);

    if (usbPowered) {
        // Crisp lightning bolt inside battery shell
        display_.drawLine(x + 11, y + 2, x + 7, y + 5, SSD1306_WHITE);
        display_.drawFastHLine(x + 7, y + 5, 6, SSD1306_WHITE);
        display_.drawLine(x + 12, y + 5, x + 8, y + 8, SSD1306_WHITE);
        return;
    }

    if (pct <= 100) {
        const int16_t fillW = static_cast<int16_t>((static_cast<uint32_t>(pct) * 16UL + 50UL) / 100UL);
        if (fillW > 0) {
            display_.fillRect(x + 2, y + 2, fillW, 6, SSD1306_WHITE);
        }
    }
}

void DisplayUI::drawBigDigit(int16_t x, int16_t y, uint8_t digit) {
    if (digit > 9) {
        return;
    }
    const uint8_t m = kSegMask[digit];
    // 16 x 26 px sleek rounded-segment commercial digit (3 px stroke)
    if (m & 0x01) display_.fillRoundRect(x + 2,  y,      12, 3, 1, SSD1306_WHITE);  // A (top)
    if (m & 0x02) display_.fillRoundRect(x + 13, y + 2,  3, 10, 1, SSD1306_WHITE);  // B (top-right)
    if (m & 0x04) display_.fillRoundRect(x + 13, y + 14, 3, 10, 1, SSD1306_WHITE);  // C (bot-right)
    if (m & 0x08) display_.fillRoundRect(x + 2,  y + 23, 12, 3, 1, SSD1306_WHITE);  // D (bottom)
    if (m & 0x10) display_.fillRoundRect(x,      y + 14, 3, 10, 1, SSD1306_WHITE);  // E (bot-left)
    if (m & 0x20) display_.fillRoundRect(x,      y + 2,  3, 10, 1, SSD1306_WHITE);  // F (top-left)
    if (m & 0x40) display_.fillRoundRect(x + 2,  y + 11, 12, 3, 1, SSD1306_WHITE);  // G (middle)
}

void DisplayUI::renderEyesScreen(uint32_t nowMs) {
    display_.clearDisplay();

    // Yellow strip stays 100% pure/clean EXCEPT subtle commercial micro-cues
    if (holdProgress_ > 0.12f) {
        drawHoldBarYellow("HOLD -> DINO GAME");
    } else {
        if (transientActive_) {
            // Subtle centered heart/alert badge during incoming BLE ping
            display_.drawBitmap(60, 5, kMiniHeart, 9, 6, SSD1306_WHITE);
        }
        if (lowBattery_ && (((nowMs / 800) & 1U) == 0U)) {
            drawBatteryIcon(103, 3, batteryPct_, false);
        }
    }

    drawRealisticEye(currentPose_.left,  currentPose_.pupilOffsetX, currentPose_.pupilOffsetY, true);
    drawRealisticEye(currentPose_.right, currentPose_.pupilOffsetX, currentPose_.pupilOffsetY, false);
    display_.display();
}

void DisplayUI::renderStatusScreen(uint32_t nowMs) {
    display_.clearDisplay();
    display_.setTextSize(1);
    display_.setTextColor(SSD1306_WHITE);

    // =========================================================================
    // YELLOW TOP BAR (y = 0..15): BLE Status + Graphical Battery + %
    // =========================================================================
    if (holdProgress_ > 0.12f) {
        drawHoldBarYellow("HOLD -> DINO GAME");
    } else {
        drawBleIcon(2, 3, bleConnected_, nowMs);
        display_.setCursor(16, 4);
        display_.print(bleConnected_ ? "LINK" : "BLE");

        char batText[8];
        if (usbPowered_) {
            std::snprintf(batText, sizeof(batText), "USB");
        } else if (batteryPct_ <= 100) {
            std::snprintf(batText, sizeof(batText), "%u%%", batteryPct_);
        } else {
            std::snprintf(batText, sizeof(batText), "--%%");
        }

        const int16_t textW = static_cast<int16_t>(std::strlen(batText)) * 6;
        const int16_t iconX = 124 - textW - 25;
        drawBatteryIcon(iconX, 3, batteryPct_, usbPowered_);
        display_.setCursor(iconX + 25, 4);
        display_.print(batText);
    }

    // =========================================================================
    // BLUE MAIN ZONE (y = 16..63): Sleek Digital Clock (HH:MM) + Footer
    // =========================================================================
    uint8_t h12 = clock_.hour24 % 12;
    if (h12 == 0) {
        h12 = 12;
    }
    const bool isPm = (clock_.hour24 >= 12);

    const int16_t digitY = 20;
    if (h12 >= 10) {
        drawBigDigit(11, digitY, h12 / 10);
    }
    drawBigDigit(30, digitY, h12 % 10);

    // Smooth blinking colon
    if (((nowMs / 500) & 1U) == 0U) {
        display_.fillRoundRect(51, digitY + 6,  3, 4, 1, SSD1306_WHITE);
        display_.fillRoundRect(51, digitY + 16, 3, 4, 1, SSD1306_WHITE);
    }

    drawBigDigit(59, digitY, clock_.minute / 10);
    drawBigDigit(78, digitY, clock_.minute % 10);

    // Crisp AM/PM + seconds stack on the right
    display_.setCursor(100, 23);
    display_.print(isPm ? "PM" : "AM");
    char secBuf[6];
    std::snprintf(secBuf, sizeof(secBuf), ":%02u", clock_.second);
    display_.setCursor(99, 36);
    display_.print(secBuf);

    // Thin divider rule
    display_.drawFastHLine(6, 50, 116, SSD1306_WHITE);

    // Bottom footer: Voltage (left) | Page Dots o * o (center) | Low/Sync hint (right)
    char vBuf[10];
    if (batteryMv_ >= pulse_cfg::BAT_MIN_VALID_MV) {
        std::snprintf(vBuf, sizeof(vBuf), "%u.%02uV", batteryMv_ / 1000, (batteryMv_ % 1000) / 10);
    } else {
        std::snprintf(vBuf, sizeof(vBuf), "--.-V");
    }
    display_.setCursor(4, 54);
    display_.print(vBuf);

    // Page indicator dots (Page 2 of 3)
    display_.drawCircle(56, 58, 2, SSD1306_WHITE);
    display_.fillCircle(64, 58, 2, SSD1306_WHITE);
    display_.drawCircle(72, 58, 2, SSD1306_WHITE);

    display_.setCursor(92, 54);
    if (lowBattery_) {
        display_.print("LOW!");
    } else if (usbPowered_) {
        display_.print("CHRG");
    } else {
        display_.print("OK");
    }

    display_.display();
}

void DisplayUI::drawRealisticEye(const EyeState& e, float pupilOffX, float pupilOffY, bool isLeft) {
    const int16_t xMin = std::max<int16_t>(0, static_cast<int16_t>(std::floor(e.cx - e.rx)) - 1);
    const int16_t xMax = std::min<int16_t>(pulse_cfg::OLED_WIDTH - 1, static_cast<int16_t>(std::ceil(e.cx + e.rx)) + 1);
    const int16_t yMin = std::max<int16_t>(kBlueTopY, static_cast<int16_t>(std::floor(e.cy - e.ry)) - 1);
    const int16_t yMax = std::min<int16_t>(pulse_cfg::OLED_HEIGHT - 1, static_cast<int16_t>(std::ceil(e.cy + e.ry)) + 1);

    const float invRx = 1.0f / std::max(e.rx, 1.0f);
    const float invRy = 1.0f / std::max(e.ry, 1.0f);

    const float pcx = e.cx + pupilOffX;
    const float pcy = e.cy + pupilOffY;
    const float pupilR2 = e.pupilR * e.pupilR;

    const float g1x = pcx - e.pupilR * 0.35f;
    const float g1y = pcy - e.pupilR * 0.36f;
    const float g1r = 2.65f * e.glintScale;
    const float g1r2 = g1r * g1r;

    const float g2x = pcx + e.pupilR * 0.36f;
    const float g2y = pcy + e.pupilR * 0.34f;
    const float g2r = 1.20f * e.glintScale;
    const float g2r2 = g2r * g2r;

    const float topBase  = -1.08f + e.topLid * 1.98f;
    const float topArchK = 0.20f * (1.0f - e.topLid * 0.60f);
    const float botBase  = 1.08f - e.bottomLid * 1.38f;
    const float botArchK = 0.42f * e.bottomLid;
    const float tiltK    = e.tilt * (isLeft ? 0.34f : -0.34f);
    const bool smileClosed = (e.bottomLid > 0.35f);

    for (int16_t px = xMin; px <= xMax; ++px) {
        const float nx = (static_cast<float>(px) - e.cx) * invRx;
        const float u = nx * nx;
        if (u > 1.05f) {
            continue;
        }

        const float arch = std::max(0.0f, 1.0f - u);
        const float topEdge = topBase + tiltK * nx - arch * topArchK;
        const float botEdge = botBase - arch * botArchK;
        const bool closedCol = (topEdge >= botEdge);
        const float meetY = 0.5f * (topEdge + botEdge) + (smileClosed ? (-arch * 0.22f) : (arch * 0.05f));

        const float dxP = static_cast<float>(px) - pcx;
        const float dxP2 = dxP * dxP;
        const float dxG1 = static_cast<float>(px) - g1x;
        const float dxG12 = dxG1 * dxG1;
        const float dxG2 = static_cast<float>(px) - g2x;
        const float dxG22 = dxG2 * dxG2;

        for (int16_t py = yMin; py <= yMax; ++py) {
            const float ny = (static_cast<float>(py) - e.cy) * invRy;
            const float v = ny * ny;
            const float squircle = 0.72f * (u + v) + 0.28f * (u * u + v * v);
            if (squircle > 1.0f) {
                continue;
            }

            if (closedCol) {
                if (std::fabs(ny - meetY) <= 0.11f) {
                    display_.drawPixel(px, py, SSD1306_WHITE);
                }
                continue;
            }

            if (ny < topEdge || ny > botEdge) {
                continue;
            }

            const float dyP = static_cast<float>(py) - pcy;
            if ((dxP2 + dyP * dyP) <= pupilR2) {
                const float dyG1 = static_cast<float>(py) - g1y;
                const float dyG2 = static_cast<float>(py) - g2y;
                if ((dxG12 + dyG1 * dyG1) <= g1r2 || (dxG22 + dyG2 * dyG2) <= g2r2) {
                    display_.drawPixel(px, py, SSD1306_WHITE);
                }
                continue;
            }

            display_.drawPixel(px, py, SSD1306_WHITE);
        }
    }
}

}  // namespace pulse_ui
