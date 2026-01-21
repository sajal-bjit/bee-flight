# Bee Flight Control - Android App

A Flutter-based mobile flight control application for the Bee Quadcopter.

## Features

- ✈️ **Dual Joystick Control** - Intuitive touch-based flight controls
- 📊 **Real-time Telemetry** - Live orientation, motor speeds, battery status
- 🛡️ **Safety Controls** - ARM/DISARM and Emergency Stop buttons
- 📡 **WiFi Communication** - Direct UDP connection to flight controller
- ⚡ **50Hz Command Rate** - Smooth, responsive control

## Screenshots

```
┌─────────────────────────────────────────┐
│  Bee Flight Control        [WiFi] CONN  │
├─────────────────────────────────────────┤
│  Roll: 0.0°  Pitch: 0.0°  Yaw: 0.0°    │
│  [M1] [M2] [M3] [M4]  🔋 100% DISARMED │
├────────────┬────────────────────────────┤
│            │                            │
│   [○]      │            [○]             │
│  Throttle/ │           Roll/            │
│    Yaw     │           Pitch            │
│            │                            │
├────────────┴────────────────────────────┤
│  [ARM]              [🚨 EMERGENCY STOP] │
└─────────────────────────────────────────┘
```

## Installation

### Prerequisites
- Flutter SDK 3.0 or higher
- Android Studio or VS Code with Flutter plugin
- Android device or emulator (Android 6.0+)

### Setup

1. **Install Flutter**
   ```bash
   # Visit flutter.dev for installation instructions
   ```

2. **Clone the Project**
   ```bash
   cd bee-flight/mobile_app/bee_flight_control
   ```

3. **Install Dependencies**
   ```bash
   flutter pub get
   ```

4. **Run on Device**
   ```bash
   flutter run
   ```

## Build APK

### Debug APK
```bash
flutter build apk --debug
# Output: build/app/outputs/flutter-apk/app-debug.apk
```

### Release APK
```bash
flutter build apk --release
# Output: build/app/outputs/flutter-apk/app-release.apk
```

Install on device:
```bash
adb install build/app/outputs/flutter-apk/app-release.apk
```

## Usage

### 1. Connect to Flight Controller

1. Power on ESP32-C6 flight controller
2. On Android device, connect to WiFi:
   - **SSID:** `BeeFlightController`
   - **Password:** `beeflight123`
3. Open the Bee Flight Control app
4. Wait for "CONNECTED" status (top-right)

### 2. Flight Controls

**Left Joystick (Throttle/Yaw):**
- **Up/Down:** Increase/Decrease throttle (vertical)
- **Left/Right:** Yaw rotation

**Right Joystick (Roll/Pitch):**
- **Left/Right:** Roll (bank left/right)
- **Up/Down:** Pitch (forward/backward)

**Auto-Center:**
- Right joystick returns to center when released
- Left joystick maintains throttle position

### 3. Arming Procedure

⚠️ **SAFETY FIRST**
- Ensure propellers are removed or quadcopter is secured
- Clear area around quadcopter

**To ARM:**
1. Ensure throttle is at zero (bottom position)
2. Tap **ARM** button (turns red)
3. Status shows "ARMED"
4. Gradually increase throttle

**To DISARM:**
- Tap **DISARM** button
- Throttle automatically goes to zero

**Emergency Stop:**
- Tap red **EMERGENCY STOP** button
- Instantly disarms and zeros all controls

### 4. Telemetry Display

**Top Panel shows:**
- **Roll/Pitch/Yaw:** Current orientation in degrees
- **Motor Bars (M1-M4):** Real-time motor speeds
  - Green = positive rotation
  - Red = negative rotation
  - Height = speed magnitude
- **Battery:** Percentage remaining
- **Status:** ARMED or DISARMED

**Connection Status:**
- **Green WiFi icon:** Connected (telemetry < 2s old)
- **Red WiFi icon:** Disconnected (no recent telemetry)

## Network Configuration

### Default Settings
```dart
Flight Controller IP: 192.168.4.1
UDP Port (FC):        8888
UDP Port (App):       9999
Command Rate:         50 Hz (20ms intervals)
```

### Change IP Address

Edit `lib/network.dart`:
```dart
static const String fcIpAddress = '192.168.4.1';  // Change this
static const int fcPort = 8888;
```

## Permissions

The app requires these Android permissions:
- **INTERNET** - UDP communication
- **ACCESS_WIFI_STATE** - WiFi status checking
- **CHANGE_WIFI_STATE** - WiFi connection management

Already configured in `android/app/src/main/AndroidManifest.xml`

## Troubleshooting

### "DISCONNECTED" Status

**Problem:** Red WiFi icon, no telemetry

**Solutions:**
1. Check WiFi connection to `BeeFlightController`
2. Verify flight controller is powered on and running
3. Check IP address matches (default: 192.168.4.1)
4. Restart app and reconnect

### Joystick Not Responding

**Problem:** Touch input not working

**Solutions:**
1. Ensure you're touching inside the circular joystick area
2. Try restarting the app
3. Check device touch screen is working (test in other apps)

### No Motor Response

**Problem:** Motors not spinning when armed

**Solutions:**
1. Verify **ARMED** status is showing
2. Check throttle is above zero
3. Verify motor connections on hardware
4. Check flight controller serial output for errors

### Delayed Response

**Problem:** Laggy controls

**Solutions:**
1. Move closer to flight controller (WiFi range)
2. Reduce WiFi interference (turn off other devices)
3. Check phone performance (close other apps)
4. Verify command rate is 50Hz (check code)

## Development

### Project Structure
```
lib/
├── main.dart       # Main app UI and flight controls
└── network.dart    # UDP communication and data structures
```

### Data Structures

**Flight Command (to FC):**
```dart
{
  throttle: 0-1000,
  roll: -1000 to +1000,
  pitch: -1000 to +1000,
  yaw: -1000 to +1000,
  arm_disarm: bool,
  timestamp: uint32
}
Total: 13 bytes
```

**Telemetry Data (from FC):**
```dart
{
  roll: float,
  pitch: float,
  yaw: float,
  motor1-4: int16,
  battery_percent: uint8,
  armed: bool,
  uptime_ms: uint32
}
Total: 26 bytes
```

### Adding Features

**To add PID tuning UI:**
1. Create new screen in `lib/pid_tuning_screen.dart`
2. Add navigation button in main screen
3. Implement sliders for Kp, Ki, Kd gains
4. Create PID update command structure
5. Send via UDP to flight controller

**To add graphs:**
1. Add `fl_chart` package to `pubspec.yaml`
2. Store telemetry history (List<TelemetryData>)
3. Create chart widget with historical data
4. Update every telemetry packet

## Safety Notes

⚠️ **CRITICAL SAFETY WARNINGS:**

1. **Never fly without testing controls first**
2. **Always remove propellers for initial testing**
3. **Emergency stop button must be accessible at all times**
4. **Do not fly indoors or near people**
5. **Check battery level before flight**
6. **WiFi disconnection = automatic motor shutdown (on FC side)**
7. **Always have visual line of sight**

## Known Limitations

- **WiFi Range:** ~50 meters (typical)
- **Latency:** 20-100ms depending on WiFi conditions
- **No obstacle avoidance**
- **Single-client only** (one phone connected at a time)
- **iOS not tested** (but should work with minor changes)

## Future Enhancements

- [ ] PID tuning interface
- [ ] Flight mode selection (Stabilize, Acro, Altitude Hold)
- [ ] Waypoint navigation
- [ ] Flight data recording
- [ ] Video feed integration
- [ ] Compass/heading display
- [ ] Altitude graph
- [ ] Multi-device support

## License

Part of the Bee Flight Controller project.

## Support

For issues or questions:
- Check flight controller logs via USB serial
- Verify UDP packets with Wireshark
- Test WiFi connection with ping

---

**Fly safe! 🐝✈️**
