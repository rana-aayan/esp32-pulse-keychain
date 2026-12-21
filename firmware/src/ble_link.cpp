#include "ble_link.h"

#include <NimBLEDevice.h>
#include <atomic>
#include <string>

namespace pulse_ble_link {
namespace {

NimBLEServer* g_server = nullptr;
NimBLECharacteristic* g_txNotify = nullptr;
NimBLECharacteristic* g_rxWrite = nullptr;

std::atomic<bool> g_connected{false};
std::atomic<bool> g_pingPending{false};
std::atomic<uint8_t> g_pingCode{0};
std::atomic<uint8_t> g_pingPattern{0};
std::atomic<bool> g_timeSyncPending{false};
std::atomic<uint32_t> g_timeSyncEpoch{0};
std::atomic<uint32_t> g_rxCount{0};

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo) override {
        g_connected.store(true);
        // Request power-friendly BLE connection interval (50..150 ms, slave latency 4, 5 s supervision)
        if (pServer) {
            pServer->updateConnParams(connInfo.getConnHandle(), 40, 120, 4, 500);
        }
    }

    void onDisconnect(NimBLEServer* /*pServer*/, NimBLEConnInfo& /*connInfo*/, int /*reason*/) override {
        g_connected.store(false);
        NimBLEDevice::startAdvertising();
    }
};

class RxCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& /*connInfo*/) override {
        const std::string val = pCharacteristic->getValue();
        if (val.empty()) {
            return;
        }
        g_rxCount.fetch_add(1);

        // Optional 5-byte wall-clock sync extension: [0xFE, uint32_le_epoch]
        if (val.size() == 5 && static_cast<uint8_t>(val[0]) == 0xFE) {
            const uint32_t epoch =
                static_cast<uint32_t>(static_cast<uint8_t>(val[1])) |
                (static_cast<uint32_t>(static_cast<uint8_t>(val[2])) << 8) |
                (static_cast<uint32_t>(static_cast<uint8_t>(val[3])) << 16) |
                (static_cast<uint32_t>(static_cast<uint8_t>(val[4])) << 24);
            if (epoch >= 1700000000UL) {
                g_timeSyncEpoch.store(epoch);
                g_timeSyncPending.store(true);
            }
            return;
        }

        // Standard 2-byte GATT contract: [ping_type, pattern_id]
        g_pingCode.store(static_cast<uint8_t>(val[0]));
        g_pingPattern.store(val.size() >= 2 ? static_cast<uint8_t>(val[1]) : 0);
        g_pingPending.store(true);
    }
};

ServerCallbacks g_serverCallbacks;
RxCallbacks g_rxCallbacks;

}  // namespace

bool BleLink::begin(const char* deviceName) {
    NimBLEDevice::init(deviceName);
    NimBLEDevice::setPower(ESP_PWR_LVL_P3);

    g_server = NimBLEDevice::createServer();
    if (!g_server) {
        initialized_ = false;
        return false;
    }
    g_server->setCallbacks(&g_serverCallbacks);

    NimBLEService* service = g_server->createService(pulse_ble::SERVICE_UUID);
    if (!service) {
        initialized_ = false;
        return false;
    }

    g_txNotify = service->createCharacteristic(
        pulse_ble::CHAR_TX_NOTIFY_UUID,
        NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ);

    g_rxWrite = service->createCharacteristic(
        pulse_ble::CHAR_RX_WRITE_UUID,
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);

    if (!g_txNotify || !g_rxWrite) {
        initialized_ = false;
        return false;
    }

    const uint8_t initPacket[pulse_ble::PACKET_LEN] = {
        static_cast<uint8_t>(pulse_ble::PingCode::HEARTBEAT),
        pulse_ble::BATTERY_UNKNOWN};
    g_txNotify->setValue(initPacket, pulse_ble::PACKET_LEN);
    g_rxWrite->setCallbacks(&g_rxCallbacks);

    g_server->start();

    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    if (!adv) {
        initialized_ = false;
        return false;
    }
    adv->addServiceUUID(pulse_ble::SERVICE_UUID);
    adv->setName(deviceName);
    adv->enableScanResponse(true);
    // Low-power friendly advertising interval (~250..400 ms)
    adv->setMinInterval(400);
    adv->setMaxInterval(640);

    initialized_ = adv->start();
    return initialized_;
}

void BleLink::shutdown() {
    if (!initialized_) {
        return;
    }
    NimBLEDevice::deinit(true);
    initialized_ = false;
    g_connected.store(false);
    g_server = nullptr;
    g_txNotify = nullptr;
    g_rxWrite = nullptr;
}

bool BleLink::isConnected() const {
    return g_connected.load();
}

uint32_t BleLink::rxCount() const {
    return g_rxCount.load();
}

bool BleLink::sendPing(pulse_ble::PingCode code, uint8_t batteryPct) {
    lastEventCode_ = static_cast<uint8_t>(code);
    if (!initialized_ || !g_txNotify) {
        return false;
    }
    const uint8_t pkt[pulse_ble::PACKET_LEN] = {lastEventCode_, batteryPct};
    g_txNotify->setValue(pkt, pulse_ble::PACKET_LEN);
    if (g_connected.load()) {
        return g_txNotify->notify();
    }
    return false;
}

void BleLink::updateBattery(uint8_t batteryPct) {
    if (!initialized_ || !g_txNotify) {
        return;
    }
    const uint8_t pkt[pulse_ble::PACKET_LEN] = {lastEventCode_, batteryPct};
    g_txNotify->setValue(pkt, pulse_ble::PACKET_LEN);
}

bool BleLink::pollIncomingPing(pulse_ble::PingCode& outCode, uint8_t& outPatternId) {
    if (!g_pingPending.exchange(false)) {
        return false;
    }
    outCode = static_cast<pulse_ble::PingCode>(g_pingCode.load());
    outPatternId = g_pingPattern.load();
    return true;
}

bool BleLink::pollTimeSync(uint32_t& outUnixEpoch) {
    if (!g_timeSyncPending.exchange(false)) {
        return false;
    }
    outUnixEpoch = g_timeSyncEpoch.load();
    return true;
}

}  // namespace pulse_ble_link
