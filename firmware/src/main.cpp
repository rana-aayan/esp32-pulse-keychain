#include <Arduino.h>
#include <cstdio>
#include <cstring>

#include "ble_link.h"
#include "ble_protocol.h"
#include "config.h"
#include "display_ui.h"
#include "game_dino.h"
#include "haptics.h"
#include "power_mgr.h"

namespace {

pulse_ui::DisplayUI g_display;
pulse_game::GameDino g_dino;
pulse_haptics::Haptics g_haptics;
pulse_ble_link::BleLink g_ble;
pulse_power::PowerMgr g_power;

// Page & button state machine
uint32_t g_pageEnteredMs = 0;
uint32_t g_lastDinoStepMs = 0;
uint32_t g_lastBatBleSyncMs = 0;
uint32_t g_lastHeartbeatMs = 0;

// Non-blocking debounced button state
int g_btnRawLast = HIGH;
int g_btnStable = HIGH;
uint32_t g_btnEdgeMs = 0;
uint32_t g_btnDownMs = 0;
bool g_btnLongFired = false;
bool g_btnConsumeWake = false;
bool g_pendingSingleTap = false;
uint32_t g_pendingSingleTapAtMs = 0;
uint32_t g_btnPressCount = 0;

// Non-blocking serial line buffer for CLI & clock sync
char g_serialLine[64] = {};
uint8_t g_serialLen = 0;

const char* screenModeName(pulse_ui::ScreenMode m) {
    switch (m) {
        case pulse_ui::ScreenMode::EYES:   return "EYES";
        case pulse_ui::ScreenMode::STATUS: return "STATUS";
        case pulse_ui::ScreenMode::DINO:   return "DINO";
        default:                           return "?";
    }
}

const char* idleStageName(pulse_power::IdleStage s) {
    switch (s) {
        case pulse_power::IdleStage::ACTIVE_HAPPY:     return "ACTIVE_HAPPY";
        case pulse_power::IdleStage::CALM_IDLE:        return "CALM_IDLE";
        case pulse_power::IdleStage::LONELY_SAD:       return "LONELY_SAD";
        case pulse_power::IdleStage::SLEEPY_DIM:       return "SLEEPY_DIM";
        case pulse_power::IdleStage::OLED_OFF:         return "OLED_OFF";
        case pulse_power::IdleStage::DEEP_SLEEP_READY: return "DEEP_SLEEP";
        default:                                       return "?";
    }
}

void goToScreen(pulse_ui::ScreenMode mode, uint32_t nowMs) {
    g_display.setScreenMode(mode, nowMs);
    g_pageEnteredMs = nowMs;
    if (mode == pulse_ui::ScreenMode::DINO && !g_dino.isPlaying()) {
        g_dino.enterLobby(nowMs);
    }
}

void launchDinoGame(uint32_t nowMs) {
    g_dino.startRun(nowMs);
    g_lastDinoStepMs = nowMs;
    g_display.setScreenMode(pulse_ui::ScreenMode::DINO, nowMs);
    g_display.setHoldProgress(0.0f);
    g_pageEnteredMs = nowMs;
    g_haptics.play(pulse_haptics::Pattern::LAUNCH_BUZZ, nowMs);
    Serial.printf("[DINO] Run started (HI=%lu)\n", static_cast<unsigned long>(g_dino.highScore()));
}

void exitDinoToEyes(uint32_t nowMs) {
    g_dino.enterLobby(nowMs);
    g_display.setHoldProgress(0.0f);
    goToScreen(pulse_ui::ScreenMode::EYES, nowMs);
    g_display.setMood(pulse_ui::Mood::HAPPY, nowMs);
    g_haptics.play(pulse_haptics::Pattern::PAGE_TICK, nowMs);
    Serial.println("[DINO] Exited to EYES");
}

void executeSingleTapAction(uint32_t nowMs) {
    const auto mode = g_display.screenMode();
    if (mode == pulse_ui::ScreenMode::EYES) {
        goToScreen(pulse_ui::ScreenMode::STATUS, nowMs);
        g_haptics.play(pulse_haptics::Pattern::PAGE_TICK, nowMs);
    } else if (mode == pulse_ui::ScreenMode::STATUS) {
        g_dino.enterLobby(nowMs);
        goToScreen(pulse_ui::ScreenMode::DINO, nowMs);
        g_haptics.play(pulse_haptics::Pattern::PAGE_TICK, nowMs);
    } else if (mode == pulse_ui::ScreenMode::DINO) {
        if (g_dino.state() == pulse_game::State::LOBBY) {
            goToScreen(pulse_ui::ScreenMode::EYES, nowMs);
            g_display.setMood(pulse_ui::Mood::HAPPY, nowMs);
            g_haptics.play(pulse_haptics::Pattern::PAGE_TICK, nowMs);
        } else if (g_dino.state() == pulse_game::State::GAME_OVER) {
            launchDinoGame(nowMs);
        }
    }
}

void executeDoubleTapPing(uint32_t nowMs) {
    const uint8_t batPct = g_power.batteryPercent();
    const bool sent = g_ble.sendPing(pulse_ble::PingCode::HEARTBEAT, batPct);
    g_display.triggerPing(pulse_ble::PingCode::HEARTBEAT, nowMs);
    g_haptics.play(pulse_haptics::Pattern::HEARTBEAT, nowMs);
    Serial.printf("[BLE] Double-tap HEARTBEAT ping %s (bat=%u%%)\n",
                  sent ? "NOTIFIED" : "LOCAL_ONLY", batPct);
}

void updateButton(uint32_t nowMs) {
    const int raw = digitalRead(pulse_cfg::PIN_BUTTON);
    if (raw != g_btnRawLast) {
        g_btnRawLast = raw;
        g_btnEdgeMs = nowMs;
    }

    // Fire deferred single-tap on EYES (only used when BLE connected to allow double-tap ping)
    if (g_pendingSingleTap && static_cast<int32_t>(nowMs - g_pendingSingleTapAtMs) >= 0) {
        g_pendingSingleTap = false;
        executeSingleTapAction(nowMs);
    }

    if ((nowMs - g_btnEdgeMs) >= pulse_cfg::BTN_DEBOUNCE_MS && raw != g_btnStable) {
        g_btnStable = raw;

        if (g_btnStable == LOW) {
            // Button pressed DOWN
            ++g_btnPressCount;
            g_btnDownMs = nowMs;
            g_btnLongFired = false;
            g_power.noteActivity(nowMs);

            // If OLED was off/dimmed, wake gracefully first
            if (!g_display.isAwake()) {
                g_display.wake(nowMs);
                goToScreen(pulse_ui::ScreenMode::EYES, nowMs);
                g_display.setMood(pulse_ui::Mood::HAPPY, nowMs);
                g_haptics.play(pulse_haptics::Pattern::WAKE_GREET, nowMs);
                g_btnConsumeWake = true;
                Serial.println("[BTN] Woke OLED from sleep");
                return;
            }
            g_btnConsumeWake = false;
            g_display.setDim(false);

            // Instant zero-latency jump during active Dino gameplay!
            if (g_display.screenMode() == pulse_ui::ScreenMode::DINO && g_dino.isPlaying()) {
                g_dino.requestJump(nowMs);
                g_haptics.play(pulse_haptics::Pattern::TAP_LIGHT, nowMs);
                return;
            }
        } else {
            // Button RELEASED
            g_display.setHoldProgress(0.0f);
            if (g_btnConsumeWake || g_btnLongFired) {
                g_btnConsumeWake = false;
                g_btnLongFired = false;
                return;
            }

            // Ignore release edge after an active Dino jump
            if (g_display.screenMode() == pulse_ui::ScreenMode::DINO && g_dino.isPlaying()) {
                return;
            }

            g_pageEnteredMs = nowMs;

            // On EYES while BLE is connected, support double-tap partner ping
            if (g_display.screenMode() == pulse_ui::ScreenMode::EYES && g_ble.isConnected()) {
                if (g_pendingSingleTap) {
                    g_pendingSingleTap = false;
                    executeDoubleTapPing(nowMs);
                } else {
                    g_pendingSingleTap = true;
                    g_pendingSingleTapAtMs = nowMs + pulse_cfg::BTN_DOUBLE_PRESS_MS;
                }
            } else {
                executeSingleTapAction(nowMs);
            }
        }
    }

    // Long-press handling (2.0 seconds) + smooth visual hold progress bar
    if (g_btnStable == LOW && !g_btnConsumeWake && !g_btnLongFired) {
        const uint32_t heldMs = nowMs - g_btnDownMs;
        const bool inPlayingDino = (g_display.screenMode() == pulse_ui::ScreenMode::DINO && g_dino.isPlaying());

        if (heldMs >= 260) {
            const float prog = static_cast<float>(heldMs - 260) /
                               static_cast<float>(pulse_cfg::BTN_LONG_PRESS_MS - 260);
            g_display.setHoldProgress(prog);
        }

        if (heldMs >= pulse_cfg::BTN_LONG_PRESS_MS) {
            g_btnLongFired = true;
            g_pendingSingleTap = false;
            g_display.setHoldProgress(0.0f);

            if (inPlayingDino || (g_display.screenMode() == pulse_ui::ScreenMode::DINO &&
                                  g_dino.state() == pulse_game::State::GAME_OVER)) {
                exitDinoToEyes(nowMs);
            } else {
                launchDinoGame(nowMs);
            }
        }
    }
}

void printStatus() {
    const auto wc = g_power.getClock();
    Serial.println();
    Serial.println("============================================================");
    Serial.printf("  esp32-pulse-keychain :: %s v1.0 Full Firmware (boot #%lu)\n",
                  BLE_DEVICE_NAME, static_cast<unsigned long>(g_power.bootCount()));
    Serial.println("------------------------------------------------------------");
    Serial.printf("Screen / Page : %s | Mood=%u | Stage=%s\n",
                  screenModeName(g_display.screenMode()),
                  static_cast<unsigned>(g_display.currentMood()),
                  idleStageName(g_power.idleStage()));
    Serial.printf("OLED (0x%02X)   : %s @ %lu Hz | awake=%d\n",
                  g_display.i2cAddress(),
                  g_display.isReady() ? "READY" : "WAITING",
                  static_cast<unsigned long>(g_display.i2cClockHz()),
                  g_display.isAwake() ? 1 : 0);
    Serial.printf("Battery GPIO0 : raw=%umV | Vbat=%umV | pct=%u%% | usb=%d | low=%d\n",
                  g_power.rawAdcMilliVolts(),
                  g_power.batteryMilliVolts(),
                  g_power.batteryPercent(),
                  g_power.isUsbPowered() ? 1 : 0,
                  g_power.isLowBattery() ? 1 : 0);
    Serial.printf("Clock (RTC)   : %02u:%02u:%02u (%s)\n",
                  wc.hour24, wc.minute, wc.second,
                  wc.synced ? "SYNCED" : "COMPILE_SEED");
    Serial.printf("BLE GATT      : %s (%s) | rx=%lu\n",
                  g_ble.isInitialized() ? (g_ble.isConnected() ? "CONNECTED" : "ADVERTISING") : "FAIL",
                  BLE_DEVICE_NAME,
                  static_cast<unsigned long>(g_ble.rxCount()));
    Serial.printf("Button / Dino : GPIO3=%d (#%lu) | Dino HI=%lu | Motor=%s\n",
                  digitalRead(pulse_cfg::PIN_BUTTON),
                  static_cast<unsigned long>(g_btnPressCount),
                  static_cast<unsigned long>(g_dino.highScore()),
                  g_haptics.isPwmReady() ? "LEDC_OK" : "GPIO");
    Serial.println("Commands      : r=status | T HH:MM[:SS]=set clock | E <epoch>");
    Serial.println("                p1..p4=sim BLE ping | b <0..100|off>=sim battery");
    Serial.println("                g=Dino | m=buzz | v=5s buzz | z=deep sleep | 0..9=mood");
    Serial.println("============================================================");
}

void processSerialLine(const char* line, uint32_t nowMs) {
    if (line[0] == '\0') {
        return;
    }

    // Time sync: "T HH:MM" or "T HH:MM:SS"
    if ((line[0] == 'T' || line[0] == 't') && line[1] == ' ') {
        unsigned hh = 0, mm = 0, ss = 0;
        const int parsed = std::sscanf(line + 2, "%u:%u:%u", &hh, &mm, &ss);
        if (parsed >= 2 && hh <= 23 && mm <= 59 && ss <= 59) {
            g_power.setWallTimeHHMM(static_cast<uint8_t>(hh), static_cast<uint8_t>(mm), static_cast<uint8_t>(ss));
            g_display.setClock(g_power.getClock());
            Serial.printf("[CLK] Time set to %02u:%02u:%02u\n", hh, mm, ss);
        }
        return;
    }

    // Unix epoch sync: "E 1797864000"
    if ((line[0] == 'E' || line[0] == 'e') && line[1] == ' ') {
        unsigned long ep = 0;
        if (std::sscanf(line + 2, "%lu", &ep) == 1 && ep >= 1700000000UL) {
            g_power.setUnixEpoch(static_cast<uint32_t>(ep));
            g_display.setClock(g_power.getClock());
            const auto wc = g_power.getClock();
            Serial.printf("[CLK] Epoch synced -> %02u:%02u:%02u\n", wc.hour24, wc.minute, wc.second);
        }
        return;
    }

    // Battery simulation: "b 12" or "b off"
    if ((line[0] == 'b' || line[0] == 'B') && line[1] == ' ') {
        if (std::strncmp(line + 2, "off", 3) == 0) {
            g_power.setDebugBatteryOverride(pulse_ble::BATTERY_UNKNOWN);
            Serial.println("[BAT] Debug override cleared");
        } else {
            unsigned pct = 100;
            if (std::sscanf(line + 2, "%u", &pct) == 1 && pct <= 100) {
                g_power.setDebugBatteryOverride(static_cast<uint8_t>(pct));
                Serial.printf("[BAT] Simulated battery = %u%% (low=%d)\n",
                              pct, g_power.isLowBattery() ? 1 : 0);
            }
        }
        return;
    }

    // Simulated BLE ping: "p1".."p4"
    if ((line[0] == 'p' || line[0] == 'P') && line[1] >= '1' && line[1] <= '4') {
        const auto code = static_cast<pulse_ble::PingCode>(line[1] - '0');
        g_power.noteActivity(nowMs);
        goToScreen(pulse_ui::ScreenMode::EYES, nowMs);
        g_display.triggerPing(code, nowMs);
        g_haptics.playForPing(code, nowMs);
        Serial.printf("[SIM] Incoming BLE ping 0x%02X\n", static_cast<unsigned>(code));
        return;
    }

    // Single-character commands
    if (line[1] == '\0') {
        using pulse_ui::Mood;
        switch (line[0]) {
            case 'r': case 'R': printStatus(); break;
            case 'v': case 'V': g_haptics.play(pulse_haptics::Pattern::TEST_5S, nowMs); break;
            case 'm': case 'M': g_haptics.play(pulse_haptics::Pattern::GAME_OVER, nowMs); break;
            case 'g': case 'G': launchDinoGame(nowMs); break;
            case 's': case 'S': g_display.begin(nowMs); printStatus(); break;
            case 'z': case 'Z':
                Serial.println("[PWR] Entering GPIO3 deep sleep on command...");
                Serial.flush();
                g_haptics.stop();
                g_display.displayOff();
                g_ble.shutdown();
                g_power.enterDeepSleep();
                break;
            case '1': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::IDLE, nowMs); break;
            case '2': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::HAPPY, nowMs); break;
            case '3': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::LOVE, nowMs); break;
            case '4': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::CURIOUS, nowMs); break;
            case '5': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::WINK, nowMs); break;
            case '6': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::SLEEPY, nowMs); break;
            case '7': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::EXCITED, nowMs); break;
            case '8': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::ACK, nowMs); break;
            case '9': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::SAD, nowMs); break;
            case '0': goToScreen(pulse_ui::ScreenMode::EYES, nowMs); g_display.setMood(Mood::LETHARGIC, nowMs); break;
            default: break;
        }
    }
}

void pollSerial(uint32_t nowMs) {
    while (Serial.available() > 0) {
        const char c = static_cast<char>(Serial.read());
        if (c == '\r' || c == '\n') {
            if (g_serialLen > 0) {
                g_serialLine[g_serialLen] = '\0';
                processSerialLine(g_serialLine, nowMs);
                g_serialLen = 0;
            }
        } else if (g_serialLen + 1 < sizeof(g_serialLine)) {
            g_serialLine[g_serialLen++] = c;
        }
    }
}

}  // namespace

void setup() {
    Serial.begin(pulse_cfg::SERIAL_BAUD_RATE);
    const uint32_t waitStart = millis();
    while (!Serial && (millis() - waitStart < pulse_cfg::USB_CDC_WAIT_MS)) {
        delay(10);
    }

    pinMode(pulse_cfg::PIN_BUTTON, INPUT_PULLUP);
    g_haptics.begin();

    const uint32_t now = millis();
    g_power.begin(now);
    g_dino.begin();
    g_ble.begin(BLE_DEVICE_NAME);

    g_display.setDeviceLabel(BLE_DEVICE_NAME);
    g_display.setClock(g_power.getClock());
    g_display.setBatteryState(
        g_power.batteryPercent(),
        g_power.batteryMilliVolts(),
        g_power.isUsbPowered(),
        g_power.isLowBattery());
    g_display.setMood(g_power.isLowBattery() ? pulse_ui::Mood::LETHARGIC : pulse_ui::Mood::HAPPY, now);
    g_display.begin(now);

    g_pageEnteredMs = now;
    g_lastDinoStepMs = now;
    g_lastBatBleSyncMs = now;
    g_lastHeartbeatMs = now;

    if (g_power.wokeFromDeepSleep()) {
        g_haptics.play(pulse_haptics::Pattern::WAKE_GREET, now);
    }

    printStatus();
}

void loop() {
    const uint32_t now = millis();

    pollSerial(now);
    updateButton(now);

    // Handle incoming BLE time sync (optional 5-byte 0xFE extension)
    uint32_t syncEpoch = 0;
    if (g_ble.pollTimeSync(syncEpoch)) {
        g_power.setUnixEpoch(syncEpoch);
        Serial.printf("[BLE] Wall clock synced via BLE (%lu)\n", static_cast<unsigned long>(syncEpoch));
    }

    // Handle incoming BLE pings (2-byte GATT contract)
    pulse_ble::PingCode rxCode = pulse_ble::PingCode::HEARTBEAT;
    uint8_t rxPattern = 0;
    if (g_ble.pollIncomingPing(rxCode, rxPattern)) {
        g_power.noteActivity(now);
        g_display.wake(now);
        goToScreen(pulse_ui::ScreenMode::EYES, now);
        g_display.triggerPing(rxCode, now);
        g_haptics.playForPing(rxCode, now);
        if (rxCode != pulse_ble::PingCode::ACK) {
            g_ble.sendPing(pulse_ble::PingCode::ACK, g_power.batteryPercent());
        }
        Serial.printf("[BLE] Incoming ping 0x%02X (pat=%u)\n",
                      static_cast<unsigned>(rxCode), rxPattern);
    }

    // Update power, battery ADC, and idle emotional lifecycle
    const bool playingDino = (g_display.screenMode() == pulse_ui::ScreenMode::DINO && g_dino.isPlaying());
    g_power.update(now, g_ble.isConnected(), playingDino);

    // Sync telemetry into UI & BLE readable characteristic
    g_display.setBleConnected(g_ble.isConnected());
    g_display.setClock(g_power.getClock());
    g_display.setBatteryState(
        g_power.batteryPercent(),
        g_power.batteryMilliVolts(),
        g_power.isUsbPowered(),
        g_power.isLowBattery());

    if (now - g_lastBatBleSyncMs >= 10000) {
        g_lastBatBleSyncMs = now;
        g_ble.updateBattery(g_power.batteryPercent());
    }

    // 10-second inactivity auto-return back to EYES from any non-playing page
    if (g_display.screenMode() != pulse_ui::ScreenMode::EYES && !playingDino) {
        if ((now - g_pageEnteredMs) >= pulse_cfg::PAGE_AUTO_RETURN_MS) {
            goToScreen(pulse_ui::ScreenMode::EYES, now);
        }
    }

    // Advance 30 FPS Dino simulation while on the Dino screen
    if (g_display.screenMode() == pulse_ui::ScreenMode::DINO) {
        if ((now - g_lastDinoStepMs) >= pulse_cfg::GAME_FRAME_MS) {
            const float dtSec = static_cast<float>(now - g_lastDinoStepMs) / 1000.0f;
            g_lastDinoStepMs = now;
            const auto ev = g_dino.update(now, dtSec > 0.10f ? 0.10f : dtSec);
            if (ev.jumped) {
                g_haptics.play(pulse_haptics::Pattern::TAP_LIGHT, now);
            }
            if (ev.milestone) {
                g_haptics.play(pulse_haptics::Pattern::MILESTONE, now);
            }
            if (ev.crashed) {
                g_pageEnteredMs = now;  // Start 10 s Game Over auto-return timer
                g_haptics.play(pulse_haptics::Pattern::GAME_OVER, now);
                Serial.printf("[DINO] Crash! score=%lu | HI=%lu%s\n",
                              static_cast<unsigned long>(g_dino.score()),
                              static_cast<unsigned long>(g_dino.highScore()),
                              ev.newHighScore ? " (NEW BEST SAVED!)" : "");
            }
        }
    }

    // Drive Eyes mood & power stage cleanly
    if (g_display.screenMode() == pulse_ui::ScreenMode::EYES) {
        const auto stage = g_power.idleStage();
        if (stage == pulse_power::IdleStage::DEEP_SLEEP_READY) {
            Serial.println("[PWR] Idle timeout -> entering GPIO3 deep sleep...");
            Serial.flush();
            g_haptics.stop();
            g_display.displayOff();
            g_ble.shutdown();
            g_power.enterDeepSleep();
        } else if (stage == pulse_power::IdleStage::OLED_OFF) {
            g_display.displayOff();
        } else {
            g_display.wake(now);
            g_display.setDim(stage == pulse_power::IdleStage::SLEEPY_DIM);

            if (g_power.isLowBattery()) {
                g_display.setMood(pulse_ui::Mood::LETHARGIC, now);
            } else {
                switch (stage) {
                    case pulse_power::IdleStage::ACTIVE_HAPPY:
                        g_display.setMood(pulse_ui::Mood::HAPPY, now);
                        break;
                    case pulse_power::IdleStage::CALM_IDLE:
                        g_display.setMood(pulse_ui::Mood::IDLE, now);
                        break;
                    case pulse_power::IdleStage::LONELY_SAD:
                        g_display.setMood(pulse_ui::Mood::SAD, now);
                        break;
                    case pulse_power::IdleStage::SLEEPY_DIM:
                        g_display.setMood(pulse_ui::Mood::SLEEPY, now);
                        break;
                    default:
                        break;
                }
            }
        }
    }

    g_haptics.update(now);
    g_display.update(now, &g_dino);

    if (now - g_lastHeartbeatMs >= 5000) {
        g_lastHeartbeatMs = now;
        const auto wc = g_power.getClock();
        Serial.printf("[HB] %s | %02u:%02u:%02u | page=%s | stage=%s | bat=%u%%(%umV%s) | ble=%s | btn=%d(#%lu) | hi=%lu\n",
                      BLE_DEVICE_NAME,
                      wc.hour24, wc.minute, wc.second,
                      screenModeName(g_display.screenMode()),
                      idleStageName(g_power.idleStage()),
                      g_power.batteryPercent(),
                      g_power.batteryMilliVolts(),
                      g_power.isUsbPowered() ? ",USB" : "",
                      g_ble.isConnected() ? "CONN" : "ADV",
                      digitalRead(pulse_cfg::PIN_BUTTON),
                      static_cast<unsigned long>(g_btnPressCount),
                      static_cast<unsigned long>(g_dino.highScore()));
    }
}
