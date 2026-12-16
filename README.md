# ESP32 FreeRTOS Multi-sensor
A Real-Time Multi-sensor Room Monitoring System Project that utilizes the ESP-IDF and ESP-IDF FreeRTOS

# IN-PROGRESS (Getting Started)

## Project Overview

This ESP32 project is a smart monitoring and alert system designed to track motion and environmental conditions in real time. It collects real-time data from motion, temperature, humidity, and light sensors, displaying clear updates on an OLED screen. Users can navigate settings using a rotary dial, while a piezo buzzer provides instant sound alerts whenever the temperature exceeds the threshold.

## Features

- Real-Time Climate & Environmental Telemetry: Continuously collects ambient temperature and humidity through the DHT22 sensor while monitoring relative room lighting levels using an LDR light module.

- Motion Tracking & Automatic State Management: Utilizes a PIR motion sensor to detect movement in the surrounding area. The system remains in the Active state during detected motion and transitions to the Inactive state when the inactivity duration exceeds 15 seconds.

- Interactive Multi-Screen OLED Display: Uses an SSD1306 OLED display paired with a rotary encoder to let users manually cycle through four telemetry views: temperature, humidity, light level, and motion status. The display is cleared during the Inactive state and resumes displaying telemetry when the system returns to the Active state and receives a display update.

- Automated Temperature Alarm: Employs a passive piezo buzzer to provide audible alerts whenever the measured temperature reaches the configured low-temperature threshold (<= 18°C) or high-temperature threshold (>= 30°C).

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

- ESP32 Microcontroller Unit (MCU): A 32-bit dual-core microcontroller with integrated Wi-Fi and Bluetooth capabilities. It handles FreeRTOS task execution, GPIO operations, interrupts, ADC readings, PWM generation, and I2C communication. The current firmware operates at a CPU frequency of 160 MHz.
- 
### Sensors & Input Modules

- Wokwi PIR Motion Sensor: Passive infrared sensor simulated in Wokwi with a 5-second active high-signal output delay (High pulse) upon detecting motion in its field of view, used to drive system transitions between Active and Inactive states.

- DHT22 (AM2302) Temperature & Humidity Sensor: Digital climate sensor utilizing a single-bus interface to collect environmental telemetry (Temperature range: -40°C to 80°C, Humidity range: 0-100%).

- LDR (Photoresistor) Sensor Module: A Wokwi photoresistor module with an integrated voltage divider. The ESP32 reads its analog output through the ADC and converts the raw reading into a relative light percentage ranging from 0% to 100%. The displayed percentage does not represent an absolute measurement in lux.

- KY-040 Rotary Encoder Module: Incremental quadrature rotary encoder with an integrated tactile push button, providing digital rotation pulses for screen navigation and UI selection.

### Actuators & Output Devices

- SSD1306 OLED Display (128x64, I2C): A 0.96-inch monochrome display operating through the I2C protocol. It displays sensor telemetry according to the selected display mode. During the Inactive state, the display contents are cleared without powering down the OLED controller.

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

| Task Name | Responsibility/Role | Execution Type | Execution Period | FreeRTOS Priority |
| :--- | :--- | :--- | :--- | :--- |
| InputTask | Processes rotary encoder events for UI navigation | Interrupt-Assisted Periodic Polling | 10ms | 3 (High) |
| MotionTask | Samples the PIR sensor for motion detection | Periodic Polling | 100ms | 3 (High) |
| StateTask | Manages the Active/Inactive system state and inactivity timeout | Periodic Evaluation | 100ms | 3 (High) |
| SensorTask | Samples DHT22 and LDR sensor readings | Periodic Sampling | 2000ms | 2 (Medium) |
| AlarmTask | Evaluates temperature thresholds and controls the piezo buzzer | Event-Driven | Sensor Data Arrival | 2 (Medium) |
| DisplayTask | Renders sensor telemetry and clears the display when inactive | Event-Driven | Sensor Data or Encoder Event Arrival | 1 (Low) |

### Priority Configuration Rationale

The project uses six dedicated FreeRTOS tasks. Each task is assigned a priority based on its responsibility, execution pattern, and timing requirements.

- High Priority (Priority 3 - InputTask, MotionTask, StateTask): These tasks handle user input, motion detection, and system-state management. InputTask processes rotary encoder events every 10ms, while MotionTask and StateTask operate at 100ms intervals. Their higher priority allows these operations to receive execution preference over environmental sensor acquisition and display rendering.

- Medium Priority (Priority 2 - SensorTask, AlarmTask): SensorTask acts as a producer by collecting environmental telemetry every 2 seconds. AlarmTask acts as a consumer by waiting for incoming sensor data through alarmQueue. Both tasks share the same priority because their responsibilities are closely related.

- Low Priority (Priority 1 - DisplayTask): DisplayTask acts as a visual consumer. It remains blocked while waiting for sensor data or encoder events through the display queue set. Its lower priority reduces competition with tasks responsible for input processing, sensor acquisition, and system-state management.

### Preemption and Task Scheduling

FreeRTOS uses priority-based scheduling, allowing higher-priority ready tasks to receive execution preference over lower-priority tasks.

Tasks with the same priority may share processor execution time according to the scheduler configuration.

The system uses periodic delays, blocking queues, queue sets, event groups, and mutexes to coordinate task execution and avoid unnecessary continuous polling.

The rotary encoder additionally uses a GPIO interrupt to capture rising-edge events. InputTask processes the recorded encoder direction during its periodic execution.

This scheduling design improves responsiveness while allowing multiple application responsibilities to operate concurrently. However, task priorities alone do not guarantee that every input event will be captured or that every execution deadline will be met.

### Isolated Task Profiles

#### 1. InputTask

- Purpose: Processes user interactions through the KY-040 rotary encoder for screen navigation.
- Execution Pattern: Interrupt-assisted periodic polling using `vTaskDelayUntil()` every 10ms.
- Internal Logic:
  1. A rising-edge interrupt on the encoder CLK pin captures a rotation event.
  2. The interrupt service routine reads the DT pin to determine the rotation direction.
  3. The interrupt service routine stores the direction and sets an encoder-event flag.
  4. InputTask periodically calls `AppSensor::encoder_state()` to process the recorded event.
  5. The current display mode is updated according to the rotation direction.
  6. If the display mode changes, the new mode is sent to inputQueue.

#### 2. MotionTask

- Purpose: Samples the PIR motion sensor and updates the system's motion status.
- Execution Pattern: Periodic polling using `vTaskDelay()` with a 100ms delay.
- Internal Logic:
  1. Reads the digital output of the PIR sensor.
  2. Sets the EVENT_MOTION bit when motion is detected.
  3. Clears the EVENT_MOTION bit when motion is no longer detected.
  4. Prints a motion-detection message when the PIR output changes from LOW to HIGH.
  5. Delays for 100ms before repeating the process.

#### 3. StateTask

- Purpose: Manages the centralized Active/Inactive system state and inactivity timeout.
- Execution Pattern: Periodic evaluation using `vTaskDelay()` with a 100ms delay.
- Internal Logic:
  1. Reads EVENT_ACTIVE and EVENT_MOTION from systemEventGroup.
  2. Resets the inactivity time reference whenever motion is detected.
  3. Calculates the elapsed inactivity duration using the FreeRTOS tick count.
  4. Calls `AppTasks::evaluate_system_state()` to determine the next system state.
  5. Transitions from Active to Inactive when the elapsed inactivity duration exceeds 15000ms.
  6. Transitions from Inactive to Active when motion is detected.
  7. Updates EVENT_ACTIVE and logs any system-state transition.
  8. Delays for 100ms before repeating the evaluation.

#### 4. SensorTask

- Purpose: Collects environmental telemetry from the DHT22 and LDR sensors.
- Execution Pattern: Periodic sampling using `vTaskDelayUntil()` every 2000ms.
- Internal Logic:
  1. Initializes local sensor-reading variables for the current sampling cycle.
  2. Reads temperature (°C) and relative humidity (%) through the DHT22 sensor.
  3. Reads the raw ADC value from the LDR sensor.
  4. Converts the LDR reading into a relative light percentage ranging from 0% to 100%.
  5. Prints available sensor readings to the serial monitor.
  6. Calls `AppTasks::sensor_data_queue()` to package the sensor readings and current motion status.
  7. Dispatches the same SensorData payload to sensorQueue and alarmQueue.
  8. Waits until the next scheduled sampling cycle.

#### 5. AlarmTask

- Purpose: Evaluates temperature readings and controls the passive piezo buzzer.
- Execution Pattern: Event-driven, using a blocking queue receive.
- Internal Logic:
  1. Remains blocked until sensor data arrives through alarmQueue.
  2. Calls `AppSensor::evaluate_temperature()` to classify the temperature reading.
  3. Calls `AppSensor::buzzer_update()` using the resulting alarm state.
  4. Enables the buzzer when the temperature is at or below 18°C or at or above 30°C.
  5. Disables the buzzer when the temperature is within the normal range.
  6. Returns to the blocked state while waiting for the next sensor reading.

#### 6. DisplayTask

- Purpose: Displays environmental telemetry and manages the display contents according to the system state.
- Execution Pattern: Event-driven, using a blocking FreeRTOS queue set.
- Internal Logic:
  1. Remains blocked through `xQueueSelectFromSet()` until sensorQueue or inputQueue receives data.
  2. Updates the locally stored SensorData when sensorQueue receives new telemetry.
  3. Updates the current display mode when inputQueue receives a new encoder event.
  4. Reads EVENT_ACTIVE from systemEventGroup.
  5. Calls `AppSensor::ssd1306_screen_update()` using the stored telemetry, current display mode, and system state.
  6. If the system is Active, renders the selected telemetry view.
  7. If the system is Inactive, clears the OLED display contents.
  8. Returns to the blocked state.

The OLED controller remains initialized during the Inactive state. A system-state change does not directly unblock DisplayTask; the display is updated when the next sensor data or encoder event arrives.

## Inter-Task Communication

| Communication Channel | Source (Producer) | Destination (Consumer) | FreeRTOS Object | Payload/Signal Structure |
| :--- | :--- | :--- | :--- | :--- |
| Motion Signaling | MotionTask | StateTask, SensorTask | Event Group (systemEventGroup) | EVENT_MOTION bit |
| System State | StateTask | DisplayTask | Event Group (systemEventGroup) | EVENT_ACTIVE bit |
| UI Event Stream | InputTask | DisplayTask | Queue (inputQueue) | uint8_t (DisplayMode enum index) |
| Telemetry Dispatch | SensorTask | DisplayTask, AlarmTask | Queues (sensorQueue, alarmQueue) | SensorData struct |
| Unified Display Event Handling | SensorTask, InputTask | DisplayTask | Queue Set (displayQueueSet) | Queue member notification |
| Thread-safe Application Logging | SensorTask, InputTask, MotionTask, StateTask | UART Serial Monitor | Mutex (serialMutex) | Mutual exclusion lock |

### Communication Channel Mechanics

#### 1. System State & Motion Signaling (systemEventGroup)

- Mechanism: `xEventGroupSetBits()`, `xEventGroupClearBits()`, and `xEventGroupGetBits()`.
- Interactions:
  1. MotionTask sets EVENT_MOTION when the PIR sensor detects movement.
  2. MotionTask clears EVENT_MOTION when movement is no longer detected.
  3. StateTask periodically reads EVENT_MOTION and EVENT_ACTIVE.
  4. When motion is detected, StateTask resets the inactivity time reference.
  5. When the inactivity duration exceeds 15000ms, StateTask clears EVENT_ACTIVE.
  6. When motion is detected while the system is Inactive, StateTask sets EVENT_ACTIVE.
  7. SensorTask reads EVENT_MOTION when constructing the SensorData payload.
  8. DisplayTask reads EVENT_ACTIVE before updating the OLED display.

#### 2. Unified Display Handling (displayQueueSet)

- Mechanism: FreeRTOS Queue Set using `xQueueCreateSet()`, `xQueueAddToSet()`, and `xQueueSelectFromSet()`.
- Behavior: sensorQueue and inputQueue are combined into displayQueueSet, allowing DisplayTask to wait for either source without continuously polling individual queues.
- Interactions:
  1. DisplayTask blocks through `xQueueSelectFromSet()`.
  2. Incoming sensor telemetry or an encoder event makes a queue member available.
  3. DisplayTask receives data from the corresponding queue.
  4. DisplayTask updates its local telemetry or display-mode value.
  5. DisplayTask reads EVENT_ACTIVE and updates or clears the OLED accordingly.

Changes to EVENT_ACTIVE do not directly notify displayQueueSet. The updated system state is applied during the next display update.

#### 3. Environmental Telemetry Dispatching (sensorQueue & alarmQueue)

- Mechanism: FreeRTOS Queues using `xQueueSend()` and `xQueueReceive()`.
- Behavior: SensorTask periodically collects temperature, humidity, and relative light percentage, then combines these readings with the current motion status.
- Interactions:
  1. SensorTask calls `AppTasks::sensor_data_queue()`.
  2. Sensor readings are packaged into an AppSensor::SensorData struct.
  3. If a sensor operation fails, its corresponding reading is replaced with a fallback value of zero.
  4. The current motion status is obtained from EVENT_MOTION.
  5. The same SensorData payload is sent to sensorQueue and alarmQueue.
  6. DisplayTask receives the telemetry through sensorQueue.
  7. AlarmTask receives the telemetry through alarmQueue and evaluates the temperature thresholds.

Both telemetry queues have a capacity of five SensorData items. The producer uses `portMAX_DELAY` when sending data, allowing it to wait if a destination queue becomes full.

#### 4. User Input Routing (inputQueue)

- Mechanism: FreeRTOS Queue using `xQueueSend()` and `xQueueReceive()`.
- Behavior: InputTask processes rotary encoder events and sends a new display-mode index whenever the selected display mode changes.
- Interactions:
  1. The rotary encoder interrupt service routine records the rotation direction.
  2. InputTask processes the recorded direction through `AppSensor::encoder_state()`.
  3. `AppTasks::encoder_data()` compares the current and previous display modes.
  4. If the display mode changes, the new uint8_t mode value is sent to inputQueue.
  5. displayQueueSet notifies DisplayTask that an encoder event is available.
  6. DisplayTask updates the selected telemetry view.

inputQueue has a capacity of five items. Encoder events are sent with a zero blocking timeout.

#### 5. Thread-safe Serial Logging (serialMutex)

- Mechanism: FreeRTOS Mutex using `xSemaphoreTake()` and `xSemaphoreGive()`.
- Behavior: Tasks that produce runtime application logs acquire serialMutex before printing their messages.
- Rationale: The mutex coordinates access to the shared logging operation and reduces interference between application log messages produced by concurrent tasks.

### FreeRTOS Communication Object Configuration

| FreeRTOS Object | Type | Capacity / Configuration |
| :--- | :--- | :--- |
| sensorQueue | Queue | 5 SensorData items |
| alarmQueue | Queue | 5 SensorData items |
| inputQueue | Queue | 5 uint8_t items |
| displayQueueSet | Queue Set | Capacity of 10 combined queue items |
| systemEventGroup | Event Group | EVENT_ACTIVE and EVENT_MOTION |
| serialMutex | Mutex | Mutual exclusion for application logging |

EVENT_ALARM is declared in the firmware but is currently reserved and unused. Temperature alarm handling is performed through alarmQueue.

## State Machine

<img width="1196" height="658" alt="State Machine" src="https://github.com/user-attachments/assets/5462e85c-784a-4f79-80a6-7d906f2aaf0b" />

The system state machine operates through periodic evaluation between two primary states: ACTIVE and INACTIVE. State transitions are governed by motion detection and a configured inactivity timeout of 15000ms.

### Initial State

The system initializes in the ACTIVE state by setting EVENT_ACTIVE during FreeRTOS initialization.

### While ACTIVE

- Motion Detected: The inactivity time reference is reset, and the system remains ACTIVE.
- No Motion (Within Timeout): If the elapsed inactivity duration is less than or equal to 15000ms, the system remains ACTIVE.
- No Motion (Timeout Exceeded): If the elapsed inactivity duration exceeds 15000ms, the system transitions to INACTIVE.

### While INACTIVE

- No Motion: The system remains INACTIVE.
- Motion Detected: The inactivity time reference is reset, and the system transitions back to ACTIVE.

### State Transition Table

| Current State | Motion Detected | Elapsed Inactivity Duration | Next State |
| :--- | :--- | :--- | :--- |
| ACTIVE | Yes | Timer reset | ACTIVE |
| ACTIVE | No | Less than 15000ms | ACTIVE |
| ACTIVE | No | Exactly 15000ms | ACTIVE |
| ACTIVE | No | Greater than 15000ms | INACTIVE |
| INACTIVE | No | Any duration | INACTIVE |
| INACTIVE | Yes | Timer reset | ACTIVE |

StateTask evaluates these conditions periodically using a 100ms delay. The elapsed inactivity duration is calculated from the FreeRTOS tick count.

The state-transition decision is implemented separately through `AppTasks::evaluate_system_state()`, allowing the logic to be verified independently through unit testing.

### System Behavior by State

| Operation | ACTIVE | INACTIVE |
| :--- | :--- | :--- |
| Environmental Sensor Sampling | Enabled | Enabled |
| Motion Detection | Enabled | Enabled |
| Rotary Encoder Processing | Enabled | Enabled |
| Temperature Alarm Evaluation | Enabled | Enabled |
| OLED Telemetry Rendering | Enabled | Display Cleared |
| FreeRTOS Task Execution | Enabled | Enabled |

The INACTIVE state does not place the ESP32 into hardware sleep or suspend its FreeRTOS tasks. It controls whether telemetry is rendered on the OLED display.

The display applies the current system state when the next sensor data or encoder event triggers a display update.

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

This project is developed using Visual Studio Code, PlatformIO, and the ESP-IDF framework for the ESP32. The project can be built for an ESP32 development board and can also be executed using the Wokwi simulator.

### Prerequisites

Before building the project, install the following:

- Visual Studio Code
- PlatformIO IDE extension for Visual Studio Code
- Git for cloning the repository
- Wokwi for Visual Studio Code if the project will be executed using the Wokwi simulator

PlatformIO manages the ESP32 platform, ESP-IDF framework, compiler toolchain, and other required build tools through the project's `platformio.ini` configuration.

### Clone the Repository

Clone the project repository using Git:

```powershell
git clone https://github.com/Kinit-Gwapo/ESP32_FreeRTOS_Multi-sensor.git
```

Move into the project directory:

```powershell
cd ESP32_FreeRTOS_Multi-sensor
```

Alternatively, the repository can be cloned using Visual Studio Code's built-in Git support.

### Open the Project

Open the project directory in Visual Studio Code:

```powershell
code .
```

The root project directory should contain the PlatformIO configuration file:

```text
ESP32_FreeRTOS_Multi-sensor/
├── include/
├── src/
├── test/
├── custom_2MB_partition.csv
├── diagram.json
├── platformio.ini
├── README.md
└── wokwi.toml
```

PlatformIO automatically detects `platformio.ini` and configures the project environments.

### Main Firmware Environment

The normal application firmware uses the `esp32dev` PlatformIO environment:

```ini
[env:esp32dev]
platform = espressif32@^8.0.0
board = esp32dev
framework = espidf
monitor_speed = 115200

board_build.partitions = custom_2MB_partition.csv
```

The environment targets an ESP32 development board and uses the ESP-IDF framework.

A custom partition table named `custom_2MB_partition.csv` is used during the firmware build.

### Application Startup

The normal application begins from `app_main()` in `src/main.cpp`.

During startup, the program:

1. Creates the `AppSensor` and `AppTasks` application objects.
2. Calls `AppSensor::sensor_init()` to initialize the sensors and peripherals.
3. Calls `AppTasks::task_init()` to initialize the FreeRTOS communication objects and create the application tasks.

The application then operates through the six FreeRTOS tasks responsible for sensor acquisition, motion detection, user input, system-state management, temperature alarms, and OLED display updates.

---

## Building the Project

The firmware is built using PlatformIO from the Visual Studio Code interface or directly from the PlatformIO terminal.

### Build Using the Terminal

From the root directory of the project, run:

```powershell
pio run -e esp32dev
```

PlatformIO will compile the ESP-IDF application and its dependencies using the configuration defined under `[env:esp32dev]`.

A successful build ends with a result similar to:

```text
========================= [SUCCESS] =========================
```

The generated firmware files are stored under:

```text
.pio/
└── build/
    └── esp32dev/
```

This directory contains the compiled application and supporting build artifacts.

### Clean the Build

To remove previously generated build files for the normal firmware environment, run:

```powershell
pio run -e esp32dev -t clean
```

The project can then be rebuilt using:

```powershell
pio run -e esp32dev
```

A clean build can be useful after changing the PlatformIO configuration, ESP-IDF build configuration, partition table, or other build-related settings.

### Build and Upload to a Physical ESP32

When a compatible ESP32 development board is connected to the computer, PlatformIO can build and upload the firmware using:

```powershell
pio run -e esp32dev -t upload
```

PlatformIO automatically attempts to detect the connected upload port.

If automatic port detection is unavailable, the upload port can be specified through the PlatformIO configuration or command-line options.

### Serial Monitor

The normal firmware environment configures the serial monitor to operate at 115200 baud.

After uploading the firmware to a physical ESP32, the serial monitor can be opened using:

```powershell
pio device monitor -b 115200
```

The monitor displays runtime information produced by the ESP-IDF logging system, including sensor readings, motion events, rotary encoder events, and Active/Inactive state transitions.

### Build Environments

The project contains separate PlatformIO environments for normal firmware execution and unit testing.

| Environment | Purpose |
| :--- | :--- |
| `esp32dev` | Builds and runs the complete application firmware |
| `esp32dev_test` | Builds and executes the Unity unit tests |

For normal application development, use:

```powershell
pio run -e esp32dev
```

For unit testing, use:

```powershell
pio test -e esp32dev_test
```

The unit-test environment is documented separately in the Unit Testing section.

## Running the Wokwi Simulation

The project supports virtual hardware simulation using Wokwi for Visual Studio Code. This allows the complete ESP32 circuit to run without requiring the physical components.

### Wokwi Project Files

The simulation uses two configuration files located in the project root:

```text
diagram.json
wokwi.toml
```

- `diagram.json` defines the simulated hardware components, wiring, and component settings.
- `wokwi.toml` tells Wokwi which compiled PlatformIO firmware and ELF files to load.

### Simulated Hardware

The Wokwi circuit contains the following components:

| Component | Wokwi Part | ESP32 Connection |
| :--- | :--- | :--- |
| ESP32 | ESP32 DevKit C V4 | Main controller |
| DHT22 | DHT22 Temperature & Humidity Sensor | GPIO 23 |
| LDR | Photoresistor Sensor Module | GPIO 4 (ADC) |
| SSD1306 | 128x64 I2C OLED | SDA GPIO 21, SCL GPIO 22 |
| KY-040 | Rotary Encoder | CLK GPIO 18, DT GPIO 19 |
| PIR | Motion Sensor | GPIO 16 |
| Buzzer | Piezo Buzzer through 220Ω resistor | GPIO 17 |

The DHT22 data line also uses a 1kΩ pull-up resistor. The simulated PIR sensor is configured with a 5-second output delay.

### Wokwi Firmware Configuration

The normal application firmware is selected in `wokwi.toml`:

```toml
[wokwi]
version = 1

# --- Standard Environment for Wokwi ---
firmware = '.pio\build\esp32dev\firmware.bin'
elf = '.pio\build\esp32dev\firmware.elf'

# --- Unit Testing Environment for Wokwi ---
#firmware = '.pio\build\esp32dev_test\firmware.bin'
#elf = '.pio\build\esp32dev_test\firmware.elf'
```

By default, Wokwi therefore loads the firmware produced by the normal `esp32dev` PlatformIO environment.

### Build Before Running

Before starting the simulation, compile the normal application firmware:

```powershell
pio run -e esp32dev
```

The build generates the files referenced by `wokwi.toml`:

```text
.pio/
└── build/
    └── esp32dev/
        ├── firmware.bin
        └── firmware.elf
```

### Start the Simulation

After a successful build:

1. Open the project in Visual Studio Code.
2. Open the Command Palette using `Ctrl+Shift+P`.
3. Select Wokwi: Start Simulator.
4. Wokwi loads `diagram.json` and starts the ESP32 using the firmware specified in `wokwi.toml`.
5. Use the Wokwi interface to interact with the simulated sensors and input devices.
6. Observe the ESP32 runtime messages through the serial monitor.

### Interacting with the Simulated Hardware

While the simulation is running:

- Change the DHT22 temperature and humidity to simulate different environmental conditions.
- Adjust the photoresistor to change the relative light level.
- Trigger the PIR motion sensor to simulate room movement.
- Rotate the KY-040 rotary encoder to change the OLED telemetry view.
- Observe the resulting information on the SSD1306 OLED.
- Change the DHT22 temperature across the configured alarm thresholds to test the piezo buzzer.

The simulation can therefore reproduce the main hardware inputs and outputs without requiring the physical circuit.

### Running Unit-Test Firmware in Wokwi

The project also contains alternative Wokwi firmware paths for the `esp32dev_test` environment:

```toml
#firmware = '.pio\build\esp32dev_test\firmware.bin'
#elf = '.pio\build\esp32dev_test\firmware.elf'
```

These entries are kept commented out during normal simulation. The standard `esp32dev` firmware remains the default configuration for functional simulation.

Unit testing and its terminal results are documented separately in the Unit Testing section.

## Unit Testing

Unit testing was performed using the Unity Test Framework integrated with PlatformIO. The tests verify the system's core decision logic without requiring direct interaction with the simulated sensors or peripherals.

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

The current implementation transitions from Active to Inactive only when the elapsed inactivity time is greater than the configured timeout:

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

The `temperature_recovers` test additionally verifies that `AppSensor::evaluate_temperature()` returns `NORMAL` when a normal temperature reading of 24.0°C follows a high temperature reading of 35.0°C.

The unit tests verify the temperature classification and system-state decision logic independently of the physical peripherals. They do not directly verify buzzer operation, OLED rendering, sensor accuracy, or FreeRTOS task scheduling. These behaviors are covered separately through functional verification.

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

Functional verification was performed using the Wokwi simulator to evaluate the complete system under different simulated environmental conditions and user interactions. The ESP32 firmware, FreeRTOS tasks, sensors, rotary encoder, OLED display, state management, and buzzer were tested together as an integrated system.

All tested functions operated as intended during the simulation.

### Functional Test Results

| Test | Expected Behavior | Observed Result | Status |
| :--- | :--- | :--- | :---: |
| Temperature Reading | DHT22 temperature is read and shown correctly on the OLED | Changes in the simulated temperature were correctly reflected on the OLED | PASS |
| Humidity Reading | DHT22 humidity percentage is read and shown correctly on the OLED | Changes in the simulated humidity percentage were correctly reflected on the OLED | PASS |
| Light Level | Changes in simulated illumination affect the calculated relative light percentage | Adjusting the simulated illumination changed the relative light percentage displayed by the system | PASS |
| Motion Detection | PIR sensor detects simulated movement and updates the motion state | Simulated movement was correctly detected and reflected in the displayed motion state | PASS |
| Motion During Active State | Motion detected within the 15-second inactivity period resets the inactivity timer | PIR movement reset the inactivity period, keeping the system Active and preventing the OLED contents from being cleared | PASS |
| Inactivity Timeout | System becomes Inactive when no motion is detected and the inactivity duration exceeds 15 seconds | After more than 15 seconds without motion, the system transitioned to Inactive and the OLED contents were cleared | PASS |
| Motion Reactivation | Motion detected while the system is Inactive returns it to Active | PIR movement returned the system to the Active state and allowed the OLED to display telemetry again | PASS |
| Rotary Encoder Clockwise Rotation | Clockwise rotation advances to the next telemetry view | Each clockwise rotation correctly advanced through the available OLED views | PASS |
| Rotary Encoder Counterclockwise Rotation | Counterclockwise rotation returns to the previous telemetry view | Each counterclockwise rotation correctly moved through the OLED views in reverse order | PASS |
| OLED Temperature View | OLED displays the current temperature | Temperature data was displayed correctly in degrees Celsius | PASS |
| OLED Humidity View | OLED displays the current humidity | Humidity data was displayed correctly as a percentage | PASS |
| OLED Light View | OLED displays the calculated relative light level | Light level was displayed correctly as a percentage | PASS |
| OLED Motion View | OLED displays the current motion state | The current motion state was displayed correctly | PASS |
| Display Responsiveness | Sensor and rotary encoder changes are reflected on the OLED without significant delay | Display changes occurred with little to no noticeable delay during the simulation | PASS |
| Low Temperature Alarm | Temperature at or below 18°C activates the buzzer | The buzzer activated when the low-temperature threshold was reached | PASS |
| Normal Temperature | Temperature between the alarm thresholds keeps the buzzer inactive | The buzzer remained inactive within the normal temperature range | PASS |
| High Temperature Alarm | Temperature at or above 30°C activates the buzzer | The buzzer activated when the high-temperature threshold was reached | PASS |
| Alarm Recovery | Returning the temperature to the normal range disables the buzzer | The buzzer stopped after the temperature returned to the normal range | PASS |

### Sensor Data Verification

The DHT22 temperature and humidity values were adjusted through the Wokwi simulation to verify that changes in the simulated environment were correctly acquired and processed by the ESP32.

Changes in temperature were correctly reflected on the OLED in degrees Celsius. Changes in humidity were also correctly propagated from the simulated DHT22 sensor to the OLED and displayed as percentages.

The Wokwi photoresistor was tested by changing its simulated illumination level. These changes produced corresponding ADC readings that the firmware converted into a relative light percentage. The resulting percentage changed appropriately and was correctly displayed on the OLED.

### Motion Detection and System State Verification

The PIR motion sensor was tested together with the Active/Inactive state management and OLED display behavior.

While the system was Active, detecting motion within the 15-second inactivity period reset the inactivity timer. Repeated movement therefore kept the system in the Active state and prevented the OLED contents from being cleared.

When no motion was detected and the inactivity duration exceeded 15 seconds, the system transitioned to the Inactive state and the OLED contents were cleared.

Motion was then triggered again while the system was Inactive. The PIR detection caused the system to return to the Active state, allowing the OLED to display telemetry again.

The PIR state was also verified through the Motion view of the OLED. The displayed motion status correctly corresponded with the simulated PIR sensor state.

### Rotary Encoder and Display Navigation Verification

The KY-040 rotary encoder was tested to verify navigation between the available OLED telemetry views.

Clockwise rotation advanced through the display modes in the following order:

```text
Temperature → Humidity → Light → Motion → Temperature
```

Counterclockwise rotation navigated through the same modes in reverse:

```text
Temperature → Motion → Light → Humidity → Temperature
```

The OLED correctly changed to the selected telemetry view after rotary encoder input. Navigation occurred with little to no noticeable delay during the simulation.

The encoder could continuously cycle through the available display modes in either direction, allowing each type of sensor information to be viewed without restarting or interrupting the system.

### OLED Display Verification

The SSD1306 OLED correctly displayed each of the four available telemetry views:

- Temperature in degrees Celsius (°C)
- Humidity as a percentage (%)
- Light level as a relative percentage (%)
- Motion as the current motion state

Sensor values and states were displayed using their appropriate representations. Changes in the simulated sensor values were correctly reflected when their corresponding display mode was selected.

The display also responded appropriately to the system state. During the Active state, the selected telemetry view remained available. When the inactivity duration exceeded 15 seconds without motion, the system became Inactive and the OLED contents were cleared.

Motion detection prevented this transition when movement occurred within the inactivity period by resetting the inactivity timer.

### Temperature Alarm Verification

The temperature alarm was verified by changing the simulated DHT22 temperature across the configured temperature thresholds.

- At or below 18°C, the system entered the low-temperature alarm state and activated the buzzer.
- Above 18°C and below 30°C, the system remained in the normal temperature state and the buzzer remained inactive.
- At or above 30°C, the system entered the high-temperature alarm state and activated the buzzer.

The temperature was also returned from an alarm condition to the normal range. The system correctly returned to the normal temperature state and disabled the buzzer.

This verified both activation and recovery of the temperature alarm.

### Overall Result

The Wokwi functional verification demonstrated that the individual hardware interfaces and FreeRTOS tasks operated correctly as an integrated system.

Temperature, humidity, light level, and motion information were correctly acquired and presented on the OLED. The rotary encoder successfully navigated between all four telemetry views with little to no noticeable delay.

PIR motion detection correctly interacted with the system-state logic. Motion within the inactivity period kept the system Active and prevented the OLED contents from being cleared. After more than 15 seconds without motion, the system transitioned to Inactive, while subsequent motion returned it to the Active state.

The temperature alarm also responded correctly to both low and high temperature conditions and returned to its normal state when the temperature returned within the configured range.

All tested functional behaviors operated as intended during the Wokwi simulation.

## Engineering Decisions

The project was designed primarily to demonstrate and apply the fundamental concepts of FreeRTOS, task scheduling, inter-task communication, interrupts, and embedded sensor integration. Because of this, several implementation decisions favor readability and clear separation of responsibilities rather than maximum performance or minimum resource usage.

### 1. Simplified Periodic Sensor Acquisition

The DHT22 and LDR are handled together by SensorTask and sampled once every 2 seconds.

Instead of creating separate tasks or attempting to begin multiple sensor operations within a very small time window, the sensors are read sequentially:

```text
DHT22 Reading → LDR Reading → Package Data → Dispatch Data → Wait for Next Period
```

This approach was chosen because the environmental measurements do not require precise synchronization. Temperature, humidity, and room lighting normally change slowly compared with the task's sampling interval.

Keeping these sensors inside one periodic task also makes the sensor acquisition process easier to understand and avoids introducing additional synchronization mechanisms solely to coordinate multiple sensor tasks.

Timing-sensitive communication is still handled where required. In particular, the DHT22's data protocol uses microsecond-level timing during its signal acquisition.

### 2. Separate Tasks Based on Responsibility

The application divides its behavior into six FreeRTOS tasks:

- SensorTask
- DisplayTask
- InputTask
- AlarmTask
- MotionTask
- StateTask

Each task has a specific responsibility instead of placing the entire application inside one continuous loop.

This structure was selected to demonstrate how an embedded application can be divided into independent FreeRTOS responsibilities. It also makes the relationship between producers, consumers, periodic tasks, and event-driven tasks easier to observe.

The resulting architecture is not intended to minimize the number of tasks. Instead, it emphasizes task organization and the basic operation of a real-time operating system.

### 3. Multiple Queues for Independent Data Consumers

SensorTask sends the same `SensorData` structure to both `sensorQueue` and `alarmQueue`.

```text
                         ┌── sensorQueue ──→ DisplayTask
SensorTask → SensorData ─┤
                         └── alarmQueue ───→ AlarmTask
```

Using separate queues creates an independent communication path for each consumer.

DisplayTask can process sensor information for the OLED while AlarmTask can independently evaluate the same temperature information for the buzzer.

An alternative design could use a shared data structure, task notifications, or another synchronization mechanism to reduce data duplication. However, doing so would change the current data flow and introduce additional shared-data synchronization.

The multiple-queue approach was therefore retained because it keeps the producer-consumer relationships simple and explicit. The trade-off is additional data copying and the possibility of additional delay when a destination queue is full.

### 4. Queue Set for Display Events

DisplayTask needs to respond to two different sources:

- New sensor telemetry from `sensorQueue`
- New display modes from `inputQueue`

Instead of continuously checking both queues, the two queues are placed inside `displayQueueSet`.

This allows DisplayTask to remain blocked until one of the queues contains new information. The design demonstrates the use of a FreeRTOS Queue Set while avoiding continuous polling of both communication channels.

### 5. Event Group for Shared System State

Motion and Active/Inactive states are represented using bits in `systemEventGroup`.

The event group provides a centralized location where different tasks can read or modify system-wide state without creating separate Boolean variables for every task.

`EVENT_MOTION` represents the current PIR motion state, while `EVENT_ACTIVE` represents whether the system is currently Active or Inactive.

This approach was selected because multiple tasks require access to these states:

- MotionTask updates the motion state.
- StateTask evaluates motion and controls the Active/Inactive state.
- SensorTask includes the current motion state in `SensorData`.
- DisplayTask checks the Active state before updating the OLED.

### 6. Periodic PIR Evaluation

The PIR sensor is evaluated by MotionTask every 100ms instead of using a GPIO interrupt.

This was chosen to keep motion handling straightforward and easy to follow. A 100ms polling period is sufficiently responsive for the intended room-monitoring demonstration, where human movement does not require microsecond-level detection.

The polling approach also makes the relationship between MotionTask, the event group, and StateTask easier to demonstrate.

### 7. Interrupt-Assisted Rotary Encoder

The rotary encoder uses a GPIO interrupt on the CLK signal rather than continuously polling both encoder pins.

The encoder hardware and GPIO interrupt are initialized once during sensor initialization. When a rising edge occurs on the CLK signal, the interrupt service routine checks the DT signal to determine whether the encoder was rotated clockwise or counterclockwise.

The interrupt service routine only records the detected direction and indicates that a new encoder event is available. The higher-level processing is then handled by InputTask during its 10ms execution period.

This design was selected to keep the interrupt service routine short and avoid performing display updates, queue operations, or other larger application operations directly inside the interrupt.

The approach demonstrates the separation between:

```text
Hardware Event → ISR → Stored Encoder State → InputTask → inputQueue → DisplayTask

### 8. Centralized Active/Inactive State Management

StateTask is responsible for deciding whether the system should remain Active or become Inactive.

MotionTask only reports the motion state. It does not directly control the OLED or inactivity behavior.

This separation was selected so that motion detection and system-state decisions remain independent responsibilities:

```text
PIR → MotionTask → EVENT_MOTION → StateTask → EVENT_ACTIVE
                                             ↓
                                        DisplayTask
```

The resulting state logic can also be tested independently through `evaluate_system_state()` without requiring the physical PIR sensor or OLED.

### 9. Simple Temperature Alarm Classification

Temperature alarm behavior uses three states:

```text
LOW_TEMPERATURE
NORMAL
HIGH_TEMPERATURE
```

The fixed thresholds are:

```text
Temperature <= 18°C  → Low Temperature
18°C < Temperature < 30°C → Normal
Temperature >= 30°C → High Temperature
```

This direct threshold-based implementation was chosen because the purpose of the alarm is to demonstrate sensor-data processing and actuator control rather than implement an advanced environmental control algorithm.

### 10. Separation Between Hardware and FreeRTOS Responsibilities

The project separates most hardware-related operations into `AppSensor` and FreeRTOS-related operations into `AppTasks`.

`AppSensor` handles operations such as:

- DHT22 communication
- LDR ADC conversion
- PIR GPIO reading
- Rotary encoder state
- SSD1306 rendering
- Buzzer control

`AppTasks` handles:

- FreeRTOS tasks
- Queues
- Queue sets
- Event groups
- Mutexes
- Task timing
- System-state coordination

This separation was selected to make the program easier to understand and maintain. It also prevents the main application entry point from containing the complete system implementation.

The resulting `app_main()` only initializes the hardware module and starts the FreeRTOS task module.

---

## Limitations

The current implementation successfully demonstrates the intended FreeRTOS multi-sensor system, but several limitations result from the simplified design decisions.

### 1. Sensors Are Not Sampled Simultaneously

The DHT22 and LDR are read sequentially inside SensorTask rather than being sampled at exactly the same instant.

The DHT22 operation is completed before the LDR reading is taken. Therefore, the temperature, humidity, and light values inside one `SensorData` structure do not represent measurements captured at precisely the same time.

For the current application, this difference is small compared with the 2-second sampling interval and the relatively slow changes in room environmental conditions.

### 2. PIR Uses Periodic Polling

MotionTask checks the PIR sensor every 100ms.

A state change that occurs between two polling operations is therefore not observed until the next MotionTask execution. Very short signals occurring entirely between polling intervals could theoretically be missed.

For the current room-motion application and simulated PIR behavior, this polling interval provides adequate responsiveness.

### 3. Multiple Sensor Data Copies

SensorTask sends a copy of `SensorData` to both `sensorQueue` and `alarmQueue`.

This consumes more queue memory than a design where consumers access one synchronized shared data structure.

Because both sends use `portMAX_DELAY`, SensorTask may also remain blocked if either destination queue becomes full until queue space becomes available.

### 4. Display State Changes Are Not Direct Display Events

`displayQueueSet` contains only `sensorQueue` and `inputQueue`.

A change to `EVENT_ACTIVE` does not directly wake DisplayTask. Therefore, when StateTask changes the system from Active to Inactive or back to Active, the OLED applies that state during the next sensor or rotary encoder display event.

With SensorTask producing new telemetry every 2 seconds, this can introduce a short delay between a system-state transition and the corresponding OLED update.

### 5. Sensor Failure Uses Zero as a Fallback Value

When DHT22 acquisition fails, the temperature and humidity values placed into `SensorData` are set to `0.0`. A failed LDR acquisition similarly produces a light value of `0`.

This keeps the data structure simple because every consumer always receives valid numeric fields.

However, a failed DHT22 temperature reading of `0.0°C` also falls within the low-temperature alarm range. Therefore, a DHT22 communication failure could be interpreted by AlarmTask as a valid low-temperature condition.

The current `SensorData` structure does not include separate validity flags that allow consumers to distinguish a failed measurement from an actual zero reading.

### 6. LDR Percentage Is a Relative Measurement

The LDR implementation uses fixed raw ADC values representing the expected dark and bright limits and maps the resulting value between 0% and 100%.

The resulting value is therefore a **relative light percentage**, not a calibrated measurement of illumination in lux.

Changes in Wokwi's simulated illumination correctly affect this percentage, but the percentage should not be interpreted as an absolute physical light measurement.

### 7. Rotary Encoder Events Can Be Combined

The rotary encoder interrupt records the latest detected direction using shared state, while InputTask processes the stored event every 10ms.

This simple approach is sufficient for normal user interaction and keeps the ISR and task communication easy to understand. However, the encoder events themselves are not individually queued.

If multiple encoder edges occur before InputTask processes the stored state, the latest event may replace an earlier unprocessed event. Very rapid encoder rotation could therefore cause some intermediate steps to be missed.

For the intended manual rotary encoder interaction, this behavior did not affect normal operation during functional verification.

### 8. Limited Physical Input Conditioning

The current implementation is primarily verified through Wokwi. The simulated rotary encoder is configured without contact bounce.

Physical rotary encoders may produce electrical bouncing and noise that require additional software or hardware debouncing.

Similarly, real sensor readings may contain noise and variations that are not fully represented by the simulator.

### 9. Fixed Configuration Values

Several application parameters are currently fixed in the firmware, including:

- GPIO assignments
- 2-second environmental sensor sampling period
- 100ms PIR polling period
- 100ms state evaluation period
- 15-second inactivity timeout
- 18°C low-temperature threshold
- 30°C high-temperature threshold
- LDR dark and bright ADC reference values

Changing these values currently requires modifying and rebuilding the firmware.

### 10. Inactive State Is a Logical State Only

The Inactive state clears the OLED contents but does not place the ESP32 into a hardware power-saving or sleep mode.

Sensor acquisition, motion detection, state evaluation, input handling, and the other FreeRTOS tasks continue to operate while the system is Inactive.

The current Active/Inactive mechanism is therefore intended for application-state management rather than power management.

### 11. Limited Runtime Error Recovery

The application checks whether queues, the event group, and the serial mutex are successfully created and reports failures through the serial monitor.

However, the current implementation does not provide a complete recovery procedure if these FreeRTOS objects cannot be created. Task creation results are also not currently used to perform application-level recovery.

The design assumes that the required resources are successfully available during normal startup.

---

## Future Improvements

The current system can be extended while preserving the existing FreeRTOS architecture and separation between hardware and task responsibilities.

### 1. Independent or Coordinated Sensor Acquisition

Environmental sensors could be handled through independent acquisition mechanisms when more precise measurement timing is required.

Instead of sequentially completing each sensor operation, future implementations could coordinate sensor acquisition so that measurements represent a more closely aligned sampling period.

This would be more useful if additional sensors with longer conversion times or stricter timing requirements are added.

### 2. Event-Driven PIR Detection

The PIR sensor could use a GPIO interrupt instead of periodic 100ms polling.

The interrupt could notify MotionTask through a task notification, queue, or event mechanism. MotionTask could then remain blocked until a motion event occurs rather than waking periodically.

This would reduce unnecessary task execution while improving response time to motion transitions.

### 3. Improved Sensor Data Distribution

The duplicated `SensorData` queues could be replaced or redesigned if memory efficiency and latency become more important.

Possible approaches include:

- A synchronized shared latest-data structure
- Task notifications for simple events
- A central data-processing task
- Separate queues containing only the fields required by each consumer

For example, AlarmTask only requires temperature information, while DisplayTask requires the complete telemetry structure.

Such changes could reduce unnecessary data copying, although they would make the communication architecture more complex.

### 4. Direct System-State Notification to DisplayTask

A dedicated state event could be added to the display communication path so that Active/Inactive transitions immediately wake DisplayTask.

This would allow the OLED to clear immediately when the system becomes Inactive and refresh immediately when the system becomes Active, instead of waiting for the next sensor or encoder queue event.

### 5. Sensor Validity Information

`SensorData` could be extended with validity information for individual measurements.

For example:

```cpp
bool dhtValid;
bool ldrValid;
```

Consumers could then distinguish between:

```text
Valid temperature of 0°C
```

and:

```text
DHT22 communication failure
```

AlarmTask could ignore invalid temperature readings instead of interpreting the fallback value as a low-temperature condition.

### 6. Sensor Filtering and Calibration

Future versions could improve the quality of sensor readings through:

- ADC averaging
- Moving-average filtering
- LDR calibration
- DHT22 validation
- Physical sensor calibration

The LDR could also be calibrated against a known light meter if an approximate lux measurement is required instead of the current relative percentage.

### 7. Improved Rotary Encoder Event Handling

The rotary encoder ISR could directly communicate individual encoder events to InputTask using an ISR-safe FreeRTOS mechanism.

Possible improvements include:

- ISR-safe queues
- Direct-to-task notifications
- Software debouncing
- Hardware debouncing

This would preserve individual encoder events during rapid rotation and improve reliability when using a physical rotary encoder.

The current implementation was intentionally kept simpler because storing the latest encoder direction is sufficient for demonstrating interrupt handling and task-based processing in the present system.

### 8. Configurable System Parameters

Application parameters could be moved into centralized configuration constants or ESP-IDF Kconfig options.

Configurable parameters could include:

- Temperature alarm thresholds
- Sensor sampling period
- PIR polling period
- Inactivity timeout
- LDR calibration values
- GPIO assignments

This would allow the application to be adapted without modifying the main implementation logic.

### 9. Power Management

The current logical Inactive state could be extended with ESP32 power-management features.

Possible improvements include reducing peripheral activity, lowering CPU activity, or using an appropriate ESP32 sleep mode when the application does not require continuous operation.

Motion or another external event could then be used as part of the wake-up strategy where supported by the selected hardware design.

### 10. Expanded Hardware Verification

The current Wokwi simulation provides functional verification of the implemented system behavior.

Future development could repeat the same verification using physical hardware to evaluate conditions that simulation cannot fully reproduce, including:

- Sensor noise
- ADC variation
- Rotary encoder contact bounce
- Electrical interference
- Real PIR behavior
- Sensor accuracy
- Power consumption
- Long-duration system stability

### 11. Expanded Error Handling

Startup and runtime error handling could be extended so that failures in task creation, queue creation, peripheral initialization, or sensor communication result in defined recovery behavior.

Depending on the failure, the application could retry initialization, disable only the affected subsystem, report a fault state, or safely restart the system.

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
