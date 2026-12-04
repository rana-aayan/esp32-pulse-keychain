#pragma once

// ============================================================================
// secrets.example.h — Credential Template for esp32-pulse-keychain
//
// Instructions:
//   1. Copy this file to `firmware/include/secrets.h`
//   2. Replace placeholder values with your HiveMQ Cloud / EMQX TLS credentials
//   3. NEVER commit `secrets.h` (it is listed in `.gitignore`)
// ============================================================================

// TLS MQTT Broker Configuration
#define MQTT_HOST "your-cluster-id.s1.eu.hivemq.cloud"
#define MQTT_PORT 8883
#define MQTT_USER "pulse_keychain_user"
#define MQTT_PASS "replace_with_strong_password"

// Optional Default Wi-Fi Fallback (used only if WiFiManager has no saved credentials)
// Leave as empty strings "" to always launch the captive portal on first boot.
#define WIFI_FALLBACK_SSID ""
#define WIFI_FALLBACK_PASS ""
