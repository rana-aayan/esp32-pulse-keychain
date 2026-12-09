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
constexpr uint8_t PIN_BAT_ADC    = 0;  ///< GPIO0: ADC1_CH0 optional 2x100k battery divider
constexpr uint8_t PIN_BUTTON     = 3;  ///< GPIO3: RTC-capable tactile switch -> GND (INPUT_PULLUP)
constexpr uint8_t PIN_MOTOR_PWM  = 4;  ///< GPIO4: LEDC PWM -> 1k -> 2N2222 base
constexpr uint8_t PIN_I2C_SDA    = 6;  ///< GPIO6: SSD1306 OLED I2C SDA
constexpr uint8_t PIN_I2C_SCL    = 7;  ///< GPIO7: SSD1306 OLED I2C SCL

// -----------------------------------------------------------------------------
// Serial / USB-CDC Configuration
// -----------------------------------------------------------------------------
constexpr uint32_t SERIAL_BAUD_RATE     = 115200;
constexpr uint32_t USB_CDC_WAIT_MS      = 2500;

// -----------------------------------------------------------------------------
// OLED (0.96" SSD1306 128x64 I2C)
// -----------------------------------------------------------------------------
constexpr uint8_t  OLED_WIDTH           = 128;
constexpr uint8_t  OLED_HEIGHT          = 64;
constexpr uint8_t  OLED_I2C_ADDR        = 0x3C;
constexpr uint32_t OLED_I2C_CLOCK_HZ    = 400000;
constexpr uint32_t OLED_DIM_TIMEOUT_MS  = 15000;
constexpr uint32_t OLED_OFF_TIMEOUT_MS  = 30000;

// -----------------------------------------------------------------------------
// Haptics (LEDC PWM -> 2N2222 Low-Side Driver)
// -----------------------------------------------------------------------------
constexpr uint8_t  HAPTIC_PWM_CHANNEL   = 0;
constexpr uint32_t HAPTIC_PWM_FREQ_HZ   = 5000;
constexpr uint8_t  HAPTIC_PWM_RES_BITS  = 8;

// -----------------------------------------------------------------------------
// Button & Mode Timing
// -----------------------------------------------------------------------------
constexpr uint32_t BTN_DEBOUNCE_MS      = 30;
constexpr uint32_t BTN_DOUBLE_PRESS_MS  = 350;
constexpr uint32_t BTN_LONG_PRESS_MS    = 1500;

// -----------------------------------------------------------------------------
// Game Loop & Power Management
// -----------------------------------------------------------------------------
constexpr uint32_t GAME_TARGET_FPS      = 30;
constexpr uint32_t GAME_FRAME_MS        = 1000 / GAME_TARGET_FPS;
constexpr uint32_t DEEP_SLEEP_TIMEOUT_MS = 300000;

}  // namespace pulse_cfg
