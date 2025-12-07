# Building Ninebot BLE Capture for Flipper Zero

## Prerequisites

1. **Flipper Zero** with latest firmware
2. **Flipper Zero SDK** installed
3. **BLE Support** in your firmware (check firmware version)

## Step 1: Check BLE Support

Flipper Zero BLE support varies by firmware:
- **Official Firmware**: Limited BLE support
- **Unleashed Firmware**: Better BLE support
- **RogueMaster**: May have BLE plugins

Check if your firmware has BLE APIs available.

## Step 2: Setup Development Environment

### Install Flipper SDK:

```bash
# Clone Flipper Zero firmware
git clone https://github.com/flipperdevices/flipperzero-firmware.git
cd flipperzero-firmware

# Setup environment
./fbt
```

### Add This App:

```bash
cd applications_user
# Copy this app folder here
cp -r /path/to/ninebot_ble_capture .
```

## Step 3: Complete BLE Implementation

The provided code is a **skeleton**. You need to implement:

### 1. BLE Scanning:
```c
// Use Flipper's BLE API (if available)
// Example structure:
void start_ble_scan(NinebotApp* app) {
    // Implement BLE scanning
    // Populate device list
    // Update UI
}
```

### 2. GATT Connection:
```c
void connect_to_device(NinebotApp* app, const char* address) {
    // Connect via GATT
    // Discover services
    // Find Nordic UART Service
}
```

### 3. Service Discovery:
```c
void discover_services(NinebotApp* app) {
    // Find service: 6e400001-b5a3-f393-e0a9-e50e24dcca9e
    // Find RX characteristic: 6e400002-b5a3-f393-e0a9-e50e24dcca9e
    // Find TX characteristic: 6e400003-b5a3-f393-e0a9-e50e24dcca9e
}
```

### 4. Notification Handling:
```c
void enable_notifications(NinebotApp* app) {
    // Enable notifications on TX characteristic
    // Set up callback for received data
}
```

### 5. Command Capture:
```c
void on_characteristic_changed(uint8_t* data, uint16_t len) {
    // Check if it's a Ninebot command (starts with A3 A4)
    // Save to capture buffer
    // Update UI
}
```

## Step 4: Build

```bash
# Build the app
./fbt fap_ninebot_ble_capture

# Output will be in: build/f7-firmware-D/.extapps/ninebot_ble_capture.fap
```

## Step 5: Install

### Method 1: Copy to SD Card
```bash
# Copy .fap file to Flipper SD card
cp build/f7-firmware-D/.extapps/ninebot_ble_capture.fap /path/to/flipper/sd/extapps/
```

### Method 2: Use FBT Launch
```bash
./fbt launch_app APPSRC=ninebot_ble_capture
```

## Step 6: Test

1. **Launch app** on Flipper
2. **Scan for devices**
3. **Connect to scooter**
4. **Use official app** to unlock
5. **Check captured commands**

## Troubleshooting

### Problem: BLE API Not Available

**Solution**:
- Check firmware version
- Try custom firmware (Unleashed/RogueMaster)
- BLE may not be fully implemented in your firmware

### Problem: Can't Find Nordic UART Service

**Solution**:
- Verify scooter uses this service
- Check UUIDs match
- Some scooters use different UUIDs

### Problem: No Commands Captured

**Solution**:
- Make sure notifications are enabled
- Check if official app is actually sending commands
- Verify connection is active
- Check log for errors

## Alternative Implementation

If Flipper's BLE API is limited, consider:

1. **Use Flipper as BLE Sniffer** (if firmware supports)
2. **Bridge to Computer** - forward BLE data to PC
3. **Use Other Tools** - nRF Connect, HCI snoop, hardware sniffer

## Notes

- Flipper Zero BLE support is **still evolving**
- APIs may change between firmware versions
- Some features may require custom firmware
- This app may need updates for your firmware version

## Resources

- Flipper Zero Firmware: https://github.com/flipperdevices/flipperzero-firmware
- Flipper Zero Docs: https://docs.flipperzero.one/
- BLE Protocol Info: See `app_flow_explanation.md` in main directory

Good luck! 🐬

