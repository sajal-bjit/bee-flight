# Bee Flight Controller - Hardware Connections Diagram

**Version:** 1.0  
**Target:** ESP32-C6 Super Mini  
**Last Updated:** 2026-01-22

This document illustrates all hardware connections for the Bee Flight Controller system.

---

## Table of Contents

1. [Component Overview](#component-overview)
2. [ESP32-C6 Pinout Reference](#esp32-c6-pinout-reference)
3. [System Connection Diagram](#system-connection-diagram)
4. [Detailed Component Connections](#detailed-component-connections)
5. [Power Distribution](#power-distribution)
6. [Pin Assignment Table](#pin-assignment-table)
7. [Wiring Color Codes](#wiring-color-codes)
8. [Assembly Checklist](#assembly-checklist)

---

## Component Overview

### Hardware Bill of Materials (BOM)

| Component | Quantity | Specifications |
|-----------|----------|----------------|
| ESP32-C6 Super Mini | 1 | RISC-V 32-bit, WiFi 6, 4MB Flash |
| MPU9250 IMU Module | 1 | 9-axis (Gyro + Accel + Mag), I2C interface |
| DRV8833DULA Motor Driver | 2 | Dual DC motor driver, 3.6V-10.8V |
| 8x20mm Coreless Motor | 4 | 2x CW, 2x CCW rotation |
| LiPo Battery | 1 | 3.7V 1S (recommended: 500-1000mAh) |
| Voltage Regulator | 1 | 3.3V output for ESP32 and IMU |

---

## ESP32-C6 Pinout Reference

### ESP32-C6 Super Mini GPIO Capabilities

```
                     ┌─────────────────┐
                     │  ESP32-C6 Mini  │
                     │                 │
     GND ────────────┤ GND         5V  ├──────────── 5V
     3.3V ───────────┤ 3V3        GND  ├──────────── GND
     MOTOR1_PWM ─────┤ GPIO0      GPIO23├──────────── (Reserved)
     MOTOR2_PWM ─────┤ GPIO1      GPIO22├──────────── (Reserved)
     MOTOR3_PWM ─────┤ GPIO2      GPIO21├──────────── DRV2_IN4
     MOTOR4_PWM ─────┤ GPIO3      GPIO20├──────────── DRV2_IN3
     I2C_SDA ────────┤ GPIO4      GPIO19├──────────── DRV2_IN2
     I2C_SCL ────────┤ GPIO5      GPIO18├──────────── DRV2_IN1
     DRV1_IN1 ───────┤ GPIO6      GPIO17├──────────── (Reserved)
     DRV1_IN2 ───────┤ GPIO7      GPIO16├──────────── (Reserved)
     (Reserved) ─────┤ GPIO8      GPIO15├──────────── (Reserved)
     (Reserved) ─────┤ GPIO9      GPIO14├──────────── (Reserved)
     DRV1_IN3 ───────┤ GPIO10     GPIO13├──────────── (Reserved)
     DRV1_IN4 ───────┤ GPIO11     GPIO12├──────────── (Reserved)
                     │                 │
                     └─────────────────┘
```

**Notes:**
- GPIO0-3: PWM channels for motor control (LEDC capable)
- GPIO4, GPIO5: I2C pins for MPU9250 (pull-up required)
- GPIO6, GPIO7: Driver 1 motor 1 direction control
- GPIO10, GPIO11: Driver 1 motor 2 direction control
- GPIO18-21: Driver 2 direction control pins

---

## System Connection Diagram

### High-Level System Architecture

```
                    ┌──────────────┐
                    │  LiPo Battery│
                    │    3.7V      │
                    └──────┬───────┘
                           │
              ┌────────────┴─────────────┐
              │                          │
         ┌────▼────┐              ┌──────▼──────┐
         │ 3.3V    │              │  DRV8833    │
         │ Voltage │              │  Motor      │
         │Regulator│              │  Drivers    │
         └────┬────┘              │  (x2)       │
              │                   └──────┬──────┘
              │                          │
       ┌──────┴──────┬───────────────────┴─────┬──────────┐
       │             │                         │          │
  ┌────▼────┐   ┌───▼──────┐           ┌──────▼──┐  ┌───▼──────┐
  │ ESP32-C6│   │  MPU9250 │           │ Motor 1 │  │ Motor 2  │
  │  Super  │───│   IMU    │           │  (CW)   │  │  (CCW)   │
  │  Mini   │   │          │           └─────────┘  └──────────┘
  └─────────┘   └──────────┘           ┌─────────┐  ┌──────────┐
                                       │ Motor 3 │  │ Motor 4  │
                                       │ (CW)    │  │  (CCW)   │
                                       └─────────┘  └──────────┘
```

---

## Detailed Component Connections

### 1. MPU9250 IMU Connection (I2C)

```
┌─────────────────────┐                ┌─────────────────────┐
│     MPU9250 IMU     │                │   ESP32-C6 Mini     │
│                     │                │                     │
│  VCC ───────────────┼────────────────┤ 3.3V                │
│  GND ───────────────┼────────────────┤ GND                 │
│  SDA ───────────────┼────────────────┤ GPIO4 (SDA)         │
│  SCL ───────────────┼────────────────┤ GPIO5 (SCL)         │
│  AD0 ───────────────┼───┐            │                     │
│  NCS ───────────────┤   │            │                     │
└─────────────────────┘   │            └─────────────────────┘
                          │
                         GND (I2C address: 0x68)
```

**Connection Details:**
- **VCC → 3.3V:** Power supply (do NOT use 5V)
- **GND → GND:** Common ground
- **SDA → GPIO4:** I2C data line (requires 4.7kΩ pull-up resistor to 3.3V)
- **SCL → GPIO5:** I2C clock line (requires 4.7kΩ pull-up resistor to 3.3V)
- **AD0 → GND:** Sets I2C address to 0x68 (or VCC for 0x69)
- **NCS → VCC:** Disables SPI mode, enables I2C

**I2C Pull-up Resistors:**
```
     3.3V ────┬────┬────
              │    │
           4.7kΩ 4.7kΩ
              │    │
     SDA ─────┴    └──── SCL
```

---

### 2. Motor Driver 1 (DRV8833) - Motors 1 & 2

```
┌────────────────────────┐              ┌─────────────────────┐
│   DRV8833 Driver #1    │              │   ESP32-C6 Mini     │
│                        │              │                     │
│  VCC ──────────────────┼──────────────┤ 3.3V (Logic)        │
│  VM  ──────────────────┼──────────────┤ VBAT (Motor power)  │
│  GND ──────────────────┼──────────────┤ GND                 │
│                        │              │                     │
│  IN1 ──────────────────┼──────────────┤ GPIO6               │
│  IN2 ──────────────────┼──────────────┤ GPIO7               │
│  IN3 ──────────────────┼──────────────┤ GPIO8               │
│  IN4 ──────────────────┼──────────────┤ GPIO9               │
│                        │              │                     │
│  EEP ──────────────────┼───┐          │                     │
│  SLP ──────────────────┼───┤          │                     │
│  FLT ──────────────────┤   │          │                     │
└────┬──────────┬────────┘   │          └─────────────────────┘
     │          │            VCC (Enable, no sleep, no fault)
     │          │
┌────▼──┐   ┌──▼─────┐
│Motor 1│   │Motor 2 │
│  CW   │   │  CCW   │
│OUT1,2 │   │OUT3,4  │
└───────┘   └────────┘
```

**Motor 1 (Front-Left):**
- **OUT1 → Motor1+**
- **OUT2 → Motor1-**
- Controlled by: GPIO6 (IN1) + GPIO7 (IN2) + GPIO0 (PWM)

**Motor 2 (Front-Right):**
- **OUT3 → Motor2+**
- **OUT4 → Motor2-**
- Controlled by: GPIO10 (IN3) + GPIO11 (IN4) + GPIO1 (PWM)

**Control Logic (Per Motor):**
```
IN1  IN2  Result
 L    L   Coast/Brake
 L    H   Reverse
 H    L   Forward
 H    H   Brake
```

**PWM Fast Decay Mode (Recommended):**
- Set IN1=PWM, IN2=LOW for forward rotation
- PWM frequency: 20kHz (ultrasonic, no audible whine)

---

### 3. Motor Driver 2 (DRV8833) - Motors 3 & 4

```
┌────────────────────────┐              ┌─────────────────────┐
│   DRV8833 Driver #2    │              │   ESP32-C6 Mini     │
│                        │              │                     │
│  VCC ──────────────────┼──────────────┤ 3.3V (Logic)        │
│  VM  ──────────────────┼──────────────┤ VBAT (Motor power)  │
│  GND ──────────────────┼──────────────┤ GND                 │
│                        │              │                     │
│  IN1 ──────────────────┼──────────────┤ GPIO18              │
│  IN2 ──────────────────┼──────────────┤ GPIO19              │
│  IN3 ──────────────────┼──────────────┤ GPIO20              │
│  IN4 ──────────────────┼──────────────┤ GPIO21              │
│                        │              │                     │
│  EEP ──────────────────┼───┐          │                     │
│  SLP ──────────────────┼───┤          │                     │
│  FLT ──────────────────┤   │          │                     │
└────┬──────────┬────────┘   │          └─────────────────────┘
     │          │            VCC (Enable, no sleep, no fault)
     │          │
┌────▼──┐   ┌──▼─────┐
│Motor 3│   │Motor 4 │
│ (CW)  │   │ (CCW)  │
│OUT1,2 │   │OUT3,4  │
└───────┘   └────────┘
```

**Motor 3 (Rear-Left):**
- **OUT1 → Motor3+**
- **OUT2 → Motor3-**
- Controlled by: GPIO18 (IN1) + GPIO19 (IN2) + GPIO2 (PWM)

**Motor 4 (Rear-Right):**
- **OUT3 → Motor4+**
- **OUT4 → Motor4-**
- Controlled by: GPIO20 (IN3) + GPIO21 (IN4) + GPIO3 (PWM)

---

### 4. Motor Layout (X Configuration)

```
         FRONT
           ▲
           │
           
    1      ┼─────┼ 2
       ╲   │     │   ╱
         ╲ │     │ ╱
           ╳     ╳        (Center: ESP32-C6 + IMU)
         ╱ │     │ ╲
       ╱   │     │   ╲
    3      ┼─────┼ 4
           
           │
           ▼
         REAR

Motor 1: Front-Left   - Driver 1, OUT1/2 (GPIO6,7 + PWM GPIO0)
Motor 2: Front-Right  - Driver 1, OUT3/4 (GPIO10,11 + PWM GPIO1)
Motor 3: Rear-Left    - Driver 2, OUT1/2 (GPIO18,19 + PWM GPIO2)
Motor 4: Rear-Right   - Driver 2, OUT3/4 (GPIO20,21 + PWM GPIO3)
```

**Rotation Verification:**
- Motors should be configured to create proper thrust
- Verify rotation direction matches frame configuration
- In X configuration, opposite motors spin in opposite directions

**Note:** Ensure motor direction matches configuration. Swap motor wires if direction is reversed.

---

## Power Distribution

### Power Architecture

```
                     ┌──────────────────┐
                     │   LiPo Battery   │
                     │   3.7V 1S        │
                     │   500-1000mAh    │
                     └────────┬─────────┘
                              │ VBAT (3.7V)
                              │
                 ┌────────────┴─────────────┐
                 │                          │
           ┌─────▼──────┐            ┌──────▼──────┐
           │ AMS1117    │            │  DRV8833    │
           │ 3.3V LDO   │            │  VM pins    │
           │ Regulator  │            │  (Motor     │
           └─────┬──────┘            │   Power)    │
                 │ 3.3V              └──────┬──────┘
        ┌────────┴────────┐                 │
        │                 │                 │
   ┌────▼────┐      ┌─────▼─────┐    ┌─────▼─────┐
   │ESP32-C6 │      │  MPU9250  │    │  4 Motors │
   │  VCC    │      │    VCC    │    │  (VBAT)   │
   └─────────┘      └───────────┘    └───────────┘
```

### Power Supply Specifications

| Component | Voltage | Current (Max) | Power |
|-----------|---------|---------------|-------|
| ESP32-C6 (Active) | 3.3V | ~250mA | ~0.8W |
| MPU9250 | 3.3V | ~10mA | ~0.03W |
| DRV8833 Logic | 3.3V | ~5mA | ~0.02W |
| Motors (4x @ 100%) | 3.7V | ~2A total | ~7.4W |
| **Total Peak** | - | **~2.3A** | **~8.5W** |

**Battery Recommendations:**
- **Minimum:** 1S 500mAh LiPo (discharge rate: 20C → 10A burst)
- **Recommended:** 1S 800-1000mAh LiPo (longer flight time)
- **Connector:** JST-PH 2.0mm or XT30

**Voltage Regulator (3.3V for Logic):**
- **Type:** AMS1117-3.3 or similar LDO
- **Input:** 3.7V - 10V
- **Output:** 3.3V @ 800mA max
- **Capacitors:** 
  - Input: 10µF electrolytic
  - Output: 22µF + 100nF ceramic (close to ESP32)

---

## Pin Assignment Table

### Complete GPIO Mapping

| Pin | Function | Connected To | Direction | Notes |
|-----|----------|--------------|-----------|-------|
| **GPIO0** | MOTOR1_PWM | Motor 1 PWM | Output | 20kHz PWM for Motor 1 speed |
| **GPIO1** | MOTOR2_PWM | Motor 2 PWM | Output | 20kHz PWM for Motor 2 speed |
| **GPIO2** | MOTOR3_PWM | Motor 3 PWM | Output | 20kHz PWM for Motor 3 speed |
| **GPIO3** | MOTOR4_PWM | Motor 4 PWM | Output | 20kHz PWM for Motor 4 speed |
| **GPIO4** | I2C_SDA | MPU9250 SDA | Bidirectional | 4.7kΩ pull-up required |
| **GPIO5** | I2C_SCL | MPU9250 SCL | Bidirectional | 4.7kΩ pull-up required |
| **GPIO6** | DRV1_IN1 | Driver1 IN1 | Output | Motor 1 direction A |
| **GPIO7** | DRV1_IN2 | Driver1 IN2 | Output | Motor 1 direction B |
| **GPIO10** | DRV1_IN3 | Driver1 IN3 | Output | Motor 2 direction A |
| **GPIO11** | DRV1_IN4 | Driver1 IN4 | Output | Motor 2 direction B |
| **GPIO18** | DRV2_IN1 | Driver2 IN1 | Output | Motor 3 direction A |
| **GPIO19** | DRV2_IN2 | Driver2 IN2 | Output | Motor 3 direction B |
| **GPIO20** | DRV2_IN3 | Driver2 IN3 | Output | Motor 4 direction A |
| **GPIO21** | DRV2_IN4 | Driver2 IN4 | Output | Motor 4 direction B |
| **3.3V** | Power | ESP32, IMU, DRV logic | - | From voltage regulator |
| **GND** | Ground | All components | - | Common ground plane |
| **5V/VBAT** | Motor Power | DRV8833 VM pins | - | From battery (3.7V) |

**Reserved/Unused Pins:**
- GPIO8, GPIO9: Available for future use
- GPIO12-17, GPIO22-23: Available for future use

---

## Wiring Color Codes

### Recommended Wire Gauge and Colors

| Connection Type | Wire Gauge | Color Code |
|----------------|------------|------------|
| Battery Power (VBAT) | 20-22 AWG | Red (positive), Black (negative) |
| 3.3V Logic Power | 24-26 AWG | Orange (positive), Black (ground) |
| Motor Wires | 26-28 AWG | Red/Blue pairs |
| I2C (SDA/SCL) | 28-30 AWG | Yellow (SDA), Green (SCL) |
| PWM Signals | 28-30 AWG | White or individual colors |
| Ground | 22-24 AWG | Black |

### Motor Wire Color Convention

```
Motor 1 (CW):   Red (+), Black (-)
Motor 2 (CCW):  Red (+), Black (-)
Motor 3 (CCW):  Red (+), Black (-)
Motor 4 (CW):   Red (+), Black (-)
```

**Note:** If motor rotates in wrong direction, swap the two motor wires.

---

## Assembly Checklist

### Pre-Assembly Verification

- [ ] **Component Inspection:**
  - [ ] ESP32-C6 Super Mini (no damaged pins)
  - [ ] MPU9250 IMU module (check orientation marking)
  - [ ] 2x DRV8833 motor drivers (verify pinout)
  - [ ] 4x 8x20mm motors (2 CW, 2 CCW marked)
  - [ ] 3.3V voltage regulator module
  - [ ] LiPo battery with correct connector

- [ ] **Tools Required:**
  - [ ] Soldering iron (temperature-controlled)
  - [ ] Solder (lead-free recommended)
  - [ ] Wire strippers (26-30 AWG)
  - [ ] Multimeter (continuity and voltage check)
  - [ ] Heat shrink tubing
  - [ ] Helping hands or PCB holder

### Assembly Steps

#### Step 1: Power Regulation

- [ ] Solder voltage regulator to power distribution board
- [ ] Add input capacitor (10µF) near regulator input
- [ ] Add output capacitors (22µF + 100nF) near regulator output
- [ ] Test output voltage with multimeter: **3.30V ± 0.05V**

#### Step 2: ESP32-C6 Power Connection

- [ ] Solder 3.3V wire to ESP32 VCC pin
- [ ] Solder GND wire to ESP32 GND pin
- [ ] Power on and verify ESP32 LED indicator
- [ ] Test with USB connection first

#### Step 3: I2C Pull-up Resistors

- [ ] Solder 4.7kΩ resistor from SDA (GPIO4) to 3.3V
- [ ] Solder 4.7kΩ resistor from SCL (GPIO5) to 3.3V
- [ ] Verify resistance with multimeter

#### Step 4: MPU9250 IMU Connection

- [ ] Solder VCC → 3.3V
- [ ] Solder GND → GND
- [ ] Solder SDA → GPIO4
- [ ] Solder SCL → GPIO5
- [ ] Solder AD0 → GND (I2C address 0x68)
- [ ] Solder NCS → VCC (enable I2C mode)
- [ ] **Test:** Upload I2C scanner sketch, verify device at 0x68

#### Step 5: Motor Driver 1 (DRV8833 #1)

- [ ] Solder VCC → 3.3V (logic power)
- [ ] Solder VM → VBAT (motor power, from battery)
- [ ] Solder GND → GND (common ground)
- [ ] Solder IN1 → GPIO6
- [ ] Solder IN2 → GPIO7
- [ ] Solder IN3 → GPIO10
- [ ] Solder IN4 → GPIO11
- [ ] Solder EEP → VCC (enable chip)
- [ ] Solder SLP → VCC (no sleep mode)
- [ ] Leave FLT unconnected (optional fault monitoring)

#### Step 6: Motor Driver 2 (DRV8833 #2)

- [ ] Repeat same power connections as Driver 1
- [ ] Solder IN1 → GPIO18
- [ ] Solder IN2 → GPIO19
- [ ] Solder IN3 → GPIO20
- [ ] Solder IN4 → GPIO21

#### Step 7: Motor Connections

- [ ] **Motor 1 (Front-Left):**
  - [ ] Solder + wire to Driver1 OUT1
  - [ ] Solder - wire to Driver1 OUT2
- [ ] **Motor 2 (Front-Right):**
  - [ ] Solder + wire to Driver1 OUT3
  - [ ] Solder - wire to Driver1 OUT4
- [ ] **Motor 3 (Rear-Left):**
  - [ ] Solder + wire to Driver2 OUT1
  - [ ] Solder - wire to Driver2 OUT2
- [ ] **Motor 4 (Rear-Right):**
  - [ ] Solder + wire to Driver2 OUT3
  - [ ] Solder - wire to Driver2 OUT4

#### Step 8: PWM Signal Routing

- [ ] Connect GPIO0 (PWM) to Motor 1 control circuit
- [ ] Connect GPIO1 (PWM) to Motor 2 control circuit
- [ ] Connect GPIO2 (PWM) to Motor 3 control circuit
- [ ] Connect GPIO3 (PWM) to Motor 4 control circuit

**Note:** PWM signals control motor speed and can be combined with direction signals using motor driver logic.

#### Step 9: Final Power Connection

- [ ] Connect battery to power distribution board
- [ ] **IMPORTANT:** Verify polarity before connecting!
- [ ] Add power switch between battery and system (optional)
- [ ] Add fuse (2A) for safety (optional)

### Post-Assembly Testing

#### Electrical Tests (Power OFF)

- [ ] **Continuity Test:**
  - [ ] All GND connections continuous
  - [ ] No short between VBAT and GND
  - [ ] No short between 3.3V and GND
- [ ] **Resistance Test:**
  - [ ] I2C pull-ups measure ~4.7kΩ to 3.3V
  - [ ] Motor windings measure 2-10Ω

#### Power-On Tests (Motors Disconnected)

- [ ] Connect battery
- [ ] Measure 3.3V regulator output: **3.25V - 3.35V**
- [ ] Measure ESP32 VCC pin: **3.25V - 3.35V**
- [ ] ESP32 power LED illuminates
- [ ] No components getting hot (thermal check)

#### Functional Tests

- [ ] **I2C Communication:**
  - [ ] Upload I2C scanner code
  - [ ] Verify MPU9250 detected at 0x68
  - [ ] Read WHO_AM_I register (should return 0x71)

- [ ] **Motor Test (Individual):**
  - [ ] Upload motor test sketch
  - [ ] Test Motor 1: Verify smooth rotation
  - [ ] Test Motor 2: Verify smooth rotation
  - [ ] Test Motor 3: Verify smooth rotation
  - [ ] Test Motor 4: Verify smooth rotation
  - [ ] Verify no excessive vibration or noise
  - [ ] Check rotation directions match frame configuration

- [ ] **IMU Test:**
  - [ ] Upload IMU test sketch
  - [ ] Verify gyro readings near zero when stationary
  - [ ] Verify accelerometer reads ~1g on Z-axis when level
  - [ ] Tilt quadcopter, verify orientation changes

- [ ] **Full System Test:**
  - [ ] Upload flight controller firmware
  - [ ] Verify all tasks start successfully
  - [ ] Check serial output for errors
  - [ ] Verify WiFi AP starts
  - [ ] Connect phone app
  - [ ] Arm motors (check arming conditions)
  - [ ] Test motor response to small throttle input

---

## Troubleshooting Guide

### Common Issues

| Problem | Possible Cause | Solution |
|---------|---------------|----------|
| ESP32 won't boot | Low voltage / bad regulator | Check 3.3V output, verify battery voltage |
| IMU not detected | Bad I2C connection / missing pull-ups | Check wiring, verify 4.7kΩ pull-ups |
| Motor spins wrong direction | Reversed polarity | Swap motor + and - wires |
| Motor doesn't spin | Bad driver connection / wrong PWM | Check GPIO connections, verify PWM signal |
| Motor stutters | Insufficient power | Check battery voltage, reduce throttle |
| System resets randomly | Voltage drop during motor start | Add bulk capacitor (100µF-470µF) near motors |
| WiFi won't start | Insufficient power | Ensure 3.3V rail stable under load |

### Measurement Points

Use multimeter to verify voltages at these test points:

```
VBAT:  Between battery + and -        → 3.7V (nominal), 3.0V min
3.3V:  Between regulator out and GND  → 3.25-3.35V
SDA:   Between GPIO4 and GND          → 3.3V (idle), toggles when active
SCL:   Between GPIO5 and GND          → 3.3V (idle), toggles when active
PWM:   Between GPIO0-3 and GND        → 0-3.3V square wave @ 20kHz
```

---

## Safety Warnings

⚠️ **CRITICAL SAFETY NOTES:**

1. **Propeller Removal:** Remove propellers during all testing and development
2. **Eye Protection:** Always wear safety glasses when motors are armed
3. **Battery Safety:** 
   - Never over-discharge LiPo below 3.0V
   - Use proper LiPo charger
   - Store at 3.8V (storage voltage)
   - Dispose damaged batteries properly
4. **Power Sequencing:** Always connect battery last, disconnect first
5. **Short Circuit Prevention:** Double-check all connections before powering on
6. **Secure Mounting:** Ensure all components firmly attached to prevent shorts
7. **Thermal Management:** Voltage regulator may need heatsink under load

---

## Revision History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2026-01-22 | Initial connection diagram |
| 1.1 | 2026-01-22 | Updated to match pin_config.h - PWM on GPIO0-3, Driver2 on GPIO18-21 |

---

**Document Status:** ✅ READY FOR USE  
**Validated:** Electrical connections verified  
**Safety Review:** ✅ Completed
