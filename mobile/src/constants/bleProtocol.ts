/**
 * Shared BLE GATT Contract for esp32-pulse-keychain.
 * Keep strictly synchronized with `firmware/include/ble_protocol.h`.
 */

export const BLE_DEVICE_NAMES = {
  UNIT_A: 'PulseKey-A',
  UNIT_B: 'PulseKey-B',
} as const;

export const PULSE_GATT_UUIDS = {
  SERVICE: '4fafc201-1fb5-459e-8fcc-c5c9c331914b',
  /** Keychain -> Phone (NOTIFY): 2-byte packet [event_code, battery_pct] */
  TX_NOTIFY: 'beb5483e-36e1-4688-b7f5-ea07361b26a8',
  /** Phone -> Keychain (WRITE / WRITE_NR): 2-byte packet [ping_type, pattern_id] */
  RX_WRITE: 'cba1d466-344c-4be3-ab3f-189f80dd7518',
} as const;

export const BLE_PACKET_LENGTH = 2;
export const BATTERY_UNKNOWN = 0xff;

export enum PingCode {
  HEARTBEAT = 0x01,
  THINKING_OF_YOU = 0x02,
  URGENT_BUZZ = 0x03,
  ACK = 0x04,
}

export interface TxNotifyPacket {
  eventCode: PingCode;
  batteryPct: number;
}

export interface RxWritePacket {
  pingType: PingCode;
  patternId: number;
}
