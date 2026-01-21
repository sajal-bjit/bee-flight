# AGENTS.md - Bee Flight Controller Development Guide

This document provides coding guidelines and development commands for AI agents and developers working on the Bee Flight Controller project.

## Related Documentation

**CRITICAL:** Before writing ANY code, you MUST review these documents:
- **[coding_standard.md](coding_standard.md)** - Mandatory coding rules (NASA Power of Ten inspired)
- **[architecture.md](architecture.md)** - Complete system architecture and implementation plan
- **[core_components.md](core_components.md)** - Hardware specifications and components

## Architecture Compliance

**DO NOT DEVIATE from the architecture defined in [architecture.md](architecture.md).**

All implementation must follow:
1. **Module APIs:** Use exact function signatures from architecture.md
2. **Data Structures:** Use exact struct/enum definitions from architecture.md
3. **Task Design:** Follow exact task priorities, stack sizes, and periods
4. **Communication:** Use only FreeRTOS queues as specified (no shared mutable state)
5. **State Machines:** Follow defined state transitions
6. **Pin Assignments:** Use default pins or load from NVS (reconfigurable)

## Project Overview

A complete flight control system for ESP32-C6 using PlatformIO and ESP-IDF framework.

**PRIMARY FEATURE:** Autonomous self-balancing flight stabilization using real-time PID control.

Additional features include:
- Reconfigurable pin configuration
- Quadcopter frame configurations (X, +, etc.)
- PID tuning capabilities
- WiFi control via phone app
- Processing UI app for PID fine-tuning

**Platform:** ESP32-C6 Super Mini  
**Framework:** ESP-IDF (via PlatformIO)  
**Language:** C  
**Architecture:** RISC-V 32-bit

### Hardware Components
- **MCU:** ESP32-C6 Super Mini
- **Motors:** 4x 8x20mm coreless motors (2 CW, 2 CCW)
- **Motor Drivers:** 2x DRV8833DULA dual DC motor driver modules
- **IMU:** MPU9250 (9-axis gyro/accel/mag sensor)

## Build & Development Commands

### PlatformIO Commands (use `platformio` or `pio` if available)

```bash
# Build the project
platformio run

# Build and upload to device
platformio run --target upload

# Clean build artifacts
platformio run --target clean

# Monitor serial output (115200 baud default for ESP32)
platformio device monitor

# Build, upload, and monitor in one command
platformio run --target upload && platformio device monitor

# Build for specific environment
platformio run -e esp32-c6-devkitc-1

# Show device list
platformio device list
```

### Testing Commands

```bash
# Run all tests
platformio test

# Run specific test
platformio test -f test_<name>

# Run tests with verbose output
platformio test -v

# Run tests on native environment (if configured)
platformio test -e native
```

### Debugging

```bash
# Start debugging session (requires hardware debugger)
platformio debug

# Use VSCode debugger configurations:
# - "PIO Debug" - builds and debugs
# - "PIO Debug (skip Pre-Debug)" - debugs without building
# - "PIO Debug (without uploading)" - manual load mode
```

### ESP-IDF Specific Commands

```bash
# Access ESP-IDF menuconfig (SDK configuration)
platformio run --target menuconfig

# Generate compile_commands.json for IDE support
platformio run --target compiledb

# Flash bootloader
platformio run --target bootloader

# Erase flash completely
platformio run --target erase
```

## Code Style Guidelines

**CRITICAL:** Follow all rules in [coding_standard.md](coding_standard.md). Key principles:
- No recursion
- All loops must be bounded
- No dynamic allocation after initialization
- Functions ≤60 lines
- Minimum 2 assertions per function
- All return values must be checked
- Zero compiler warnings (`-Wall -Wextra -Werror`)

**ARCHITECTURAL REQUIREMENTS from [architecture.md](architecture.md):**
- Implement only the 8 defined modules (IMU, Sensor Fusion, PID, Motor Control, Frame Config, WiFi, Config, Safety)
- Use exact function signatures and data structures from architecture.md
- Follow the 6-task FreeRTOS design with specified priorities
- All inter-task communication via queues (no globals except atomic reads)

### File Organization

```
src/          - Application source code (.c files)
include/      - Public header files (.h files)
lib/          - Private libraries
test/         - Unit tests
components/   - ESP-IDF components (if needed)
```

### Naming Conventions

**Files:**
- Source files: `snake_case.c` (e.g., `pid_controller.c`, `motor_control.c`)
- Headers: `snake_case.h` (e.g., `pid_controller.h`, `imu_sensor.h`)
- Component names: lowercase with underscores

**Functions:**
- Use descriptive `snake_case`: `pid_calculate()`, `motor_set_speed()`, `imu_read_gyro()`
- Prefix with module/component name: `wifi_init()`, `config_load_pins()`
- Static functions: prefix with `s_` (e.g., `static void s_internal_helper()`)
- No abbreviations - use full words: `timeout_ms`, `size_bytes`

**Variables:**
- Local variables: `snake_case` (e.g., `motor_speed`, `pid_output`)
- Global variables: prefix with `g_` (avoid unless strictly required)
- Static variables: prefix with `s_` (e.g., `static uint8_t s_initialized`)
- Constants: `UPPER_SNAKE_CASE` (e.g., `MAX_MOTOR_SPEED`, `PID_KP_DEFAULT`)
- Include units in names: `timeout_ms`, `distance_cm`, `speed_rpm`

**Types:**
- Use explicit-width types: `uint32_t`, `int16_t` (avoid `int`, `long`, `size_t`)
- Structs: `snake_case_t` (e.g., `typedef struct { ... } pid_config_t;`)
- Enums: `snake_case_e` (e.g., `typedef enum { ... } flight_mode_e;`)
- Enum values: `UPPER_SNAKE_CASE` (e.g., `FLIGHT_MODE_STABILIZE`)
- Max pointer depth: one level (`T*`) - no `T**`, no function pointers

### Header Files

```c
// Use include guards
#ifndef COMPONENT_NAME_H
#define COMPONENT_NAME_H

// System includes first
#include <stdint.h>
#include <stdbool.h>

// ESP-IDF includes
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// Local includes last
#include "config.h"

#ifdef __cplusplus
extern "C" {
#endif

// Declarations here

#ifdef __cplusplus
}
#endif

#endif // COMPONENT_NAME_H
```

### Source Files

```c
// Include own header first
#include "module_name.h"

// Then system includes
#include <string.h>
#include <math.h>

// ESP-IDF includes
#include "esp_log.h"
#include "driver/gpio.h"

// Other local includes
#include "utils.h"

// Define logging tag at top
static const char *TAG = "MODULE_NAME";

// File-scope constants
#define LOCAL_CONSTANT 42

// Static function declarations
static void s_helper_function(void);

// Implementation
void public_function(void) {
    // Add assertions (minimum 2 per function)
    assert(condition != NULL);
    assert(value >= 0);
    
    ESP_LOGI(TAG, "Log message");
}
```

### Import Order

1. Own header (for .c files)
2. C standard library headers (`<stdint.h>`, `<string.h>`, etc.)
3. ESP-IDF framework headers (`esp_*.h`, `freertos/*.h`, `driver/*.h`)
4. Local project headers (`"*.h"`)

### Formatting

- **Indentation:** 4 spaces (no tabs)
- **Line length:** 100-120 characters max
- **Braces:** K&R style (opening brace on same line)
  ```c
  if (condition) {
      statement;
  } else {
      statement;
  }
  ```
- **Pointer alignment:** asterisk with type: `uint8_t* ptr` or `uint8_t *ptr` (be consistent)
- **Comments:** Use `//` for single line, `/* */` for multi-line

### Error Handling

Always check ESP-IDF return codes using `esp_err_t`:

```c
esp_err_t err = wifi_init();
if (err != ESP_OK) {
    ESP_LOGE(TAG, "WiFi init failed: %s", esp_err_to_name(err));
    return err;
}

// Or use ESP-IDF macros
ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_5, 1));  // Aborts on error
ESP_RETURN_ON_ERROR(sensor_init(), TAG, "Sensor init failed");  // Returns on error
```

### Logging

Use ESP-IDF logging macros:

```c
ESP_LOGE(TAG, "Error: %s", error_msg);      // Error (red)
ESP_LOGW(TAG, "Warning: %d", value);        // Warning (yellow)
ESP_LOGI(TAG, "Info: initialized");         // Info (green)
ESP_LOGD(TAG, "Debug: x=%f", x);            // Debug (white, disabled in production)
ESP_LOGV(TAG, "Verbose trace");             // Verbose (gray, disabled by default)
```

### Memory Management

- Use `heap_caps_malloc()` for specific memory requirements
- Always check for NULL after allocation
- Free resources in reverse allocation order
- Use `vTaskDelete(NULL)` to delete current FreeRTOS task
- **CRITICAL:** No dynamic allocation after initialization (malloc/free forbidden after `app_main()`)

```c
uint8_t *buffer = malloc(size);
if (buffer == NULL) {
    ESP_LOGE(TAG, "Failed to allocate memory");
    return ESP_ERR_NO_MEM;
}
// Use buffer...
free(buffer);
```

### Assertions (Mandatory)

**Minimum 2 assertions per function** - see [coding_standard.md](coding_standard.md):

```c
void process_data(uint8_t* buffer, uint32_t length) {
    assert(buffer != NULL);
    assert(length <= BUFFER_MAX);
    assert(length > 0);
    
    // Function logic
}
```

### FreeRTOS Tasks

**CRITICAL:** Follow task design from [architecture.md](architecture.md):

```c
// Task priorities and periods (DO NOT MODIFY)
Priority 5: imu_task          (500Hz, 2ms period, stack: 4096)
Priority 4: control_task      (500Hz, 2ms period, stack: 8192)
Priority 3: motor_task        (500Hz, 2ms period, stack: 4096)
Priority 2: safety_task       (100Hz, 10ms period, stack: 4096)
Priority 1: wifi_task         (50Hz, 20ms period, stack: 8192)
Priority 0: telemetry_task    (10Hz, 100ms period, stack: 4096)
```

Example task pattern:
```c
void task_function(void *pvParameters) {
    assert(pvParameters == NULL);
    
    const TickType_t period_ticks = pdMS_TO_TICKS(TASK_PERIOD_MS);
    TickType_t last_wake_time = xTaskGetTickCount();
    
    while (1) {
        // Task work here
        
        // Strict periodic timing
        vTaskDelayUntil(&last_wake_time, period_ticks);
    }
    
    assert(false && "Task should never exit");
}
```

### Configuration Management

- Store configuration in NVS (Non-Volatile Storage)
- Use `sdkconfig` for compile-time configuration
- Reconfigurable pins should be defined in separate config module
- PID parameters should be tunable at runtime

### Testing Patterns

- Place tests in `test/` directory
- Name test files: `test_<module>.c`
- Use Unity test framework (built into PlatformIO)
- Mock hardware dependencies for unit tests

## Common Pitfalls

1. **Stack overflow:** ESP32 tasks need adequate stack (min 2048 bytes, typically 4096+)
2. **Watchdog timer:** Call `vTaskDelay()` in loops to prevent WDT reset
3. **Interrupt context:** Don't use blocking calls or malloc in ISRs
4. **Float performance:** ESP32-C6 has no FPU; use integer math where possible
5. **Pin conflicts:** Check `sdkconfig` for reserved pins (UART, Flash, etc.)

## Flight Controller Specific Guidelines

**Reference [architecture.md](architecture.md) for complete module specifications.**

### Module Implementation Rules

**When implementing ANY module:**
1. Check architecture.md for the module's API specification
2. Use EXACT function signatures as defined
3. Use EXACT data structures (no modifications)
4. Follow module responsibilities strictly
5. Do not add functions not in the architecture
6. Do not modify queue designs

### PID Controller
- Use float or fixed-point arithmetic consistently
- Implement anti-windup for integral term (as specified in architecture.md)
- Provide tuning interface via WiFi
- Log PID parameters on change
- **API Reference:** architecture.md Section 2.3

### Motor Control
- Validate PWM ranges before applying
- Implement motor arming sequence (per state machine in architecture.md)
- Emergency stop should kill all motors immediately
- Use hardware timers for precise PWM generation
- **API Reference:** architecture.md Section 2.4

### Sensor Fusion
- IMU sampling rate: 500Hz (as per task design)
- Apply calibration offsets from NVS
- Implement complementary filter (Kalman is optional)
- **API Reference:** architecture.md Section 2.2

### WiFi Communication
- Use separate task for WiFi operations (priority 1, 50Hz)
- Implement command queue between WiFi and flight control
- Add timeout for connection loss (100ms as specified)
- Validate all received commands
- **API Reference:** architecture.md Section 2.6

### Safety Monitor
- Implement all safety checks from architecture.md Section 2.8
- IMU health timeout: 50ms → CRITICAL
- Command timeout: 500ms → WARNING, 2s → CRITICAL
- Control loop timing: >3ms → WARNING, >5ms → CRITICAL
- Trigger emergency stop on CRITICAL/EMERGENCY status

## Version Control

- Don't commit `.pio/`, `.vscode/`, or build artifacts
- Commit `platformio.ini` and `sdkconfig.defaults`
- Use meaningful commit messages: "fix: PID integral windup", "feat: add X-frame config"

## Additional Resources

- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [PlatformIO ESP-IDF](https://docs.platformio.org/en/latest/frameworks/espidf.html)
- [FreeRTOS Documentation](https://www.freertos.org/Documentation/RTOS_book.html)
