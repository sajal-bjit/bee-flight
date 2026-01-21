# ESP-IDF Embedded Coding Guidelines

**Target**: ESP32 / ESP32-S3 / ESP32-Cx

**Language**: C (ESP-IDF)

**Goals (in priority order)**

1. Safety & determinism
2. Predictable performance
3. Maintainability & reviewability

These rules are inspired by **NASA Power of Ten** and **TigerBeetle style**, adapted for Espressif ESP-IDF environments.

---

## 1. Control Flow Rules

### 1.1 No recursion

* Do **not** use direct or indirect recursion.
* Replace recursion with bounded loops.

```c
// ❌ Forbidden
int dfs(int n) { return dfs(n - 1); }

// ✅ Allowed
for (int i = 0; i < MAX_DEPTH; i++) { }
```

### 1.2 No `goto`, `setjmp`, `longjmp`

* Exception: single-exit cleanup via `goto cleanup;` **may be allowed** if documented.

### 1.3 Centralize control flow

* `if`, `switch`, and `for` belong in **top-level functions**.
* Helper functions must be logic-only, not control-heavy.

---

## 2. Loop & Timing Rules

### 2.1 All loops must be bounded

Every loop must have a **compile-time upper bound**.

```c
#define MAX_TASKS 8
for (int i = 0; i < MAX_TASKS; i++) { }
```

### 2.2 Infinite loops

Allowed **only** for:

* FreeRTOS tasks
* Main event loops

Must contain:

```c
assert(false && "Unreachable");
```

### 2.3 Watchdog awareness

* Every loop must yield (`vTaskDelay`, `taskYIELD`, or blocking API)
* No busy-wait loops

---

## 3. Memory Management Rules

### 3.1 No dynamic allocation after init

* `malloc`, `free`, `realloc`, `calloc` **forbidden** after system init

Allowed during:

* `app_main()` initialization
* System startup only

### 3.2 Prefer static allocation

```c
static uint8_t rx_buffer[RX_BUFFER_SIZE];
```

### 3.3 Stack usage must be bounded

* No large stack arrays in FreeRTOS tasks
* Measure stack watermark (`uxTaskGetStackHighWaterMark`)

---

## 4. Function Size & Structure

### 4.1 Function length

* Hard limit: **≤ 60 lines** (excluding comments)

### 4.2 Single responsibility

Each function:

* One job
* One abstraction level

```c
void sensor_task(void) {
    read_sensor();
    validate_sensor();
    publish_sensor();
}
```

---

## 5. Assertions (Mandatory)

### 5.1 Minimum density

* **At least 2 assertions per function**

### 5.2 What to assert

* Input parameters
* State invariants
* Array bounds
* Enum validity

```c
assert(buffer != NULL);
assert(length <= BUFFER_MAX);
```

### 5.3 Assert positive & negative space

```c
assert(state == STATE_READY);
assert(state != STATE_INVALID);
```

> Assertions detect programmer errors and must crash fast.

---

## 6. Variable Scope & State

### 6.1 Minimize scope

* No global variables unless strictly required
* Prefer `static` file-local state

```c
static int driver_state;
```

### 6.2 No shared mutable state without protection

* Use FreeRTOS primitives (mutex, queue)
* Never rely on timing

---

## 7. Error Handling Rules

### 7.1 Check all return values

* ESP-IDF APIs return `esp_err_t`
* **Always** check

```c
esp_err_t err = gpio_set_level(pin, 1);
if (err != ESP_OK) {
    return err;
}
```

### 7.2 No silent failures

* Propagate errors upward
* Log **once**, not repeatedly

---

## 8. Preprocessor Rules

### 8.1 Allowed

* `#include`
* Constants
* Header guards

```c
#define UART_BUF_SIZE 256
```

### 8.2 Forbidden

* Function-like macros
* Logic macros
* Multi-line macros

Use `static inline` instead.

---

## 9. Pointer & Type Safety

### 9.1 Pointer depth

* Max: **one level (`T*`)**
* No `T**`, no function pointers

### 9.2 Explicit-width types

* Use `uint32_t`, `int16_t`
* Avoid `int`, `long`, `size_t` in APIs

---

## 10. Compiler & Tooling

### 10.1 Warnings

Compile with:

```
-Wall -Wextra -Werror
```

Zero warnings allowed.

### 10.2 Static analysis

Recommended:

* `clang-tidy`
* `cppcheck`

---

## 11. FreeRTOS-Specific Rules

* One task = one responsibility
* Fixed stack size
* No dynamic task creation after init
* Prefer queues over shared memory

---

## 12. Naming & Style

* `snake_case`
* No abbreviations
* Units at end: `timeout_ms`, `size_bytes`
* Constants: `UPPER_SNAKE_CASE`

---

## 13. Logging

* Use `ESP_LOGx`
* No logs in ISRs
* Logs must not change timing guarantees

---

## 14. ISR Rules

* ISRs must be **short and bounded**
* No allocation
* No blocking calls
* Use `FromISR` APIs only

---

## 15. Review Checklist (TL;DR)

* [ ] No recursion
* [ ] All loops bounded
* [ ] No runtime allocation
* [ ] ≤ 60 lines per function
* [ ] ≥ 2 asserts per function
* [ ] All returns checked
* [ ] No complex macros
* [ ] One-level pointers only
* [ ] Zero compiler warnings

---

**Design mantra**:

> If the code cannot be reasoned about with confidence, it is not ready to ship.
