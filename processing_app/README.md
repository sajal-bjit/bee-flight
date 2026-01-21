# Bee Flight Controller - PID Tuning GUI

A Processing-based graphical interface for real-time PID tuning and flight control configuration.

## Features

- **Real-time Telemetry Visualization**
  - 3D orientation display (roll, pitch, yaw)
  - Live motor speed monitoring
  - Historical graphs for orientation tracking
  
- **PID Gain Tuning**
  - Individual sliders for all 9 PID parameters (3 axes × 3 gains)
  - Live update to flight controller
  - Visual feedback of changes
  
- **Flight Control**
  - Throttle control
  - Arm/Disarm buttons
  - Manual pitch/roll/yaw commands (keyboard)
  - Emergency stop capability
  
- **Status Monitoring**
  - Connection status
  - Battery level
  - Telemetry rate
  - System uptime
  - Armed status

## Requirements

### Software
- **Processing 4.x** - Download from [processing.org](https://processing.org/download)
- **Java ByteBuffer** (built-in)

### Processing Libraries (install via Processing IDE)
1. **UDP Library** by Stephane Cousot
   - Sketch → Import Library → Add Library → Search "UDP"
   
2. **ControlP5** by Andreas Schlegel
   - Sketch → Import Library → Add Library → Search "ControlP5"

## Installation

1. Install Processing 4.x
2. Open Processing IDE
3. Install required libraries:
   - Go to **Sketch → Import Library → Add Library**
   - Search and install "UDP"
   - Search and install "ControlP5"
4. Open `BeeFlightTuner.pde` in Processing
5. Click Run

## Configuration

### Flight Controller Connection

By default, the app connects to:
- **IP Address:** `192.168.4.1` (ESP32 AP mode default)
- **UDP Port:** `8888`
- **Local Port:** `9999`

To change these, edit the following lines in `BeeFlightTuner.pde`:

```java
String FLIGHT_CONTROLLER_IP = "192.168.4.1";
int UDP_PORT = 8888;
int LOCAL_PORT = 9999;
```

## Usage

### Connecting to Flight Controller

1. Power on the ESP32-C6 flight controller
2. Connect your computer to the WiFi network:
   - **SSID:** `BeeFlightController`
   - **Password:** `beeflight123`
3. Run the Processing app
4. Click **"Connect to FC"** button
5. Watch for telemetry data to appear

### PID Tuning

1. Start with conservative default gains (already set)
2. Move sliders to adjust individual PID parameters:
   - **Kp (Proportional):** Response strength to error
   - **Ki (Integral):** Accumulated error correction
   - **Kd (Derivative):** Damping/smoothing
3. Click **"Update PID Gains"** to send to flight controller
4. Observe orientation graphs for stability

**Tuning Tips:**
- Increase Kp until system responds quickly but oscillates
- Back off Kp slightly, then add Kd to dampen oscillations
- Add small Ki only if there's steady-state error
- Tune one axis at a time (start with roll/pitch, then yaw)

### Flight Control

**Arming:**
1. Set throttle to zero
2. Click **ARM** button
3. Status will show "ARMED" in green
4. Gradually increase throttle slider

**Manual Control (Keyboard):**
- **W/S:** Pitch forward/backward
- **A/D:** Roll left/right
- **Q/E:** Yaw left/right
- **Space:** Center all controls

**Emergency:**
- Click **DISARM** to immediately cut throttle and disarm

### Monitoring

**3D Orientation Display:**
- Real-time visualization of quadcopter attitude
- Red arm indicates front direction
- Cube rotates with actual orientation

**Motor Speed Bars:**
- Green = forward rotation
- Red = reverse rotation
- Height = magnitude (0-1000 range)

**Orientation Graphs:**
- Green line = Roll
- Red line = Pitch
- Shows last 200 samples (~20 seconds at 10Hz)

## Telemetry Data Format

The app receives UDP packets with the following structure (matches C struct):

```
Offset | Type    | Field
-------|---------|------------------
0      | float   | roll (degrees)
4      | float   | pitch (degrees)
8      | float   | yaw (degrees)
12     | int16   | motor1 speed
14     | int16   | motor2 speed
16     | int16   | motor3 speed
18     | int16   | motor4 speed
20     | uint8   | battery_percent
21     | uint8   | armed_status
22     | uint32  | uptime_ms
Total: 26 bytes
```

## Command Data Format

The app sends flight commands with this structure:

```
Offset | Type    | Field
-------|---------|------------------
0      | int16   | throttle (0-1000)
2      | int16   | roll (-1000 to +1000)
4      | int16   | pitch (-1000 to +1000)
6      | int16   | yaw (-1000 to +1000)
8      | uint8   | arm_disarm (1=arm, 0=disarm)
9      | uint32  | timestamp_ms
Total: 13 bytes
```

## Troubleshooting

### "DISCONNECTED" Status
- Check WiFi connection to `BeeFlightController`
- Verify flight controller is powered on
- Check IP address matches (default: 192.168.4.1)
- Firewall may be blocking UDP port 9999

### No Telemetry Data
- Flight controller may not be running telemetry task
- Check UDP port configuration (default: 8888)
- Verify telemetry is being sent at 10Hz from ESP32

### Libraries Not Found
- Install UDP library: Sketch → Import Library → Add Library
- Install ControlP5: Sketch → Import Library → Add Library
- Restart Processing IDE after installation

### Sliders Not Working
- ControlP5 may not be installed correctly
- Check Processing console for errors
- Try reinstalling ControlP5 library

## Development

### Adding New Features

The code is modular with these main functions:
- `drawOrientationDisplay()` - 3D visualization
- `drawMotorBars()` - Motor speed bars
- `drawTelemetryGraphs()` - Historical charts
- `parseTelemetry()` - Parse incoming UDP data
- `sendFlightCommand()` - Send commands to FC
- `sendPIDGains()` - Update PID parameters

### Custom PID Gain Packets

Currently, PID gains are sent via println (not implemented in UDP).
To implement, you'll need to:
1. Define a command packet type (e.g., `CMD_UPDATE_PID = 0x01`)
2. Create packet structure with all 9 gains
3. Update flight controller to parse PID update commands

## Safety Notes

⚠️ **IMPORTANT SAFETY WARNINGS:**

1. **Never arm motors with propellers attached during initial testing**
2. **Always test PID tuning with quadcopter secured/tied down**
3. **Keep throttle at ZERO when first arming**
4. **Emergency DISARM button should always be accessible**
5. **Do not tune PID gains during flight - land first**
6. **Unstable PID gains can cause violent oscillations**

## License

Part of the Bee Flight Controller project.

## Credits

- Processing Foundation - processing.org
- ControlP5 Library by Andreas Schlegel
- UDP Library by Stephane Cousot
