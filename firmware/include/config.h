#pragma once

#include <cstdint>

namespace pulse_cfg {

#ifndef UNIT_ID
#define UNIT_ID "unit_a"
#endif

#ifndef BLE_DEVICE_NAME
#define BLE_DEVICE_NAME "PulseKey-A"
#endif

// -----------------------------------------------------------------------------
// Locked ESP32-C3 Super Mini Pinout (sync with hardware/wiring.md & AGENTS.md)
// -----------------------------------------------------------------------------
// Note: Avoid strapping pins GPIO2, GPIO8, GPIO9 for peripherals.
// Only GPIO0-GPIO5 support esp_deep_sleep_enable_gpio_wakeup().
constexpr uint8_t PIN_BAT_ADC    = 0;  ///< GPIO0: ADC1_CH0 2x100k battery divider (downstream of switch)
constexpr uint8_t PIN_BUTTON     = 3;  ///< GPIO3: RTC-capable tactile switch -> GND (INPUT_PULLUP)
constexpr uint8_t PIN_MOTOR_PWM  = 4;  ///< GPIO4: LEDC PWM -> 1k -> MPS 2222 / 2N2222 base
constexpr uint8_t PIN_I2C_SDA    = 6;  ///< GPIO6: SSD1306 OLED I2C SDA
constexpr uint8_t PIN_I2C_SCL    = 7;  ///< GPIO7: SSD1306 OLED I2C SCL

// -----------------------------------------------------------------------------
// Serial / USB-CDC Configuration
// -----------------------------------------------------------------------------
constexpr uint32_t SERIAL_BAUD_RATE     = 115200;
constexpr uint32_t USB_CDC_WAIT_MS      = 1500;

// -----------------------------------------------------------------------------
// OLED (0.96" Dual-Color SSD1306 128x64 I2C: Yellow y=0..15, Blue y=16..63)
// -----------------------------------------------------------------------------
constexpr uint8_t  OLED_WIDTH           = 128;
constexpr uint8_t  OLED_HEIGHT          = 64;
constexpr uint8_t  OLED_I2C_ADDR        = 0x3C;
constexpr uint32_t OLED_I2C_CLOCK_HZ    = 400000;

// -----------------------------------------------------------------------------
// Haptics (LEDC PWM -> Low-Side NPN Driver)
// -----------------------------------------------------------------------------
constexpr uint8_t  HAPTIC_PWM_CHANNEL   = 0;
constexpr uint32_t HAPTIC_PWM_FREQ_HZ   = 5000;
constexpr uint8_t  HAPTIC_PWM_RES_BITS  = 8;

// -----------------------------------------------------------------------------
// Button, Navigation & Emotional Lifecycle Timings
// -----------------------------------------------------------------------------
constexpr uint32_t BTN_DEBOUNCE_MS         = 30;
constexpr uint32_t BTN_DOUBLE_PRESS_MS     = 300;
constexpr uint32_t BTN_LONG_PRESS_MS       = 2000;   ///< 2.0 s hold launches/exits Dino Runner
constexpr uint32_t PAGE_AUTO_RETURN_MS     = 10000;  ///< 10 s idle returns to Eyes from any page

// Emotional progression after last interaction / pickup
constexpr uint32_t MOOD_HAPPY_HOLD_MS      = 35000;  ///< Warm smiling / lively eyes right after interaction
constexpr uint32_t MOOD_SAD_IDLE_MS        = 75000;  ///< Lonely / sad eyes if untouched for 75 s
constexpr uint32_t OLED_DIM_TIMEOUT_MS     = 105000; ///< Sleepy + dimmed OLED before sleep
constexpr uint32_t OLED_OFF_TIMEOUT_MS     = 135000; ///< OLED off (BLE stays alive if connected)
constexpr uint32_t DEEP_SLEEP_TIMEOUT_MS   = 150000; ///< Enter GPIO3 deep sleep when standalone on battery

// -----------------------------------------------------------------------------
// Battery ADC Calibration (2 x 100 kOhm Voltage Divider on GPIO0)
// -----------------------------------------------------------------------------
constexpr float    BAT_DIVIDER_RATIO       = 2.0f;
constexpr uint16_t BAT_MIN_VALID_MV        = 2500;   ///< Below 2.50 V scaled => divider absent/unpowered
constexpr uint16_t BAT_USB_THRESHOLD_MV    = 4350;   ///< Above 4.35 V on 5V/VIN => USB-C powered
constexpr uint8_t  BAT_LOW_THRESHOLD_PCT   = 20;     ///< <= 20% => lethargic & sad eyes
constexpr uint8_t  BAT_LOW_RECOVER_PCT     = 24;     ///< Hysteresis recovery threshold
constexpr uint32_t BAT_SAMPLE_INTERVAL_MS  = 2000;

// -----------------------------------------------------------------------------
// Game Loop (30 FPS)
// -----------------------------------------------------------------------------
constexpr uint32_t GAME_TARGET_FPS         = 30;
constexpr uint32_t GAME_FRAME_MS           = 1000 / GAME_TARGET_FPS;

}  // namespace pulse_cfg
