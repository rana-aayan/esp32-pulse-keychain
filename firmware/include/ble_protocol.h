#pragma once

#include <cstdint>

namespace pulse_ble {

/// Advertising device names for paired keychain units.
/// Keep strictly synchronized with `mobile/src/constants/bleProtocol.ts`.
constexpr const char* DEVICE_NAME_A = "PulseKey-A";
constexpr const char* DEVICE_NAME_B = "PulseKey-B";

/// Primary BLE GATT Service UUID.
constexpr const char* SERVICE_UUID = "4fafc201-1fb5-459e-8fcc-c5c9c331914b";

/// TX_NOTIFY Characteristic (Keychain -> Phone, NOTIFY):
/// 2-byte payload: [event_code, battery_pct]
/// - byte 0: PingEventCode (0x01..0x04)
/// - byte 1: battery_pct (0..100, or 0xFF if battery ADC divider is not populated)
constexpr const char* CHAR_TX_NOTIFY_UUID = "beb5483e-36e1-4688-b7f5-ea07361b26a8";

/// RX_WRITE Characteristic (Phone -> Keychain, WRITE / WRITE_NR):
/// 2-byte payload: [ping_type, pattern_id]
/// - byte 0: PingEventCode (0x01..0x04)
/// - byte 1: pattern_id (0x00..0xFF haptic/OLED pattern variant)
constexpr const char* CHAR_RX_WRITE_UUID = "cba1d466-344c-4be3-ab3f-189f80dd7518";

/// Fixed GATT packet length in bytes for both TX_NOTIFY and RX_WRITE.
constexpr uint8_t PACKET_LEN = 2;
constexpr uint8_t BATTERY_UNKNOWN = 0xFF;

/// Shared Ping / Event codes exchanged over BLE and the cloud relay.
enum class PingCode : uint8_t {
    HEARTBEAT       = 0x01, ///< Single press / gentle heartbeat pulse
    THINKING_OF_YOU = 0x02, ///< Double press / warm double pulse + eyes animation
    URGENT_BUZZ     = 0x03, ///< Long press / strong alert buzz
    ACK             = 0x04  ///< Delivery acknowledgment back to sender
};

/// 2-byte Keychain -> Phone notification frame.
struct TxNotifyPacket {
    uint8_t eventCode;
    uint8_t batteryPct;
};

/// 2-byte Phone -> Keychain command frame.
struct RxWritePacket {
    uint8_t pingType;
    uint8_t patternId;
};

}  // namespace pulse_ble
