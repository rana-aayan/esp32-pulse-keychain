# Companion Mobile App — `esp32-pulse-keychain`

React Native (**Expo Dev Client**) companion app that automatically connects to `PulseKey-A` or `PulseKey-B` over **BLE (`react-native-ble-plx`)** and relays 2-byte pings across the internet via **Supabase Realtime / Push Notifications**.

---

## Why a Custom Dev Build Is Required (No Expo Go)

`react-native-ble-plx` requires native Android/iOS Bluetooth permissions and native modules that are **not bundled in Expo Go**. You must compile an **Expo Development Client / custom APK** using Expo Prebuild or EAS Build.

---

## Prerequisites

1. Node.js LTS (`>= 18`), npm/pnpm, and Android SDK (for local APK builds) or EAS CLI (`npm install -g eas-cli`).
2. Copy `.env.example` to `.env` inside `mobile/` and fill in your Supabase project credentials:
   ```powershell
   Copy-Item mobile\.env.example mobile\.env
   ```
3. Grant Android runtime permissions on first launch:
   - `BLUETOOTH_SCAN`, `BLUETOOTH_CONNECT` (Android 12+)
   - `ACCESS_FINE_LOCATION` (required for BLE scanning on Android `<= 11`)
   - `POST_NOTIFICATIONS` (for foreground service & incoming ping alerts)

---

## Custom Build & Run Workflow (PowerShell)

```powershell
Set-Location mobile
npm install
npx expo prebuild --platform android
npx expo run:android
```

*(For standalone release APKs via EAS: `eas build -p android --profile preview`.)*

---

## Background Auto-Reconnect & Android Foreground Service

To ensure switching on the keychain immediately auto-connects and relays pings even when your phone screen is locked:

1. **`bleManager.ts`:** Runs a continuous filtered scan for `PULSE_GATT_UUIDS.SERVICE` (`PulseKey-A` / `PulseKey-B`), saves the paired device ID, subscribes to `TX_NOTIFY` (`beb5483e-...`), and automatically re-initiates connection on unexpected disconnect.
2. **Android Foreground Service:** An ongoing low-priority notification keeps the JS/native BLE & Supabase Realtime bridge alive in the background so Android Doze mode does not suspend `ble-plx` notifications or `RX_WRITE` delivery.
3. **Cloud Relay (`cloudRelay.ts`):** Listens on the shared `EXPO_PUBLIC_PAIR_ROOM_ID` channel in Supabase Realtime (with push notification fallback to wake the app) and forwards incoming peer pings to `RX_WRITE` (`cba1d466-...`).
