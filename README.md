# ESP32 FreeRTOS Multi-sensor
A Real-Time Multi-sensor Room Monitoring System Project that utilizes the ESP-IDF and ESP-IDF FreeRTOS

# IN-PROGRESS (Getting Started)

## Project Overview

This ESP32 project is a smart monitoring and alert system designed to track motion and environmental conditions in real time. It collects real-time data from motion, temperature, humidity, and light sensors, displaying clear updates on an OLED screen. Users can navigate settings using a rotary dial, while a piezo buzzer provides instant sound alerts whenever the temperature exceeds the threshold.

## Features

- Real-Time Climate & Environmental Telemetry: Continuously logs ambient temperatures and humidity via the DHT22 Sensor, while tracking room lighting levels using an LDR Light Module.

- Motion Tracking & Smart Power Management: Utilizes a PIR Motion Sensor to detect movement in the surrounding area, maintaining the system in an Active state during occupancy and automatically triggering an Inactive state after 15 seconds of no detected motion.

- Interactive Multi-Screen OLED Display: Uses an SSD1306 OLED Display paired with a Rotary Encoder to let users manually cycle through dedicated telemetry views(temperature, humidity, light level, and motion status). The display automatically turns clears the screen in the Inactive state to conserve energy and prevent display burn-in, instantly waking up when motion is re-detected.

- Automated Temperature Safety Alarm: Employs a Piezo Buzzer to trigger immediate audible alerts whenever measured temperatures drift outside safe operational bounds (<= 18°C or >= 30°C).

## Learning Objectives

#### Development Tools & Virtual Prototyping

- VSCode & PlatformIO Setup - Manage ESP32 builds, board settings, and libraries inside a clean, modern development workspace.

- Hardware Simulation with Wokwi - Testing and debugging circuit logic virtually in a browser before assembling physical wiring.

#### Smooth Multi-Tasking with FreeRTOS

- FreeRTOS Queues - Passing Sensor readings and dial clicks safely between background tasks so the screen and sensors never freeze or lag.

- Mutexes & Semaphores - Preventing display glitches when multiple tasks share a single resource concurrently, while triggering instant sound alerts across tasks.

#### Smart Code Organization & State Logic

- Centralized State Controller - Handling display screen switches and alert modes with a structured state machine instead of long, messy if-else blocks.

- Clean Folder & Driver Layout - Separating internal code from external driver files inside structured 'src/' and 'include/' folders for easy, reliable builds.

#### Automated Testing & Code Quality

- Unit Testing with Unity - Verifying core project rules automatically using PlatformIO Unit tests, without needing physical sensors connected.

- Static Analysis with Cppcheck - Filtering out background system noise so automated code checks highlight only real bugs and memory issues.

## System Architecture

<img width="1349" height="717" alt="ESP32 Multi-Sensor Room Monitoring System Architecture" src="https://github.com/user-attachments/assets/9bd7f10a-396e-42b9-9834-6288751798be" />

## FreeRTOS Architecture

<img width="1390" height="744" alt="FreeRTOS Architecture" src="https://github.com/user-attachments/assets/3b01ae4e-d0f2-403b-a82f-42bbe6415733" />

## Hardware / Simulated Components

### Core Controller

- ESP32 Microcontroller Unit (MCU): 32-bit dual-core microcontroller operating at 240 MHz with integrated Wi-Fi and Bluetooth stacks, handling main application control loop timing, GPIO reading/interrupts, and I2C/SPI bus communications.

### Sensors & Input Modules

- Wokwi PIR Motion Sensor: Passive infrared sensor simulated in Wokwi with a 5-second active high-signal output delay (High pulse) upon detecting motion in its field of view, used to drive system transitions between Active and Inactive states.

- DHT22 (AM2302) Temperature & Humidity Sensor: Digital climate sensor utilizing a single-bus interface to collect environmental telemetry (Temperature range: -40°C to 80°C, Humidity range: 0-100%).

- LDR (Photoresistor) Sensor Module: Wokwi photoresistor element with an integrated built-in series 10kΩ resistor forming a voltage divider, capable of sensing light intensity across a wide dynamic range (0.1-100,000 lux).

- KY-040 Rotary Encoder Module: Incremental quadrature rotary encoder with an integrated tactile push button, providing digital rotation pulses for screen navigation and UI selection.

### Actuators & Output Devices

- SSD1306 OLED Display (128x64, I2C): 0.96-inch monochrome screen operating over the I2C protocol, responsible for displaying active sensor telemetry views and powering off/clearing during the 15-second inactivity timeout.

- Passive Piezoelectric Buzzer: Audio transducer driven via PWM output signals, current-limited by a series 220Ω resistor to trigger immediate audible alerts for high/low temperature safety thresholds.

## Pin Configuration

<img width="936" height="955" alt="Pin Configuration" src="https://github.com/user-attachments/assets/d74a2c3e-9c66-4b5c-9e27-d3dbe3daff7d" />

<div align="center">

| Component           | Pin             | Pin Mode                      |
| :------------------ | :-------------- | :---------------------------- |
| Buzzer              | Anode -> Pin 17 | PWM Output                    |
| LDR (Photoresistor) | A0 -> Pin 4     | ADC Input                     |
| PIR Sensor          | D -> Pin 16     | Normal Input                  |
| DHT22               | SDA -> Pin 23   | Bi-directional Open-Drain     |
| Rotary Encoder      | CLK -> Pin 18   | Positive-Edge Interrupt Input |
| Rotary Encoder      | DT -> Pin 19    | Normal Input                  |
| SSD1306 OLED        | SDA -> Pin 21   | I2C                           |
| SSD1306 OLED        | SCL -> Pin 22   | I2C                           |

</div>

## Task Design

| Task Name   | Responsibility/Role                                               | Execution Type    | Execution Period          | FreeRTOS Priority |
| :---------- | :---------------------------------------------------------------- | :---------------- | :------------------------ | :---------------- |
| InputTask   | Polls rotary encoder switch/dial inputs for UI navigation         | Periodic Polling  | 10ms                      | 3 (High)          |
| MotionTask  | Samples PIR sensor for physical motion activity                   | Periodic Polling  | 100ms                     | 3 (High)          |
| StateTask   | Manages Active/Inactive system state & 15s inactivity timer       | Event-Driven      | 100ms                     | 3 (High)          |
| SensorTask  | Samples DHT22 and LDR photoresistor telemetry                     | Periodic Sampling | 2000ms                    | 2 (Medium)        |
| AlarmTask   | Evaluates temperature thresholds and triggers Piezo buzzer alerts | Event-Driven      | Data Arrival              | 2 (Medium)        |
| DisplayTask | Renders telemetry screens and handles screen-off timeout          | Event-Driven      | Data Arrival/State Change | 1 (Low)           |

### Priority Configuration Rationale

In this project, there are 6 dedicated FreeRTOS tasks, each assigned a specific priority based on its execution model and real-time constraints:

- High Priority (Priority 3 - InputTask, MotionTask, StateTask): Tasks handling real-time inputs and core state management run at the highest priority. InputTask (10ms) and MotionTask (100ms) operate in polling mode to prevent missing fast hardware triggers (rotary encoder quadrature pulses or PIR output signals). StateTask (100ms) shares Priority 3 to immediately evaluate movement signals and process the 15-second inactivity timeout without preemption delay.

- Medium Priority (Priority 2 - SensorTask, AlarmTask): SensorTask acts as a Producer, fetching climate and light telemetry from the DHT22 and LDR photoresistor every 2 seconds. AlarmTask acts as a Consumer, waiting for queue items produced by SensorTask to evaluate safety limits (<= 18°C or >= 30°C). Although both tasks share Priority 2, they do not conflict because AlarmTask remains in a blocked state until new queue data arrives.

- Low Priority (Priority 1 - DisplayTask): DisplayTask acts as a visual Consumer. It remains blocked waiting for incoming telemetry or screen update notifications. Rendering graphics to the SSD1306 OLED over I2C is computationally non-critical, so running at Priority 1 ensures display updates never delay time-critical sensor sampling or user inputs.

### Preemption Risk Avoidance

If task priorities were improperly configured (for instance, if InputTask and MotionTask had unequal priorities), a higher-priority task becoming ready would preempt the lower-priority polling task mid-execution. This would stall the lower-priority task, causing dropped inputs or timing drift during signal evaluation.

### Isolated Task Profiles

#### 1. InputTask

    - Purpose: Detects user interactions via the KY-040 Rotary Encoder for screen navigation.
    - Execution Pattern: Continuous polling mode via vTaskDelayUntil() every 10ms.
    - Internal Logic:
        1. Wakes up every 10ms.
        2. Reads digital logic levels of encoder CLK and DT pins through interrupt signal.
        3. Decodes quadrature signals to detect clockwise or counter-clockwise rotation.
        4. Updates internal UI navigation index.

#### 2. MotionTask

    - Purpose: Performs low-level hardware sampling of the PIR motion sensor signal pin
    - Execution Pattern: Continuous polling mod every 100ms.
    - Internal Logic:
        1. Wakes up every 100ms.
        2. Reads digital input state from the PIR sensor pin.
        3. Flags physical movement detection (HIGH state).

#### 3. StateTask

    - Purpose: Serves as the central system state machine, tracking active usage and inactivity timeouts.
    - Execution Pattern: Periodic logic evaluation tick every 100ms.
    - Internal Logic:
        1. Evaluates PIR motion status flags.
        2. If motion is active: Resets internal inactivity counter to 0s and maintains Active state.
        3. If motion is idle: Increments internal inactivity counter by 100ms.
        4. If inactivity counter reaches 15 seconds: Transitions system state to Inactive.

#### 4. SensorTask

    - Purpose: Handles environmental telemetry acquisition from physical sensors.
    - Execution Pattern: Periodic sampling every 2000ms (2s).
    - Internal Logic:
        1. Wakes up every 2000ms.
        2. Queries DHT22 digital 1-Wire interface for temperature (°C) and humidity (%).
        3. Reads ADC analog voltage from LDR for light intensity (lux).
        4. Packs values into an internal telemetry memory struct.

#### 5. AlarmTask

    - Purpose: Evaluates safety thresholds and operates the physical Piezo Buzzer hardware alert.
    - Execution Pattern: Event-driven/Blocked state.
    - Internal Logic:
        1. Remains blocked until new telemetry arrives.
        2. Evaluates temperature readings against bounds (<= 18°C or >= 30°C).
        3. Drives PWM frequency to trigger Piezo buzzer when bounds are breached; silences PWM when within normal bounds.
        4. Returns to blocked state.

#### 6. DisplayTask

    - Purpose: Drives screen layout rendering on the SSD1306 OLED and manages screen sleep.
    - Execution Pattern: Event-driven/Blocked state.
    - Internal Logic:
        1. Remains blocked until UI navigation updates or system state changes occur.
        2. If system state is Inactive: Clears display buffer and powers down OLED screen controller via I2C.
        3. If system state is Active: Powers on OLED screen and renders active UI layout matching the current menu view.
        4. Returns to blocked state.

## Inter-Task Communication

| Communication Channel | Source (Producer) | Destination (Consumer) | FreeRTOS Object                  | Payload/Signal Structure                       |
| :-------------------- | :---------------- | :--------------------- | :------------------------------- | :--------------------------------------------- |
| Motion Signaling      | MotionTask        | StateTask, SensorTask  | Event Group (systemEventGroup)   | Bitmask (EVENT_MOTION)                         |
| System Power State    | StateTask         | DisplayTask            | Event Group (systemEventGroup)   | Bitmask (EVENT_ACTIVE)                         |
| UI Event Stream       | InputTask         | DisplayTask            | Queue (inputQueue)               | uint8_t (DisplayMode Enum Index)               |
| Telemetry Dispatch    | SensorTask        | DisplayTask, AlarmTask | Queues (sensorQueue, alarmQueue) | Struct (SensorData: {float, float, int, bool}) |
| Thread-safe Logging   | All Tasks         | UART Serial Monitor    | Mutex (serialMutex)              | Blocking Lock                                  |

### Communication Channel Mechanics

#### 1. System State & Motion Signaling (systemEventGroup)

    - Mechanism: xEventGroupSetBits() / xEventGroupClearBits() / xEventGroupGetBits()
    - Interactions:
        1. Motion Tracking: When MotionTask detects physical movement via the PIR sensor, it sets the EVENT_MOTION bit.
        2. State Management: StateTask continuously monitors EVENT_MOTION. If motion is present, it resets its 15-second inactivity timer and ensures EVENT_ACTIVE is set. If the timer expires without motion, it clears the EVENT_ACTIVE bit.

#### 2. Unified Display Handling (displayQueueSet)

    - Mechanism: FreeRTOS Queue Set (xQueueCreateSet)
    - Behavior: To prevent DisplayTask from spinning or blocking on multiple individual queues, sensorQueue and inputQueue are combined into displayQueueSet.
    - Interactions:
        1. DisplayTask blocks xQueueSelectFromSet() until an event arrives from either user input or sensor telemetry.
        2. It reads the active member, updates its local SensorData or currentMode index, checks the EVENT_ACTIVE state, and immediately updates the OLED.

#### 3. Environmental Telemetry Dispatching (sensorQueue & alarmQueue)

    - Mechanism: FreeRTOS Queues (xQueueSend / xQueueReceive)
    - Behavior: Every 2 secondsm SensorTask reads the DHT22 and LDR. It packs this data—along with the live EVENT_MOTION status—into a SensorData struct.
    - Interactions:
        1. It calls rtos_send_sensor_data(), which dispatches the exact same payload to two separate queues: sensorQueue and alarmQueue.
        2. AlarmTask unblocks on alarmQueue to evaluate temperature limits (<= 18°C or >= 30°C) and update the buzzer.

#### 4. User Input Routing (inputQueue)

    - Mechanism: FreeRTOS Queue (xQueueSend)
    - Behavior: When the InputTask processes a rotary encoder state change, it sends the new UI view index (uint8_t currentEncodeMode) to inputQueue. This triggers the displayQueueSet to wake the DisplayTask for an instant screen redraw.

#### 5. Thread-safe Serial Logging (serialMutex)

    - Mechanism: FreeRTOS Mutex (xSemaphoreTake / xSemaphoreGive)
    - Behavior: Because multiple tasks independently execute ESP_LOGI commands (eg., SensorTask, MotionTask, InputTask, StateTask), the project utilizes serialMutex.
    - Rationale: Tasks must acquire the lock before printing to the UART monitor, preventing garbled terminal text caused by concurrent serial writes.

## State Machine

<img width="1196" height="658" alt="State Machine" src="https://github.com/user-attachments/assets/5462e85c-784a-4f79-80a6-7d906f2aaf0b" />

The system state machine operates on a continuous evaluation loop between two primary states: ACTIVE and INACTIVE. The transitions are strictly governed by motion detection events and a 15-second inactivity timeout.

#### Initial State: The system boots directly into the ACTIVE state.
#### While ACTIVE:
  - Motion Detected: If motion is detected, the internal timer resets (currentTime = 0), and the system loops back to remain in the ACTIVE state.
  - No Motion (Under Timeout): If no motion is detected but the elapsed time is strictly less than 15 seconds (currentTime < Timeout), the system loops back and maintains the ACTIVE state.
  - No Motion (Timeout Exceeded): If no motion is detected and the elapsed time surpasses the 15-second threshold (Timeout < currentTime), the system transitions into the INACTIVE state.
#### While INACTIVE:
  - Motion Detected: The system remains asleep until motion is detected again, which immediately triggers a transition back to the ACTIVE state, resetting the cycle.

## Repository Structure

```text
ESP32_FreeRTOS_Multi-sensor/
│
├── include/
│   ├── AppSensor.hpp
│   └── AppTasks.hpp
│
├── src/
│   ├── AppSensor.cpp
│   ├── AppTasks.cpp
│   └── main.cpp
│
├── test/
│   └── test_logic/
│       └── test_main.cpp
│
├── diagrams/
│   ├── architecture.png
│   ├── task-flow.png
│   └── state-machine.png
│
├── custom_2MB_partition.csv
├── diagram.json
├── platformio.ini
├── README.md
└── wokwi.toml
```

### Source Organization

The firmware is divided into two main application classes:

- **`AppSensor`** manages the ESP32 hardware and peripheral operations, including the DHT22, LDR, PIR sensor, rotary encoder, SSD1306 OLED display, and buzzer.
- **`AppTasks`** manages the FreeRTOS application layer, including tasks, queues, queue sets, event groups, mutexes, timing, and communication between tasks.

The **`main.cpp`** file serves as the application entry point. It creates the `AppSensor` and `AppTasks` objects, initializes the hardware through `AppSensor`, and starts the FreeRTOS application through `AppTasks`.

This separation keeps hardware-specific operations in `AppSensor` while keeping FreeRTOS scheduling and inter-task communication in `AppTasks`.

### File Responsibilities

| File | Responsibility |
| :--- | :--- |
| `include/AppSensor.hpp` | Declares the `AppSensor` class, sensor data structures, display modes, alarm states, and hardware-related interfaces. |
| `src/AppSensor.cpp` | Implements DHT22, LDR, PIR, rotary encoder, SSD1306 OLED, and buzzer operations. |
| `include/AppTasks.hpp` | Declares the `AppTasks` class and FreeRTOS task-management interfaces. |
| `src/AppTasks.cpp` | Implements FreeRTOS tasks, queues, queue sets, event groups, mutexes, timing, and task coordination. |
| `src/main.cpp` | Creates the application objects, initializes the sensors and peripherals, and starts the FreeRTOS tasks. |
| `test/test_logic/test_main.cpp` | Contains unit-test code for application logic. |
| `diagrams/` | Stores architecture, task-flow, and state-machine diagrams used in the documentation. |
| `custom_2MB_partition.csv` | Defines the custom ESP32 flash partition layout. |
| `diagram.json` | Defines the Wokwi circuit and hardware connections. |
| `platformio.ini` | Contains PlatformIO environments, build settings, static-analysis configuration, and test configuration. |
| `wokwi.toml` | Contains the Wokwi simulation configuration. |
| `README.md` | Contains the main project documentation. |

## Getting Started



## Building the Project



## Running the Wokwi Simulation



## Unit Testing

Unit testing was performed using the **Unity Test Framework** integrated with PlatformIO. The tests verify the system's core decision logic without requiring direct interaction with the simulated sensors or peripherals.

The unit tests are located in:

```text
test/
└── test_logic/
    └── test_main.cpp
```

### Test Environment

A separate PlatformIO environment named `esp32dev_test` is used for unit testing:

```ini
[env:esp32dev_test]
platform = espressif32@^8.0.0
board = esp32dev
framework = espidf

board_build.partitions = custom_2MB_partition.csv

test_framework = unity
test_build_src = yes

build_flags = -DPIO_UNIT_TESTING
```

The test environment uses the same ESP32 board and ESP-IDF framework as the main firmware.

`test_build_src = yes` allows the production source files containing the functions under test to be compiled together with the test program.

The `PIO_UNIT_TESTING` macro separates the normal application entry point from the unit-test entry point. During testing, the normal `app_main()` is excluded and `test/test_logic/test_main.cpp` provides the `app_main()` used to execute the Unity tests.

### Running the Unit Tests

The tests are executed directly from the PlatformIO terminal using:

```powershell
pio test -e esp32dev_test
```

PlatformIO compiles the test program and executes the Unity test cases on the ESP32 target.

A clean build can optionally be performed before testing:

```powershell
pio run -e esp32dev_test -t clean
pio test -e esp32dev_test
```

Cleaning is useful after modifying the build configuration but is not required before every test run.

### System-State Tests

Six tests verify the Active/Inactive state logic and its 15-second inactivity timeout.

| Test | Input Condition | Expected Result |
| :--- | :--- | :--- |
| `active_before_timeout` | Active, no motion, 14999 ms elapsed | Active |
| `active_at_timeout` | Active, no motion, 15000 ms elapsed | Active |
| `active_after_timeout` | Active, no motion, 15001 ms elapsed | Inactive |
| `active_with_motion` | Active with motion detected | Active |
| `inactive_without_motion` | Inactive with no motion | Inactive |
| `inactive_with_motion` | Inactive with motion detected | Active |

These tests verify the boundary behavior of `AppTasks::evaluate_system_state()`.

The current implementation transitions from Active to Inactive only when the elapsed inactivity time is **greater than** the configured timeout:

```text
elapsed < 15000 ms  -> ACTIVE
elapsed = 15000 ms  -> ACTIVE
elapsed > 15000 ms  -> INACTIVE
```

Motion keeps an Active system active and returns an Inactive system to the Active state.

### Temperature Alarm Tests

Seven tests verify the temperature classification performed by `AppSensor::evaluate_temperature()`.

| Test | Input | Expected Result |
| :--- | ---: | :--- |
| `temperature_below_low` | 17.9°C | `LOW_TEMPERATURE` |
| `temperature_at_low` | 18.0°C | `LOW_TEMPERATURE` |
| `temperature_above_low` | 18.1°C | `NORMAL` |
| `temperature_below_high` | 29.9°C | `NORMAL` |
| `temperature_at_high` | 30.0°C | `HIGH_TEMPERATURE` |
| `temperature_above_high` | 30.1°C | `HIGH_TEMPERATURE` |
| `temperature_recovers` | 35.0°C followed by 24.0°C | `NORMAL` |

These tests verify both sides of each temperature boundary:

```text
Temperature <= 18°C        -> LOW_TEMPERATURE
18°C < Temperature < 30°C -> NORMAL
Temperature >= 30°C       -> HIGH_TEMPERATURE
```

The `temperature_recovers` test additionally verifies that the alarm state can return from an abnormal temperature to `NORMAL` when the temperature returns to the normal range.

### Unity Test Execution

The test program provides its own ESP-IDF entry point:

```cpp
extern "C" void app_main()
{
    UNITY_BEGIN();

    RUN_TEST(active_before_timeout);
    RUN_TEST(active_at_timeout);
    RUN_TEST(active_after_timeout);
    RUN_TEST(active_with_motion);
    RUN_TEST(inactive_without_motion);
    RUN_TEST(inactive_with_motion);

    RUN_TEST(temperature_below_low);
    RUN_TEST(temperature_at_low);
    RUN_TEST(temperature_above_low);
    RUN_TEST(temperature_below_high);
    RUN_TEST(temperature_at_high);
    RUN_TEST(temperature_above_high);
    RUN_TEST(temperature_recovers);

    UNITY_END();
}
```

Unity executes each test independently and reports whether the expected result matches the actual result.

### Terminal Monitor Results

The completed test run produced the following result:

```text
I (207) main_task: Calling app_main()
test/test_logic/test_main.cpp:81:active_before_timeout:PASS
test/test_logic/test_main.cpp:82:active_at_timeout:PASS
test/test_logic/test_main.cpp:83:active_after_timeout:PASS
test/test_logic/test_main.cpp:84:active_with_motion:PASS
test/test_logic/test_main.cpp:85:inactive_without_motion:PASS
test/test_logic/test_main.cpp:86:inactive_with_motion:PASS
test/test_logic/test_main.cpp:87:temperature_below_low:PASS
test/test_logic/test_main.cpp:88:temperature_at_low:PASS
test/test_logic/test_main.cpp:89:temperature_above_low:PASS
test/test_logic/test_main.cpp:90:temperature_below_high:PASS
test/test_logic/test_main.cpp:91:temperature_at_high:PASS
test/test_logic/test_main.cpp:92:temperature_above_high:PASS
test/test_logic/test_main.cpp:93:temperature_recovers:PASS

-----------------------
13 Tests 0 Failures 0 Ignored
OK
I (277) main_task: Returned from app_main()
```

### Test Result Summary

| Test Category | Tests | Passed | Failed | Ignored |
| :--- | ---: | ---: | ---: | ---: |
| System-State Logic | 6 | 6 | 0 | 0 |
| Temperature Alarm Logic | 7 | 7 | 0 | 0 |
| **Total** | **13** | **13** | **0** | **0** |

All **13 unit tests passed successfully**, with **0 failures** and **0 ignored tests**.

The results verify that the Active/Inactive state-transition logic and temperature alarm classification behave correctly at normal values and at their exact boundary conditions.

## Static Code Analysis

Static code analysis was performed using PlatformIO's Cppcheck tool after restructuring the program into the `AppSensor` and `AppTasks` classes.

The project's `platformio.ini` configures both Cppcheck and Clang-Tidy under the `esp32dev` environment.

The analysis was executed using:

```powershell
pio check
```

Cppcheck completed successfully but reported several low-level style findings. The following findings were reviewed and corrected.

### 1. Reduced Variable Scope

Cppcheck reported:

```text
src\AppSensor.cpp:176: [low:style] The scope of the variable 'temp_text' can be reduced. [variableScope]
```

#### Cause

The `temp_text` character array was originally declared at the beginning of `ssd1306_screen_update()`:

```cpp
char temp_text[16];

if (is_system_active)
{
    // temp_text is used here
}
```

However, `temp_text` is only required when `is_system_active` is true. Declaring it before the condition therefore gave the variable a wider scope than necessary.

#### Resolution

The declaration was moved inside the `if (is_system_active)` block:

```cpp
if (is_system_active)
{
    char temp_text[16];

    // Display processing...
}
```

This limits the variable to the section of the function where it is actually used without changing the program's behavior.

---

### 2. Assigned Values Never Used

Cppcheck reported four related findings:

```text
src\AppTasks.cpp:112: [low:style] Variable 'temperature' is assigned a value that is never used. [unreadVariable]
src\AppTasks.cpp:113: [low:style] Variable 'humidity' is assigned a value that is never used. [unreadVariable]
src\AppTasks.cpp:114: [low:style] Variable 'raw_value' is assigned a value that is never used. [unreadVariable]
src\AppTasks.cpp:115: [low:style] Variable 'percentage' is assigned a value that is never used. [unreadVariable]
```

#### Cause

The variables were initialized when declared before the task loop:

```cpp
float temperature = 0.0f;
float humidity    = 0.0f;
int raw_value     = 0;
int percentage    = 0;
```

They were then immediately assigned new initial values at the beginning of every loop iteration:

```cpp
while (true)
{
    temperature = 0.0f;
    humidity    = 0.0f;
    raw_value   = 0;
    percentage  = 0;

    // Sensor processing...
}
```

The initial values assigned during declaration were therefore overwritten before they were read. Cppcheck identified these initial assignments as unnecessary.

#### Resolution

The variables were changed to declarations without initial values:

```cpp
float temperature;
float humidity;
int raw_value;
int percentage;
```

Their initialization remains at the beginning of every task iteration:

```cpp
while (true)
{
    temperature = 0.0f;
    humidity    = 0.0f;
    raw_value   = 0;
    percentage  = 0;

    // Sensor processing...
}
```

This removes the redundant assignments while preserving the original behavior. All four variables are still initialized before being passed to the sensor functions.

### Resolution Summary

| Finding | Location | Cause | Resolution |
| :--- | :--- | :--- | :--- |
| Reduced variable scope | `AppSensor.cpp:176` | `temp_text` was declared outside the only block that uses it | Moved `temp_text` inside the active-system block |
| Assigned value never used | `AppTasks.cpp:112` | `temperature` was initialized twice before its first use | Removed initialization from its declaration |
| Assigned value never used | `AppTasks.cpp:113` | `humidity` was initialized twice before its first use | Removed initialization from its declaration |
| Assigned value never used | `AppTasks.cpp:114` | `raw_value` was initialized twice before its first use | Removed initialization from its declaration |
| Assigned value never used | `AppTasks.cpp:115` | `percentage` was initialized twice before its first use | Removed initialization from its declaration |

### Verification

After applying the corrections, Cppcheck can be rerun using:

```powershell
pio check --tool cppcheck
```

The `variableScope` warning for `temp_text` and the four `unreadVariable` warnings should no longer appear in the analysis output.

These corrections are code-quality improvements only. They do not modify the intended sensor acquisition, display handling, or FreeRTOS task behavior.

## Functional Verification



## Engineering Decisions



## Limitations



## Future Improvements



## References and Acknowledgments

DHT22 Hardware Design: https://components101.com/sites/default/files/component_datasheet/DHT22%20Sensor%20Datasheet.pdf & https://components101.com/sensors/dht22-pinout-specs-datasheet

DHT22 Wokwi Library: https://github.com/beegee-tokyo/DHTesp

LDR Module Wokwi: https://docs.wokwi.com/parts/wokwi-photoresistor-sensor

SSD1306 Display Driver Library: https://github.com/Chill-Sam/esp-ssd1306 & https://docs.wokwi.com/parts/board-ssd1306

PIR Sensor Wokwi: https://docs.wokwi.com/parts/wokwi-pir-motion-sensor

Markdown Format: https://www.w3schools.com/tools/tool_markdown_table.php & https://github.com/adam-p/markdown-here/wiki/Markdown-Cheatsheet#tables















# Note:
### Dummy Task's FreeRTOS Configuration
| Task Name | FreeRTOS (Delay) | Priority # |
| :-------- | :--------------: | ---------: |
| Task A    | 1 Second         | 1          |
| Task B    | 1 Second         | 1          |

### Example of Execution
| Task Name  | Task Status | Description           | Scheduler            |
| :--------- | :---------: | :-------------------: | :------------------: |
| Task A & B | Ready       | Waiting for Scheduler |                      |
| Task B     | Blocked     | Waiting for 1s        | Round-Robin Decision |
| Task A     | Running     | Executing             |                      |
| Task A     | Blocked     | Waiting for 1s        |                      |
| Task B     | Ready       | Waiting for Scheduler |                      |
| Task B     | Running     | Executing             |                      |
| Task B     | Blocked     | Waiting for 1s        |                      |
| Task A     | Ready       | Waiting for Scheduler |                      |

The execution frequency for each task is 1hz, or 1 task per second.

### vTaskDelay() & vTaskDelayUntil() Difference
When vTaskDelay is executed, the current task is blocked for a specific time, allowing other task to work. Once the specific time is reached, the task becomes ready and is queued to the scheduler awaiting for signal.

vTaskDelayUntil has the same principle as vTaskDelay, but with the precedented absolute tick/time interval. If your task finishes after 5ms and starts every 100ms, instead of waiting for 100ms + 5ms because it finished quickly, vTaskDelayUntil sleeps the task for 95ms from the absolute starting tick and time it took to finish the task, removing the drift problem unlike vTaskDelay.

### Mutex Explanation
Mutex (Mutual Exclusion) is a method that prevents a certain resource from being manipulated at the same time, which causes a problem such as corrupted data, garbled output when the
program is designed to be running tasks concurrently. The ESP_LOGI function is one of the examples of a ESPLOG API that shares its one resource to multiple tasks. Having
multiple tasks be able to manipulate the data simultaneously causes a disaster in UART Serial transmission buffer, leaving the Serial Monitor output a garbage or deformed transmitted data. In this project, SensorTask, InputTask, and MotionTask are the competing tasks that uses ESP_LOGI concurrently.
