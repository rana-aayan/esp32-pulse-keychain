#include "game_dino.h"

#include <Preferences.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pulse_game {
namespace {

constexpr const char* kDinoPrefsNs = "pulse_dino";
constexpr const char* kHighScoreKey = "hi_score";

constexpr int16_t kGroundY = 60;
constexpr int16_t kDinoX = 14;
constexpr int16_t kDinoW = 16;
constexpr int16_t kDinoH = 16;
constexpr float kDinoGroundY = static_cast<float>(kGroundY - kDinoH);  // 44.0

constexpr float kJumpVelocity = -205.0f;
constexpr float kGravity = 670.0f;
constexpr float kStartSpeed = 76.0f;
constexpr float kMaxSpeed = 162.0f;

// -----------------------------------------------------------------------------
// Crisp Custom Pixel Art Bitmaps (MSB-first, PROGMEM-friendly)
// -----------------------------------------------------------------------------

// T-Rex Run Frame A (16x16)
static const uint8_t kDinoRunA[] PROGMEM = {
    0x03, 0xF8,  // ......#######...
    0x07, 0xFC,  // .....#########..
    0x07, 0x9C,  // .....####..###..  (eye)
    0x07, 0xFC,  // .....#########..
    0x07, 0xE0,  // .....######.....
    0x07, 0xF8,  // .....########...  (jaw)
    0x4F, 0xC0,  // .#..######......
    0xDF, 0xE0,  // ##.########.....
    0xFF, 0xF0,  // ############....
    0x7F, 0xD0,  // .#########.#....  (arm)
    0x3F, 0xC0,  // ..########......
    0x1F, 0x80,  // ...######.......
    0x0E, 0x80,  // ....###.#.......
    0x0C, 0x00,  // ....##..........
    0x0C, 0x00,  // ....##..........
    0x0E, 0x00   // ....###.........
};

// T-Rex Run Frame B (16x16)
static const uint8_t kDinoRunB[] PROGMEM = {
    0x03, 0xF8,
    0x07, 0xFC,
    0x07, 0x9C,
    0x07, 0xFC,
    0x07, 0xE0,
    0x07, 0xF8,
    0x4F, 0xC0,
    0xDF, 0xE0,
    0xFF, 0xF0,
    0x7F, 0xD0,
    0x3F, 0xC0,
    0x1F, 0x80,
    0x0B, 0x80,
    0x01, 0x80,
    0x01, 0x80,
    0x01, 0xC0
};

// T-Rex Jump / Idle Frame (16x16)
static const uint8_t kDinoIdle[] PROGMEM = {
    0x03, 0xF8,
    0x07, 0xFC,
    0x07, 0x9C,
    0x07, 0xFC,
    0x07, 0xE0,
    0x07, 0xF8,
    0x4F, 0xC0,
    0xDF, 0xE0,
    0xFF, 0xF0,
    0x7F, 0xD0,
    0x3F, 0xC0,
    0x1F, 0x80,
    0x0D, 0x80,
    0x0C, 0x80,
    0x0C, 0x80,
    0x0E, 0xC0
};

// T-Rex Crash Frame (wide surprised eye, 16x16)
static const uint8_t kDinoCrash[] PROGMEM = {
    0x03, 0xF8,
    0x07, 0x1C,
    0x07, 0x5C,
    0x07, 0x1C,
    0x07, 0xE0,
    0x07, 0xF8,
    0x4F, 0xC0,
    0xDF, 0xE0,
    0xFF, 0xF0,
    0x7F, 0xD0,
    0x3F, 0xC0,
    0x1F, 0x80,
    0x0D, 0x80,
    0x0C, 0x80,
    0x0C, 0x80,
    0x0E, 0xC0
};

// Small Cactus (8x12)
static const uint8_t kCactusSmall[] PROGMEM = {
    0x18,  // ...##...
    0x18,  // ...##...
    0x98,  // #..##...
    0x9A,  // #..##.#.
    0x9A,  // #..##.#.
    0xFA,  // #####.#.
    0x7E,  // .######.
    0x1C,  // ...###..
    0x18,  // ...##...
    0x18,  // ...##...
    0x18,  // ...##...
    0x18   // ...##...
};

// Tall Cactus (10x16 -> 2 bytes/row)
static const uint8_t kCactusTall[] PROGMEM = {
    0x18, 0x00,
    0x3C, 0x00,
    0x3C, 0x00,
    0xBC, 0x00,
    0xBC, 0x80,
    0xBC, 0xC0,
    0xFC, 0xC0,
    0x7F, 0xC0,
    0x3F, 0x80,
    0x3C, 0x00,
    0x3C, 0x00,
    0x3C, 0x00,
    0x3C, 0x00,
    0x3C, 0x00,
    0x3C, 0x00,
    0x3C, 0x00
};

// Double Cactus (16x13 -> 2 bytes/row)
static const uint8_t kCactusDouble[] PROGMEM = {
    0x18, 0x00,
    0x18, 0x18,
    0x98, 0x18,
    0x9A, 0x98,
    0xFA, 0x9A,
    0x7E, 0xFA,
    0x1C, 0x7E,
    0x18, 0x1C,
    0x18, 0x18,
    0x18, 0x18,
    0x18, 0x18,
    0x18, 0x18,
    0x18, 0x18
};

// Pterodactyl Wings Up (16x10)
static const uint8_t kPteroUp[] PROGMEM = {
    0x03, 0x00,
    0x07, 0x80,
    0x07, 0xC0,
    0x1F, 0xE0,
    0x7F, 0xFC,
    0xFF, 0xF0,
    0x1F, 0x80,
    0x07, 0x00,
    0x00, 0x00,
    0x00, 0x00
};

// Pterodactyl Wings Down (16x10)
static const uint8_t kPteroDown[] PROGMEM = {
    0x00, 0x00,
    0x00, 0x00,
    0x1E, 0x00,
    0x7F, 0xFC,
    0xFF, 0xF0,
    0x1F, 0xC0,
    0x07, 0xE0,
    0x03, 0xC0,
    0x01, 0x80,
    0x00, 0x00
};

// Soft Cloud (16x5)
static const uint8_t kCloud[] PROGMEM = {
    0x03, 0xC0,
    0x0F, 0xF0,
    0x3F, 0xFC,
    0x7F, 0xFE,
    0x3F, 0xFC
};

// Tiny Trophy icon (7x7) for yellow HI bar
static const uint8_t kTrophy[] PROGMEM = {
    0xFE,  // #######
    0xBA,  // #.###.#
    0xBA,  // #.###.#
    0x7C,  // .#####.
    0x38,  // ..###..
    0x10,  // ...#...
    0x7C   // .#####.
};

}  // namespace

void GameDino::begin() {
    loadHighScore();
    enterLobby(0);
}

void GameDino::loadHighScore() {
    Preferences prefs;
    if (prefs.begin(kDinoPrefsNs, true)) {
        highScore_ = prefs.getUInt(kHighScoreKey, 0);
        prefs.end();
    } else {
        highScore_ = 0;
    }
}

void GameDino::saveHighScore() {
    Preferences prefs;
    if (prefs.begin(kDinoPrefsNs, false)) {
        prefs.putUInt(kHighScoreKey, highScore_);
        prefs.end();
    }
}

void GameDino::resetHighScore() {
    highScore_ = 0;
    saveHighScore();
}

uint32_t GameDino::nextRand() {
    uint32_t x = rngState_;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState_ = (x != 0) ? x : 0x6D2B79F5UL;
    return rngState_;
}

void GameDino::enterLobby(uint32_t nowMs) {
    state_ = State::LOBBY;
    stateEnteredMs_ = nowMs;
    dinoY_ = kDinoGroundY;
    dinoVy_ = 0.0f;
    onGround_ = true;
    jumpBufferedUntilMs_ = 0;
    for (auto& o : obstacles_) {
        o.active = false;
    }
}

void GameDino::startRun(uint32_t nowMs) {
    state_ = State::PLAYING;
    stateEnteredMs_ = nowMs;
    score_ = 0;
    lastMilestone_ = 0;
    milestoneFlashUntilMs_ = 0;
    newBestThisRun_ = false;

    dinoY_ = kDinoGroundY;
    dinoVy_ = 0.0f;
    onGround_ = true;
    jumpBufferedUntilMs_ = 0;

    speedPxPerSec_ = kStartSpeed;
    distanceAccum_ = 0.0f;
    groundScroll_ = 0.0f;
    nextSpawnGap_ = 72.0f;
    animFrame_ = 0;
    lastAnimMs_ = nowMs;
    rngState_ ^= (nowMs * 2654435761UL) | 1UL;

    for (auto& o : obstacles_) {
        o.active = false;
    }
}

void GameDino::requestJump(uint32_t nowMs) {
    if (state_ != State::PLAYING) {
        return;
    }
    if (onGround_) {
        dinoVy_ = kJumpVelocity;
        onGround_ = false;
        jumpBufferedUntilMs_ = 0;
    } else {
        // Forgiving 110 ms pre-landing buffer for responsive arcade feel
        jumpBufferedUntilMs_ = nowMs + 110;
    }
}

void GameDino::spawnObstacle() {
    Obstacle* slot = nullptr;
    for (auto& o : obstacles_) {
        if (!o.active) {
            slot = &o;
            break;
        }
    }
    if (!slot) {
        return;
    }

    const uint32_t r = nextRand();
    ObstacleKind kind = ObstacleKind::CACTUS_SMALL;

    if (score_ >= 120 && (r % 5) == 0) {
        kind = ((r & 8U) != 0) ? ObstacleKind::PTERO_HIGH : ObstacleKind::PTERO_LOW;
    } else {
        const uint32_t c = r % 3;
        if (c == 0) kind = ObstacleKind::CACTUS_SMALL;
        else if (c == 1) kind = ObstacleKind::CACTUS_TALL;
        else kind = ObstacleKind::CACTUS_DOUBLE;
    }

    slot->active = true;
    slot->kind = kind;
    slot->x = 130.0f;

    switch (kind) {
        case ObstacleKind::CACTUS_SMALL:
            slot->w = 8;
            slot->h = 12;
            slot->y = kGroundY - 12;
            break;
        case ObstacleKind::CACTUS_TALL:
            slot->w = 10;
            slot->h = 16;
            slot->y = kGroundY - 16;
            break;
        case ObstacleKind::CACTUS_DOUBLE:
            slot->w = 16;
            slot->h = 13;
            slot->y = kGroundY - 13;
            break;
        case ObstacleKind::PTERO_LOW:
            slot->w = 16;
            slot->h = 10;
            slot->y = kGroundY - 15;  // Jump over
            break;
        case ObstacleKind::PTERO_HIGH:
            slot->w = 16;
            slot->h = 10;
            slot->y = kGroundY - 27;  // Walk safely underneath, or jump cleanly
            break;
    }
}

FrameEvents GameDino::update(uint32_t nowMs, float dtSec) {
    FrameEvents ev;

    // Clouds drift gently in Lobby & Playing
    if (state_ != State::GAME_OVER) {
        const float cloudSpd = (state_ == State::PLAYING) ? (speedPxPerSec_ * 0.18f) : 9.0f;
        for (auto& c : clouds_) {
            c.x -= cloudSpd * dtSec;
            if (c.x < -18.0f) {
                c.x = 132.0f + static_cast<float>(nextRand() % 28);
                c.y = 20 + static_cast<int16_t>(nextRand() % 11);
            }
        }
    }

    if (state_ == State::LOBBY) {
        // Playful occasional tiny hop on the lobby card
        const uint32_t cycle = (nowMs - stateEnteredMs_) % 2600;
        if (cycle < 340) {
            const float phase = static_cast<float>(cycle) / 340.0f;
            dinoY_ = kDinoGroundY - std::sin(phase * 3.14159f) * 6.0f;
        } else {
            dinoY_ = kDinoGroundY;
        }
        return ev;
    }

    if (state_ != State::PLAYING) {
        return ev;
    }

    // Progressive arcade speed ramp
    speedPxPerSec_ = std::min(kMaxSpeed, kStartSpeed + static_cast<float>(score_) * 0.14f);

    const float dx = speedPxPerSec_ * dtSec;
    groundScroll_ += dx;
    if (groundScroll_ >= 128.0f) {
        groundScroll_ -= 128.0f;
    }

    // Distance -> Score (~10 pts/sec at start, accelerating with speed)
    distanceAccum_ += dx * 0.135f;
    const uint32_t newScore = static_cast<uint32_t>(distanceAccum_);
    if (newScore > score_) {
        score_ = newScore;
        if (score_ > highScore_) {
            highScore_ = score_;
            if (!newBestThisRun_) {
                newBestThisRun_ = true;
                ev.newHighScore = true;
            }
        }
        const uint32_t milestone = score_ / 100;
        if (milestone > lastMilestone_) {
            lastMilestone_ = milestone;
            milestoneFlashUntilMs_ = nowMs + 900;
            ev.milestone = true;
        }
    }

    // Leg & wing animation cadence speeds up slightly as dino accelerates
    const uint32_t animIntervalMs = (speedPxPerSec_ > 120.0f) ? 85 : 115;
    if (nowMs - lastAnimMs_ >= animIntervalMs) {
        lastAnimMs_ = nowMs;
        animFrame_ ^= 1;
    }

    // Jump & gravity physics
    if (!onGround_) {
        dinoVy_ += kGravity * dtSec;
        dinoY_ += dinoVy_ * dtSec;
        if (dinoY_ >= kDinoGroundY) {
            dinoY_ = kDinoGroundY;
            dinoVy_ = 0.0f;
            onGround_ = true;

            // Fire buffered jump immediately on landing
            if (jumpBufferedUntilMs_ != 0 && static_cast<int32_t>(nowMs - jumpBufferedUntilMs_) <= 0) {
                dinoVy_ = kJumpVelocity;
                onGround_ = false;
                jumpBufferedUntilMs_ = 0;
                ev.jumped = true;
            }
        }
    }

    // Spawn & advance obstacles
    float rightmostX = -100.0f;
    for (auto& o : obstacles_) {
        if (!o.active) {
            continue;
        }
        o.x -= dx;
        if (o.x + o.w < -4.0f) {
            o.active = false;
        } else if (o.x + o.w > rightmostX) {
            rightmostX = o.x + o.w;
        }
    }

    if (128.0f - rightmostX >= nextSpawnGap_) {
        spawnObstacle();
        const float minGap = 58.0f + (speedPxPerSec_ - kStartSpeed) * 0.42f;
        const float randExtra = static_cast<float>(nextRand() % 46);
        nextSpawnGap_ = minGap + randExtra;
    }

    // Forgiving AABB collision check (2-3 px inset for crisp arcade fairness)
    const int16_t dLeft = kDinoX + 3;
    const int16_t dRight = kDinoX + kDinoW - 4;
    const int16_t dTop = static_cast<int16_t>(dinoY_) + 2;
    const int16_t dBot = static_cast<int16_t>(dinoY_) + kDinoH - 2;

    for (const auto& o : obstacles_) {
        if (!o.active) {
            continue;
        }
        const int16_t oLeft = static_cast<int16_t>(o.x) + 2;
        const int16_t oRight = static_cast<int16_t>(o.x) + o.w - 2;
        const int16_t oTop = o.y + 2;
        const int16_t oBot = o.y + o.h - 1;

        if (dRight >= oLeft && dLeft <= oRight && dBot >= oTop && dTop <= oBot) {
            state_ = State::GAME_OVER;
            stateEnteredMs_ = nowMs;
            ev.crashed = true;
            if (newBestThisRun_) {
                saveHighScore();
            }
            break;
        }
    }

    return ev;
}

void GameDino::render(Adafruit_SSD1306& display, uint32_t nowMs, float holdProgress) const {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    // =========================================================================
    // YELLOW TOP STRIP (y = 0..15): Persistent High Score + Live Score / Hold Bar
    // =========================================================================
    if (holdProgress > 0.12f) {
        // Sleek hold-to-launch / hold-to-exit progress bar in the yellow strip
        display.setCursor(2, 1);
        display.print((state_ == State::PLAYING) ? "EXITING..." : "STARTING...");
        display.drawRoundRect(2, 10, 124, 5, 2, SSD1306_WHITE);
        const int16_t fillW = static_cast<int16_t>(std::min(1.0f, holdProgress) * 120.0f);
        if (fillW > 0) {
            display.fillRect(4, 12, fillW, 1, SSD1306_WHITE);
        }
    } else {
        // Trophy icon + HI score on the left
        display.drawBitmap(2, 4, kTrophy, 7, 7, SSD1306_WHITE);
        char hiBuf[16];
        std::snprintf(hiBuf, sizeof(hiBuf), "HI %05lu", static_cast<unsigned long>(highScore_));
        display.setCursor(12, 4);
        display.print(hiBuf);

        if (state_ == State::LOBBY) {
            display.setCursor(86, 4);
            display.print("DINO");
        } else if (state_ == State::PLAYING) {
            const bool flashOff = (nowMs < milestoneFlashUntilMs_) && (((nowMs / 120) & 1U) == 1U);
            if (!flashOff) {
                char scBuf[12];
                std::snprintf(scBuf, sizeof(scBuf), "%05lu", static_cast<unsigned long>(score_));
                display.setCursor(94, 4);
                display.print(scBuf);
            }
        } else {
            // GAME_OVER yellow right: NEW BEST or final score
            if (newBestThisRun_ && (((nowMs / 300) & 1U) == 0U)) {
                display.setCursor(74, 4);
                display.print("NEW BEST!");
            } else {
                char scBuf[12];
                std::snprintf(scBuf, sizeof(scBuf), "%05lu", static_cast<unsigned long>(score_));
                display.setCursor(94, 4);
                display.print(scBuf);
            }
        }
    }

    // =========================================================================
    // BLUE PLAYFIELD (y = 16..63)
    // =========================================================================

    // Soft clouds
    for (const auto& c : clouds_) {
        display.drawBitmap(static_cast<int16_t>(c.x), c.y, kCloud, 16, 5, SSD1306_WHITE);
    }

    // Scrolling desert ground line + textured pebbles
    display.drawFastHLine(0, kGroundY, 128, SSD1306_WHITE);
    const int16_t scroll = static_cast<int16_t>(groundScroll_);
    for (int16_t i = 0; i < 128; i += 16) {
        const int16_t gx = (i - (scroll % 16) + 128) % 128;
        display.drawFastHLine(gx, kGroundY + 2, 4, SSD1306_WHITE);
        display.drawPixel((gx + 9) % 128, kGroundY + 3, SSD1306_WHITE);
    }

    // Obstacles
    for (const auto& o : obstacles_) {
        if (!o.active) {
            continue;
        }
        const int16_t ox = static_cast<int16_t>(o.x);
        switch (o.kind) {
            case ObstacleKind::CACTUS_SMALL:
                display.drawBitmap(ox, o.y, kCactusSmall, 8, 12, SSD1306_WHITE);
                break;
            case ObstacleKind::CACTUS_TALL:
                display.drawBitmap(ox, o.y, kCactusTall, 10, 16, SSD1306_WHITE);
                break;
            case ObstacleKind::CACTUS_DOUBLE:
                display.drawBitmap(ox, o.y, kCactusDouble, 16, 13, SSD1306_WHITE);
                break;
            case ObstacleKind::PTERO_LOW:
            case ObstacleKind::PTERO_HIGH:
                display.drawBitmap(ox, o.y, animFrame_ ? kPteroUp : kPteroDown, 16, 10, SSD1306_WHITE);
                break;
        }
    }

    // T-Rex sprite
    const uint8_t* dinoBmp = kDinoIdle;
    if (state_ == State::GAME_OVER) {
        dinoBmp = kDinoCrash;
    } else if (state_ == State::PLAYING) {
        dinoBmp = onGround_ ? (animFrame_ ? kDinoRunA : kDinoRunB) : kDinoIdle;
    }
    display.drawBitmap(kDinoX, static_cast<int16_t>(dinoY_), dinoBmp, kDinoW, kDinoH, SSD1306_WHITE);

    // Lobby prompt card + page dots (o o *)
    if (state_ == State::LOBBY) {
        display.fillRoundRect(36, 26, 86, 22, 4, SSD1306_BLACK);
        display.drawRoundRect(36, 26, 86, 22, 4, SSD1306_WHITE);
        display.setCursor(45, 30);
        display.print("DINO RUNNER");
        if (((nowMs / 550) & 1U) == 0U) {
            display.setCursor(42, 39);
            display.print("HOLD 2s PLAY");
        } else {
            display.setCursor(46, 39);
            display.print("TAP -> EYES");
        }

        // Page indicator dots (Page 3 of 3)
        display.drawCircle(56, 55, 2, SSD1306_WHITE);
        display.drawCircle(64, 55, 2, SSD1306_WHITE);
        display.fillCircle(72, 55, 2, SSD1306_WHITE);
    }

    // Game Over overlay card
    if (state_ == State::GAME_OVER) {
        display.fillRoundRect(28, 22, 86, 31, 4, SSD1306_BLACK);
        display.drawRoundRect(28, 22, 86, 31, 4, SSD1306_WHITE);
        display.setCursor(44, 26);
        display.print("GAME OVER");
        display.setCursor(38, 36);
        display.print("TAP: RETRY");
        display.setCursor(35, 44);
        display.print("HOLD: EXIT");
    }
}

}  // namespace pulse_game
