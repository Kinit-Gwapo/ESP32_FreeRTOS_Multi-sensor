# ESP32 FreeRTOS Multi-sensor

A room-monitoring and alert system developed using ESP32, ESP-IDF, FreeRTOS, and PlatformIO.

## Project Overview

The system monitors temperature, humidity, relative light level, and motion. An OLED displays the selected measurement, a rotary encoder navigates between views, and a piezo buzzer signals abnormal temperatures. The project emphasizes practical FreeRTOS fundamentals rather than strict real-time guarantees or maximum resource efficiency.

## Features

- Periodic temperature, humidity, and relative light monitoring.
- PIR-based motion detection and automatic display inactivity management.
- Four OLED telemetry views with bidirectional rotary encoder navigation.
- Automatic low- and high-temperature audible alarms.

## Learning Objectives

- Configure ESP-IDF projects with PlatformIO and simulate hardware using Wokwi.
- Apply task priorities, periodic scheduling, blocking queues, queue sets, event groups, and mutexes.
- Separate interrupt handling, peripheral operations, and task-level processing.
- Implement centralized state logic and verify it using Unity and static analysis.

## System Architecture

<img width="1349" height="717" alt="ESP32 Multi-Sensor Room Monitoring System Architecture" src="https://github.com/user-attachments/assets/9bd7f10a-396e-42b9-9834-6288751798be" />

## FreeRTOS Architecture

<img width="1390" height="744" alt="FreeRTOS Architecture" src="https://github.com/user-attachments/assets/3b01ae4e-d0f2-403b-a82f-42bbe6415733" />

## Hardware / Simulated Components

<div align="center">

| Component | Role |
| :--- | :--- |
| ESP32 DevKit C V4 | Dual-core MCU; runs the firmware and FreeRTOS tasks |
| DHT22 | Temperature and relative humidity measurement |
| LDR module | Analog light reading converted to a relative 0–100% value |
| PIR sensor | Digital motion detection; simulated HIGH output duration of 5 seconds |
| KY-040 rotary encoder | Rotation-based navigation; push button unused |
| SSD1306 OLED | 128×64 I2C telemetry display |
| Passive piezo buzzer | PWM-driven temperature alarm, with 220Ω series resistor in the simulation |

The simulated DHT22 data line uses a 1kΩ pull-up resistor.

</div>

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

<div align="center">

| Task | Responsibility | Execution pattern | Priority |
| :--- | :--- | :--- | ---: |
| InputTask | Process stored rotary encoder events | `vTaskDelayUntil()`, 10ms period | 3 |
| MotionTask | Read PIR and update motion bit | `vTaskDelay()`, 100ms delay | 3 |
| StateTask | Evaluate inactivity and system state | `vTaskDelay()`, 100ms delay | 3 |
| SensorTask | Acquire DHT22 and LDR readings and dispatch telemetry | `vTaskDelayUntil()`, 2000ms period | 2 |
| AlarmTask | Classify temperature and control buzzer | Blocking queue receive | 2 |
| DisplayTask | Render telemetry or clear OLED | Blocking queue-set receive | 1 |

</div>

### Priority Configuration Rationale

User input, motion detection, and state evaluation receive the highest application priorities to favor timely processing. Sensor acquisition and alarm handling share priority 2 because they form a producer-consumer path. Display rendering uses priority 1 because it is a visual output operation.

`vTaskDelayUntil()` schedules against a periodic tick reference, while `vTaskDelay()` delays relative to the point at which it is called. Actual execution depends on processing time, scheduling, and resource availability; priorities do not guarantee deadlines.

### Task Profiles

- **InputTask:** Processes direction and event flag recorded by the CLK rising-edge ISR. Updates the display mode and sends changed modes to `inputQueue`.
- **MotionTask:** Reads PIR output, sets or clears `EVENT_MOTION`, and logs LOW-to-HIGH transitions.
- **StateTask:** Reads motion and Active bits, resets the inactivity reference during detected motion, and calls `evaluate_system_state()` to update the Active bit.
- **SensorTask:** Reads DHT22 followed by LDR, logs readings, packages telemetry with the latest motion bit, and sends it to both telemetry queues. Failed environmental readings are replaced with zero.
- **AlarmTask:** Waits for telemetry and calls `evaluate_temperature()` and `buzzer_update()`.
- **DisplayTask:** Waits for telemetry or mode changes, updates its local data, reads the Active bit, and calls `ssd1306_screen_update()`.

## Inter-Task Communication

<div align="center">

| Object | Producer | Consumer | Payload / configuration |
| :--- | :--- | :--- | :--- |
| `sensorQueue` | SensorTask | DisplayTask | 5 `SensorData` items |
| `alarmQueue` | SensorTask | AlarmTask | 5 `SensorData` items |
| `inputQueue` | InputTask | DisplayTask | 5 `uint8_t` mode indices |
| `displayQueueSet` | Sensor and input queues | DisplayTask | Combined capacity of 10 items |
| `systemEventGroup` | MotionTask, StateTask | StateTask, SensorTask, DisplayTask | `EVENT_MOTION`, `EVENT_ACTIVE` |
| `serialMutex` | Logging tasks | Logging tasks | Mutual exclusion for application logs |

</div>

The telemetry queues use `portMAX_DELAY` when sending; `inputQueue` uses a zero blocking timeout. `displayQueueSet` lets DisplayTask wait on either of its two input queues. A system-state change alone does not wake DisplayTask.

`EVENT_ALARM` is reserved but unused; alarm handling uses `alarmQueue`.

## State Machine

<img width="1196" height="658" alt="State Machine" src="https://github.com/user-attachments/assets/5462e85c-784a-4f79-80a6-7d906f2aaf0b" />

The system starts Active. StateTask evaluates the following transitions using the FreeRTOS tick count.

<div align="center">

| Current state | Motion detected | Elapsed inactivity | Next state |
| :--- | :--- | :--- | :--- |
| Active | Yes | Reference reset | Active |
| Active | No | ≤ 15000ms | Active |
| Active | No | > 15000ms | Inactive |
| Inactive | No | Any duration | Inactive |
| Inactive | Yes | Reference reset | Active |

</div>

Inactive clears the OLED on the next display update. Sensor acquisition, alarm evaluation, and all other tasks continue operating. The OLED controller remains initialized; the ESP32 does not enter sleep.

### Temperature Alarm Logic

<div align="center">

| Temperature | Alarm state | Buzzer |
| :--- | :--- | :--- |
| ≤ 18°C | `LOW_TEMPERATURE` | On |
| > 18°C and < 30°C | `NORMAL` | Off |
| ≥ 30°C | `HIGH_TEMPERATURE` | On |

</div>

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


## Getting Started

Install Visual Studio Code, the PlatformIO IDE extension, and Git. Install Wokwi for VS Code if simulation is required.

```powershell
git clone https://github.com/Kinit-Gwapo/ESP32_FreeRTOS_Multi-sensor.git
cd ESP32_FreeRTOS_Multi-sensor
code .
```

PlatformIO reads `platformio.ini` and manages the build tools. The project uses the `esp32dev` application environment and `esp32dev_test` unit-test environment, both with `custom_2MB_partition.csv`.

## Building the Project

```powershell
pio run -e esp32dev
```

The generated firmware is stored in `.pio/build/esp32dev/`. To remove previous build artifacts, run `pio run -e esp32dev -t clean` before rebuilding.

For a compatible physical ESP32 board:

```powershell
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

The serial monitor displays telemetry, encoder events, motion detection, and state transitions.

## Running the Wokwi Simulation

`diagram.json` defines the circuit, while `wokwi.toml` selects the compiled firmware:

```toml
[wokwi]
version = 1
firmware = '.pio\build\esp32dev\firmware.bin'
elf = '.pio\build\esp32dev\firmware.elf'
```

1. Build the normal firmware using `pio run -e esp32dev`.
2. Open the project in VS Code and press `Ctrl+Shift+P`.
3. Select **Wokwi: Start Simulator**.
4. Adjust DHT22 and photoresistor values, trigger PIR motion, and rotate the encoder to observe the OLED and buzzer behavior.

The configuration also contains commented firmware and ELF paths for `esp32dev_test`. Keep the normal application paths active for functional simulation.

## Unit Testing

Unity tests in `test/test_logic/test_main.cpp` verify state-transition and temperature-classification logic independently of peripheral operations.

### Test Environment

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

The `PIO_UNIT_TESTING` macro excludes the normal application entry point so that the test program supplies its own `app_main()`.

```powershell
pio test -e esp32dev_test
```

Optionally clean the test environment with `pio run -e esp32dev_test -t clean` before testing.

### System-State Tests

<div align="center">

Six tests verify the Active/Inactive state logic and its 15-second inactivity timeout.

| Test | Input Condition | Expected Result |
| :--- | :--- | :--- |
| `active_before_timeout` | Active, no motion, 14999 ms elapsed | Active |
| `active_at_timeout` | Active, no motion, 15000 ms elapsed | Active |
| `active_after_timeout` | Active, no motion, 15001 ms elapsed | Inactive |
| `active_with_motion` | Active with motion detected | Active |
| `inactive_without_motion` | Inactive with no motion | Inactive |
| `inactive_with_motion` | Inactive with motion detected | Active |

</div>

### Temperature Alarm Tests

<div align="center">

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

</div>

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

<div align="center">

| Test Category | Tests | Passed | Failed | Ignored |
| :--- | ---: | ---: | ---: | ---: |
| System-State Logic | 6 | 6 | 0 | 0 |
| Temperature Alarm Logic | 7 | 7 | 0 | 0 |
| **Total** | **13** | **13** | **0** | **0** |

The tests establish the correctness of the tested decision logic, not peripheral accuracy or scheduling deadlines.

</div>

## Static Code Analysis

PlatformIO is configured to run Cppcheck and Clang-Tidy. Run both using `pio check`. The following selected Cppcheck style findings were addressed after restructuring the firmware:

| Finding | Location (reported) | Resolution |
| :--- | :--- | :--- |
| `variableScope` | `AppSensor.cpp:176` | Move `temp_text` inside the active-display block |
| `unreadVariable` | `AppTasks.cpp:112–115` | Remove redundant initial assignments to temperature, humidity, raw ADC value, and light percentage; retain initialization at the beginning of each iteration |

The changes preserve application behavior. Run `pio check --tool cppcheck` to verify the selected warnings no longer appear. This section does not claim that every static-analysis finding has been resolved.

## Functional Verification

The integrated firmware was tested in Wokwi by changing simulated sensor readings and interacting with the rotary encoder.

| Test | Observed result | Status |
| :--- | :--- | :---: |
| Temperature | OLED reflected DHT22 temperature in Celsius | PASS |
| Humidity | OLED reflected relative humidity (displayed as RH) | PASS |
| Light | Changes in simulated lux changed the displayed relative percentage | PASS |
| Motion status | OLED correctly showed `DETECTED` or `CLEAR` | PASS |
| Motion during Active state | Motion reset the inactivity reference and prevented the OLED from clearing | PASS |
| Inactivity | After the timeout, the system became Inactive and the OLED cleared | PASS |
| Motion reactivation | Motion restored the Active state and telemetry display | PASS |
| Rotary navigation | Clockwise and counterclockwise rotation cycled through all four views with little to no noticeable delay | PASS |
| Temperature alarm | Low and high thresholds activated the buzzer; normal readings disabled it | PASS |

All reported functional tests passed. Display navigation was responsive during the simulation; no quantitative latency or physical sensor accuracy measurements were performed.

## Engineering Decisions

The design prioritizes understanding fundamental FreeRTOS mechanisms and preserving a clear data flow over maximum optimization.

- **Sequential acquisition:** DHT22 and LDR share one periodic task because closely synchronized environmental measurements are not required. Separate acquisition tasks would add coordination complexity. Microsecond timing is retained within the DHT22 protocol, with a critical section around its 40-bit reception.
- **Task and module separation:** Dedicated tasks demonstrate periodic and event-driven execution, while `AppSensor` and `AppTasks` separate peripheral operations from RTOS coordination. Centralized state evaluation also makes the decision logic independently testable.
- **Independent consumer queues:** Separate display and alarm queues retain the existing producer-consumer data flow without introducing a synchronized shared telemetry buffer. The queue set provides a single blocking wait for display inputs.
- **Mixed input handling:** Periodic PIR sampling is adequate for the simulated motion signal. The rotary encoder uses an interrupt initialized once during sensor setup, keeping the ISR short and deferring navigation to InputTask.
- **Simple state and alarm logic:** Event-group bits represent shared motion and activity states, while direct temperature thresholds demonstrate actuator control without complex control algorithms.

## Limitations

- **Acquisition and response timing:** DHT22 and LDR readings are sequential rather than synchronized. Environmental telemetry and alarm updates depend on the nominal 2-second sampling cycle. PIR and state polling introduce additional response delay; brief PIR signals between reads may be missed.
- **Queue overhead and blocking:** Each telemetry consumer receives a full copy of `SensorData`, even though AlarmTask only uses temperature. A full destination queue can block SensorTask indefinitely until space becomes available.
- **Display-state latency:** State changes do not directly notify DisplayTask. Motion status on the OLED is also a snapshot captured with environmental telemetry, rather than an independent motion event.
- **Invalid readings:** Failed acquisitions are represented as zero, which cannot be distinguished from valid zero readings and may falsely trigger a low-temperature alarm.
- **Encoder event loss:** The ISR stores only the latest direction; rapid rotations can overwrite unprocessed events. A full input queue can also discard mode updates because send failures are not checked.
- **Measurement and hardware validation:** Light percentage uses fixed ADC endpoints rather than calibrated lux. Simulation does not establish physical sensor accuracy, encoder debounce reliability, or long-duration stability.
- **Alarm stability:** Fixed thresholds have no hysteresis, so readings fluctuating around a threshold may repeatedly switch the alarm. The initial PWM duty is nonzero before the first alarm evaluation.
- **Configuration and power:** Parameters are fixed at build time, and the logical Inactive state does not suspend tasks or power down the OLED controller.
- **Error recovery:** RTOS allocation failures are logged but do not stop dependent initialization; task creation and several peripheral operation results are not checked for recovery.

## Future Improvements

- Coordinate independent sensor acquisitions when closer sampling alignment is needed, while respecting each sensor's timing requirements. Consider hardware-assisted DHT22 reception to reduce busy-waiting and critical-section duration.
- Replace PIR polling with edge-triggered notifications and use event-driven inactivity timing where appropriate.
- Reduce telemetry duplication using smaller consumer-specific payloads or synchronized latest-value storage; define bounded queue waits and overflow policies.
- Add motion and system-state notifications to the display update path.
- Include measurement validity flags and a defined sensor-fault alarm policy. Initialize the buzzer off and add temperature hysteresis.
- Buffer encoder events using an ISR-safe queue or suitable counting mechanism, check queue-send results, and implement physical debounce handling.
- Calibrate and filter sensor readings; validate the firmware on physical hardware and measure latency, power consumption, and long-duration stability.
- Centralize configurable thresholds, intervals, pin assignments, and calibration values. Explore peripheral power control and appropriate ESP32 sleep modes.
- Check initialization and runtime return values and define safe retry, fault-reporting, or restart behavior.

## References and Acknowledgments

DHT22 Hardware Design: https://components101.com/sites/default/files/component_datasheet/DHT22%20Sensor%20Datasheet.pdf & https://components101.com/sensors/dht22-pinout-specs-datasheet

DHT22 Wokwi Library: https://github.com/beegee-tokyo/DHTesp

LDR Module Wokwi: https://docs.wokwi.com/parts/wokwi-photoresistor-sensor

SSD1306 Display Driver Library: https://github.com/Chill-Sam/esp-ssd1306 & https://docs.wokwi.com/parts/board-ssd1306

PIR Sensor Wokwi: https://docs.wokwi.com/parts/wokwi-pir-motion-sensor

Markdown Format: https://www.w3schools.com/tools/tool_markdown_table.php & https://github.com/adam-p/markdown-here/wiki/Markdown-Cheatsheet#tables
