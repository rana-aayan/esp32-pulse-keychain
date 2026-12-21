#pragma once

#include <cstdint>

#include "ble_protocol.h"

namespace pulse_ble_link {

/// Non-blocking NimBLE GATT server & auto-advertising bridge.
/// Keeps the locked 2-byte GATT contract in `ble_protocol.h` intact,
/// plus accepts an optional 5-byte `[0xFE, unix_epoch_le32]` time sync frame on RX_WRITE.
class BleLink {
public:
    bool begin(const char* deviceName);
    void shutdown();

    bool isInitialized() const { return initialized_; }
    bool isConnected() const;
    uint32_t rxCount() const;

    /// Send a 2-byte `[event_code, battery_pct]` TX_NOTIFY packet to the companion phone.
    bool sendPing(pulse_ble::PingCode code, uint8_t batteryPct);

    /// Refresh the readable TX_NOTIFY battery value without triggering a ping event.
    void updateBattery(uint8_t batteryPct);

    /// Poll for an incoming 2-byte ping from RX_WRITE.
    bool pollIncomingPing(pulse_ble::PingCode& outCode, uint8_t& outPatternId);

    /// Poll for an optional 5-byte `[0xFE, epoch_le32]` wall-clock sync frame from RX_WRITE.
    bool pollTimeSync(uint32_t& outUnixEpoch);

private:
    bool initialized_ = false;
    uint8_t lastEventCode_ = static_cast<uint8_t>(pulse_ble::PingCode::HEARTBEAT);
};

}  // namespace pulse_ble_link
