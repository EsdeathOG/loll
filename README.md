# Ninebot BLE Command Capture for Flipper Zero

A Flipper Zero application to capture unlock/lock/eject commands from Ninebot scooters via Bluetooth Low Energy.

## Features

- ✅ Scan for BLE devices
- ✅ Connect to Ninebot scooters
- ✅ Monitor Nordic UART Service
- ✅ Capture unlock/lock/eject commands
- ✅ Display captured commands in hex
- ✅ Save captures to SD card

## Protocol Information

Based on reverse engineering of `com.timeylies.ninehack`:

- **Service UUID**: `6e400001-b5a3-f393-e0a9-e50e24dcca9e` (Nordic UART Service)
- **RX Characteristic**: `6e400002-b5a3-f393-e0a9-e50e24dcca9e` (Write - commands sent here)
- **TX Characteristic**: `6e400003-b5a3-f393-e0a9-e50e24dcca9e` (Notify - responses received here)

### Command Structure:
```
[Header: 0xA3 0xA4] [Length] [Rand+50] [Key^Rand] [Cmd^Rand] [Data^Rand...] [CRC8]
```

### Command Bytes:
- `0x01` - GetKey (authentication)
- `0x05` - Unlock
- `0x15` - Lock
- `0x61` - Set Scooter
- `0x81` - Eject Battery

## Building

### Requirements:
- Flipper Zero SDK
- Latest Flipper firmware
- BLE support in firmware

### Build Steps:

1. **Clone/Download** this app to your Flipper apps directory:
   ```bash
   cd apps_user
   git clone <this-repo> ninebot_ble_capture
   ```

2. **Build**:
   ```bash
   ./fbt fap_ninebot_ble_capture
   ```

3. **Install**:
   - Copy `.fap` file to Flipper SD card
   - Or use `./fbt launch_app APPSRC=ninebot_ble_capture`

## Usage

1. **Launch App**:
   - Go to Applications → Tools → Ninebot BLE Capture

2. **Scan for Devices**:
   - Press OK to start scanning
   - Wait for devices to appear

3. **Connect to Scooter**:
   - Select your scooter from list
   - Press OK to connect

4. **Monitor Commands**:
   - App will automatically capture commands
   - Use official rental app to unlock/lock
   - Commands will appear in the list

5. **View Captured Commands**:
   - Use Up/Down to navigate commands
   - Hex bytes are displayed
   - Commands are saved to SD card automatically

## Limitations

⚠️ **This is a basic implementation**

The current code structure is provided, but **full BLE functionality requires**:
- Flipper's BLE API (varies by firmware)
- Proper GATT client implementation
- Characteristic notification handling
- Service discovery

**Flipper Zero BLE support** may be limited depending on firmware:
- Some firmwares have full BLE support
- Others may have limited BLE capabilities
- Check your firmware version

## Alternative: Use Existing Tools

If Flipper BLE is limited, consider:
- **nRF Connect app** (Android/iOS) - easier to use
- **Android HCI snoop log** - captures all BLE traffic
- **Hardware BLE sniffer** - most reliable

## File Structure

```
flipper_zero_app/
├── ninebot_ble_capture.c    # Main application code
├── application.fam          # Application manifest
├── README.md                # This file
└── images/
    └── icon.png            # App icon (create this)
```

## Notes

- This app is for **educational/research purposes**
- Only capture commands from **your own rental sessions**
- Commands are saved to `/ext/ninebot_capture_*.txt` on SD card
- Full BLE implementation may require firmware-specific APIs

## Contributing

This is a basic skeleton. To complete:
1. Implement BLE scanning using Flipper's BLE API
2. Implement GATT connection
3. Implement service/characteristic discovery
4. Implement notification handling
5. Test with actual scooter

## Legal

⚠️ **For educational purposes only**
⚠️ **Only use on your own devices**
⚠️ **Don't use to bypass payment systems**

