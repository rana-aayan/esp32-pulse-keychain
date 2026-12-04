#pragma once

#include <cstdint>

namespace pulse_protocol {

/// Base MQTT namespace shared by paired units.
constexpr const char* TOPIC_ROOT = "pulse-keychain";

/// Topic format patterns:
///   Inbox (subscribe to own unit_id, publish to peer unit_id):
///     pulse-keychain/<unit_id>/inbox
///   Status (LWT / online presence & diagnostics):
///     pulse-keychain/<unit_id>/status
constexpr const char* TOPIC_INBOX_FMT = "pulse-keychain/%s/inbox";
constexpr const char* TOPIC_STATUS_FMT = "pulse-keychain/%s/status";

/// Maximum expected serialized JSON payload length in bytes.
constexpr uint16_t MAX_PAYLOAD_BYTES = 256;

/// Event types exchanged between paired units.
enum class PingType : uint8_t {
    HEARTBEAT = 0,       ///< Gentle pulse ("checking in" / periodic heartbeat)
    THINKING_OF_YOU = 1, ///< Double-pulse + heart/happy eye animation
    URGENT_BUZZ = 2,     ///< Triple strong pulse + alert eye animation
    ACK = 3              ///< Delivery acknowledgment sent back to originator
};

/// Convert PingType enum to its canonical wire string.
inline const char* pingTypeToString(PingType type) {
    switch (type) {
        case PingType::HEARTBEAT:       return "HEARTBEAT";
        case PingType::THINKING_OF_YOU: return "THINKING_OF_YOU";
        case PingType::URGENT_BUZZ:     return "URGENT_BUZZ";
        case PingType::ACK:             return "ACK";
        default:                        return "HEARTBEAT";
    }
}

/// JSON Payload Schema (published to `pulse-keychain/<peer_id>/inbox`):
///
/// ```json
/// {
///   "from": "unit_a",
///   "type": "THINKING_OF_YOU",
///   "pattern": 1,
///   "seq": 42,
///   "ts": 1733350000
/// }
/// ```
///
/// Field Reference:
/// - `from`    (string) : Originating UNIT_ID ("unit_a" or "unit_b")
/// - `type`    (string) : Canonical PingType name ("HEARTBEAT", "THINKING_OF_YOU", "URGENT_BUZZ", "ACK")
/// - `pattern` (uint8)  : Haptic/OLED pattern index (0..255)
/// - `seq`     (uint32) : Monotonic per-unit sequence number (used for deduplication and ACK matching)
/// - `ts`      (uint32) : Sender timestamp (Unix epoch seconds if NTP synced, or uptime seconds fallback)
struct PingPayload {
    char from[16];
    PingType type;
    uint8_t pattern;
    uint32_t seq;
    uint32_t ts;
};

}  // namespace pulse_protocol
