#pragma once

#include <Adafruit_SSD1306.h>
#include <cstdint>

namespace pulse_game {

enum class State : uint8_t {
    LOBBY = 0,
    PLAYING,
    GAME_OVER
};

struct FrameEvents {
    bool jumped = false;
    bool milestone = false;
    bool crashed = false;
    bool newHighScore = false;
};

/// Non-blocking 30 FPS Chrome Dino Runner for the dual-color 128x64 SSD1306 OLED.
/// Yellow top bar (y=0..15) shows persistent NVS High Score & live score;
/// Blue main area (y=16..63) renders the animated T-Rex, obstacles, clouds & ground.
class GameDino {
public:
    void begin();

    void enterLobby(uint32_t nowMs);
    void startRun(uint32_t nowMs);

    /// Instant jump trigger (supports 110 ms pre-landing jump buffer).
    void requestJump(uint32_t nowMs);

    /// Advance game simulation (call at ~30 FPS).
    FrameEvents update(uint32_t nowMs, float dtSec);

    /// Render the current Dino screen into the active SSD1306 framebuffer.
    void render(Adafruit_SSD1306& display, uint32_t nowMs, float holdProgress) const;

    State state() const { return state_; }
    uint32_t score() const { return score_; }
    uint32_t highScore() const { return highScore_; }
    bool isPlaying() const { return state_ == State::PLAYING; }
    bool isNewBest() const { return newBestThisRun_; }

    void resetHighScore();

private:
    enum class ObstacleKind : uint8_t {
        CACTUS_SMALL = 0,
        CACTUS_TALL,
        CACTUS_DOUBLE,
        PTERO_LOW,
        PTERO_HIGH
    };

    struct Obstacle {
        bool active;
        ObstacleKind kind;
        float x;
        int16_t y;
        uint8_t w;
        uint8_t h;
    };

    struct Cloud {
        float x;
        int16_t y;
    };

    void loadHighScore();
    void saveHighScore();
    void spawnObstacle();
    uint32_t nextRand();

    State state_ = State::LOBBY;
    uint32_t highScore_ = 0;
    uint32_t score_ = 0;
    uint32_t lastMilestone_ = 0;
    uint32_t milestoneFlashUntilMs_ = 0;
    bool newBestThisRun_ = false;

    float dinoY_ = 0.0f;
    float dinoVy_ = 0.0f;
    bool onGround_ = true;
    uint32_t jumpBufferedUntilMs_ = 0;

    float speedPxPerSec_ = 78.0f;
    float distanceAccum_ = 0.0f;
    float groundScroll_ = 0.0f;
    float nextSpawnGap_ = 90.0f;

    uint8_t animFrame_ = 0;
    uint32_t lastAnimMs_ = 0;
    uint32_t stateEnteredMs_ = 0;
    uint32_t rngState_ = 0xA341316CUL;

    static constexpr uint8_t kMaxObstacles = 3;
    Obstacle obstacles_[kMaxObstacles] = {};
    Cloud clouds_[2] = {{26.0f, 22}, {88.0f, 27}};
};

}  // namespace pulse_game
