# Zephyr BLE Test - ESP32-S3

Simple BLE (Bluetooth Low Energy) test application for ESP32-S3 using Zephyr RTOS. Implements a custom GATT service with notifications.

## Features
- BLE GATT server
- Custom 128-bit UUID service
- Characteristic with read and notify properties
- Counter notification every 2 seconds
- Connection status monitoring
- MAC address display

## Hardware
- ESP32-S3 DevKitC

## BLE Service
- **Service UUID:** `12345678-1234-5678-1234-56789abcdef0`
- **Characteristic UUID:** `12345678-1234-5678-1234-56789abcdef1`
- **Properties:** Read, Notify
- **Value:** 8-bit counter (increments every 2 seconds)

## Build & Flash
```bash
west build -b esp32s3_devkitc/esp32s3/procpu -p
west flash
west espressif monitor
```

## Expected Output
```
========================================
===  ESP32 BLE TEST APPLICATION  ===
========================================

✓ Bluetooth initialized
✓ MAC Address: 98:88:E0:10:1F:2E
✓ Advertising started
✓ Device name: ESP32Test
✓ Ready for connections!

[2] Counter: 1 | Connected: NO  | Notify: NO 
✓ CONNECTED: XX:XX:XX:XX:XX:XX
Notifications ENABLED
[4] Counter: 2 | Connected: YES | Notify: YES
    → Notification sent: 2
```

## Testing with Mobile App

### Using nRF Connect (Android/iOS)
1. Install "nRF Connect for Mobile"
2. Open app and tap "SCAN"
3. Find device "ESP32Test"
4. Tap "CONNECT"
5. Expand "Unknown Service" (12345678...)
6. Tap notify icon (⬇️) on the characteristic
7. See counter updates every 2 seconds

### Using Python Script
```bash
python3 test_ble.py
```
