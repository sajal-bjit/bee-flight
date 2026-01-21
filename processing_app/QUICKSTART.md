# Bee Flight Controller - Processing App Quick Start

## 🚀 Quick Setup (5 Minutes)

### Step 1: Install Processing
1. Download Processing 4.x from [processing.org/download](https://processing.org/download)
2. Install and run Processing IDE

### Step 2: Install Libraries
In Processing IDE:
1. Click **Sketch → Import Library → Add Library...**
2. Search for **"UDP"** → Install "UDP" by Stephane Cousot
3. Search for **"ControlP5"** → Install "ControlP5" by Andreas Schlegel
4. Restart Processing IDE

### Step 3: Open the App
1. Navigate to `processing_app/` folder
2. Double-click `BeeFlightTuner.pde`
3. Click the **Run** button (▶) in Processing IDE

### Step 4: Connect to Flight Controller
1. Power on your ESP32-C6 flight controller
2. On your computer, connect to WiFi:
   - **Network Name:** `BeeFlightController`
   - **Password:** `beeflight123`
3. In the Processing app, click **"Connect to FC"**
4. You should see telemetry data appear within 2 seconds

---

## 📊 GUI Overview

```
┌────────────────────────────────────────────────────────────────────┐
│ Bee Flight Controller - PID Tuner          [CONNECTED] 10 Hz      │
├─────────────────┬──────────────────┬───────────────────────────────┤
│                 │                  │                               │
│   3D Orientation│   Motor Speeds   │   PID TUNING                  │
│                 │                  │                               │
│     [Cube]      │   M1  M2  M3  M4 │   Roll                        │
│                 │   ║   ║   ║   ║  │   ├── Kp [====░░░░] 1.0      │
│   Roll:  0.0°   │   ║   ║   ║   ║  │   ├── Ki [░░░░░░░░] 0.0      │
│   Pitch: 0.0°   │   ║   ║   ║   ║  │   └── Kd [═░░░░░░░] 0.1      │
│   Yaw:   0.0°   │   500 500 500 500│                               │
│                 │                  │   Pitch                       │
│                 │                  │   ├── Kp [====░░░░] 1.0      │
├─────────────────┴──────────────────┤   ├── Ki [░░░░░░░░] 0.0      │
│                                    │   └── Kd [═░░░░░░░] 0.1      │
│   Orientation History              │                               │
│   ┌─────────────────────────────┐  │   Yaw                         │
│   │    /\/\/\  Roll (green)     │  │   ├── Kp [══════░░] 2.0      │
│   │   /      \ Pitch (red)      │  │   ├── Ki [░░░░░░░░] 0.0      │
│   └─────────────────────────────┘  │   └── Kd [░░░░░░░░] 0.0      │
│                                    │                               │
│                                    │   [Update PID Gains]          │
│                                    │                               │
│                                    │   FLIGHT CONTROL              │
│                                    │   Throttle [░░░░░░░] 0        │
│                                    │   [ARM]     [DISARM]          │
│                                    │   Status: DISARMED            │
└────────────────────────────────────┴───────────────────────────────┘
│ Battery: 100%  │  Uptime: 00:05:23  │  Last Telemetry: 45 ms ago  │
└────────────────────────────────────────────────────────────────────┘
```

---

## 🎮 Controls

### Mouse Controls
- **PID Sliders:** Click and drag to adjust gains
- **Throttle Slider:** Click and drag to set motor power
- **Buttons:** Click to execute commands

### Keyboard Controls (Manual Flight)
| Key | Action |
|-----|--------|
| `W` | Pitch forward |
| `S` | Pitch backward |
| `A` | Roll left |
| `D` | Roll right |
| `Q` | Yaw left |
| `E` | Yaw right |
| `Space` | Center all controls |

---

## 🔧 PID Tuning Workflow

### Beginner's Tuning Process

**Step 1: Secure the Quadcopter**
- ⚠️ Remove propellers or tie down the quadcopter
- Never tune with free-flying quadcopter

**Step 2: Start with Roll**
1. Set all gains to zero: `Kp=0, Ki=0, Kd=0`
2. Increase **Roll Kp** slowly until quadcopter responds to tilt
   - Watch 3D orientation cube
   - Look for quick return to level
3. If it oscillates, reduce Kp by 20%
4. Add **Roll Kd** to dampen oscillations (start with Kd = Kp/10)
5. Fine-tune until smooth and stable
6. Click **"Update PID Gains"**

**Step 3: Tune Pitch (Same Process)**
1. Use same values as Roll to start
2. Adjust if needed (pitch may be different due to weight distribution)

**Step 4: Tune Yaw**
1. Start with **Yaw Kp = 2.0** (usually needs more aggressive response)
2. Yaw typically doesn't need Ki or Kd
3. Increase until yaw holds position well

**Step 5: Add Integral (Optional)**
- Only add Ki if there's steady-state error (constant drift)
- Start very small: Ki = 0.01
- Watch for wind-up (sudden jerks) - reduce if this happens

### Visual Indicators

**3D Orientation Cube:**
- Should smoothly return to level when tilted
- No oscillations or vibrations
- Red arm always points forward

**Orientation Graphs:**
- Smooth curves = good tuning
- Jagged/oscillating = reduce Kp or increase Kd
- Slow response = increase Kp
- Overshoot = reduce Kp or increase Kd

**Motor Speed Bars:**
- Should pulse evenly when correcting
- Violent swings = unstable PID gains
- One motor always different = mechanical issue

---

## ⚠️ Safety Checklist

Before arming motors:

- [ ] Quadcopter is secured or propellers removed
- [ ] Battery is fully charged
- [ ] All motor connections are correct
- [ ] PID gains are conservative (not too aggressive)
- [ ] Throttle is at ZERO
- [ ] Emergency DISARM button is ready
- [ ] Clear space around quadcopter

---

## 🐛 Troubleshooting

### "DISCONNECTED" - No Telemetry

**Problem:** App shows DISCONNECTED, no data appears

**Solutions:**
1. Check WiFi connection to `BeeFlightController`
2. Verify flight controller is powered on
3. Try clicking "Connect to FC" button
4. Check Windows Firewall isn't blocking UDP port 9999
5. Verify IP address is `192.168.4.1` (default ESP32 AP)

### Sliders Don't Move

**Problem:** Can't adjust PID sliders

**Solutions:**
1. Install ControlP5 library properly
2. Restart Processing IDE after installing libraries
3. Check Processing console for errors (Ctrl+Shift+C)

### No 3D Cube Rotation

**Problem:** Orientation cube doesn't rotate

**Solutions:**
1. Flight controller may not be sending telemetry
2. Check IMU is initialized on ESP32 (check serial monitor)
3. Verify telemetry packet structure matches
4. Check "Last Telemetry" time in status bar

### Motors Not Responding

**Problem:** Throttle slider moves but motors don't spin

**Solutions:**
1. Motors must be ARMED first (click ARM button)
2. Flight controller may have safety lockout
3. Check motor connections on hardware
4. Verify PWM signals from ESP32 (oscilloscope)

### Violent Oscillations

**Problem:** Quadcopter shakes violently when armed

**Solutions:**
1. **IMMEDIATELY DISARM**
2. Reduce all Kp gains by 50%
3. Start tuning process over with lower gains
4. Check propellers are balanced and secure
5. Verify IMU is mounted solidly (no vibration)

---

## 📡 Network Configuration

### Default Settings
```
ESP32 Access Point:
  SSID: BeeFlightController
  Password: beeflight123
  IP Address: 192.168.4.1
  
UDP Ports:
  Flight Controller: 8888
  Processing App: 9999
```

### Custom Configuration

To change WiFi or UDP settings, edit both:

**1. Flight Controller** (`src/main.c`):
```c
flight_wifi_config_t wifi_config = {
    .ssid = "YOUR_CUSTOM_SSID",
    .password = "YOUR_PASSWORD",
    .channel = 6,
    .max_connections = 1
};
```

**2. Processing App** (`BeeFlightTuner.pde`):
```java
String FLIGHT_CONTROLLER_IP = "192.168.4.1";
int UDP_PORT = 8888;
```

---

## 💾 Saving PID Settings

Currently, PID gains must be manually saved to the flight controller's NVS (non-volatile storage).

**To save current gains permanently:**
1. Use serial console to ESP32
2. Send command: `save_pid_gains`
3. Gains will persist across reboots

**Future Feature:** Click "Save to FC" button to automatically store in NVS.

---

## 📝 Tips & Tricks

1. **Start Conservative:** Default gains are intentionally low for safety
2. **One Parameter at a Time:** Change only one slider, test, then move to next
3. **Use Graphs:** Watch orientation history to see tuning effects
4. **Record Values:** Write down good PID values for different conditions
5. **Test Incrementally:** Small changes, frequent tests
6. **Different Conditions:** PID may need adjustment for different batteries, props, or payloads

---

## 🎯 Next Steps

Once PID tuning is complete:

1. **Test hover stability** - Gradually increase throttle
2. **Tune for different flight modes** - Save multiple PID profiles
3. **Add autonomous features** - GPS waypoints, altitude hold
4. **Build mobile app** - Flutter/React Native for smartphone control
5. **Data logging** - Record flight telemetry for analysis

---

## 📚 Additional Resources

- [PID Tuning Guide (Video)](https://www.youtube.com/results?search_query=quadcopter+pid+tuning)
- [Processing Documentation](https://processing.org/reference)
- [ControlP5 Reference](http://www.sojamo.de/libraries/controlP5/)
- [Bee Flight Controller Architecture](../architecture.md)

---

**Ready to fly? Start with safety first, tune slowly, and enjoy the process!** 🐝✈️
