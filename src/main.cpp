#include "myROTARYENCODER_Setup.hpp" // Poll Rotary input
#include "myBUZZER_Setup.hpp" // Buzzer Temperature Configuration
#include "myESP_SSD1306_I2C_Setup.h" // OLED Display I2C Automated Driver Setup
#include <string> // For String Printing
#include "mySYSTEMSTATE_Logic.h"
extern "C" {
    #include "myDHT22_Setup.h" // Process DHT22 Data
    #include "ldr.h" // Process LDR Data
    #include "myPIR_Setup.h" // Pir pin Setup
}

const char *SERIALMONITOR_TAG = "MAIN APP"; // ESP_LOG Tagname

void SensorTask(void *pvParameters) {
    TickType_t xLastWakeTime = xTaskGetTickCount();
    dhtPin_Setup(1ULL << GPIO_NUM_23);

    while(true) {
        float temperature = 0.0f; float humidity = 0.0f;
        esp_err_t DHT22 = dht22_start(&temperature, &humidity);
        if(DHT22 == ESP_OK) {
            if(xSemaphoreTake(serialMutex, portMAX_DELAY) == pdPASS) {
                ESP_LOGI(SERIALMONITOR_TAG, "Temp: %.1f C, Humidity: %.1f%%", temperature, humidity);
                xSemaphoreGive(serialMutex);
            }     
        }

        int raw_value = 0; int percentage = 0;
        esp_err_t LDR = ldrmodule_read_percentage(&percentage, &raw_value);
        if(LDR == ESP_OK) {
            // Range
            if(xSemaphoreTake(serialMutex, portMAX_DELAY) == pdPASS) {
                ESP_LOGI(SERIALMONITOR_TAG, "LDR Percentage: %d%% (Raw: %d)", percentage, raw_value);
                xSemaphoreGive(serialMutex);
            }
        }

        // Send everything through the single RTOS interface
        rtos_send_sensor_data(DHT22, temperature, humidity, LDR, percentage);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(2000));
    }
}

void DisplayTask(void *pvParameters) {
    SensorData receivedDataforDisplayTask = {0.0f, 0.0f, 0, false};
    uint8_t currentMode = 0;
    myI2C_Config();

    while(true) {
        QueueSetMemberHandle_t activeMember = xQueueSelectFromSet(displayQueueSet, portMAX_DELAY);

        if(activeMember == sensorQueue) xQueueReceive(sensorQueue, &receivedDataforDisplayTask, 0);
        if(activeMember == inputQueue) xQueueReceive(inputQueue, &currentMode, 0);

        bool isActive = (xEventGroupGetBits(systemEventGroup) & EVENT_ACTIVE) != 0;

        // Hand off everything to the hardware module function
        display_update_screen(&receivedDataforDisplayTask, currentMode, isActive);
    }
}

void InputTask(void *pvParameters) {
    TickType_t xLastWakeTime = xTaskGetTickCount();
    rotaryEncoder_GPIO_Setup();
    uint8_t prevcurrentEncodeMode = 0;

    while(true) {
        uint8_t currentEncodeMode = (uint8_t)checkRotaryEncoder();
        rotaryEncoder_SendData(&currentEncodeMode, &prevcurrentEncodeMode);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10));
    }
}

void AlarmTask(void *pvParameters) {
    SensorData receivedDataforAlarmTask = {0.0f, 0.0f, 0, false};
    buzzerPin_Setup(1ULL << GPIO_NUM_17);

    while(true) {
        if(xQueueReceive(alarmQueue, &receivedDataforAlarmTask, portMAX_DELAY) == pdPASS) {
            AlarmState currentResult = evaluateTemperature(receivedDataforAlarmTask.dht22_temp);
            buzzer_Update(currentResult);
        }
    }
}

void MotionTask(void *pvParameters) {
    bool prevstatus = false;
    pirPin_Setup(1ULL << GPIO_NUM_16);

    while(true) {
        bool status = gpio_get_level(GPIO_NUM_16);

        pir_evaluateMotion(status, &prevstatus);

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void StateTask(void *pvParameters) {
    TickType_t xLastWaketime = xTaskGetTickCount();
    const uint32_t TIMEOUT_MS = 15000;

    while(true) {
        EventBits_t bits = xEventGroupGetBits(systemEventGroup);
        bool isActive = (bits & EVENT_ACTIVE) != 0;
        bool isMotion = (bits & EVENT_MOTION) != 0;

        if (isMotion) {
            xLastWaketime = xTaskGetTickCount();
        }

        uint32_t elapsedMs = pdTICKS_TO_MS(xTaskGetTickCount() - xLastWaketime);

        // Call the pure logic function (100% unit-testable)
        bool nextActiveState = evaluateSystemState(isActive, isMotion, elapsedMs, TIMEOUT_MS);

        // Handle transitions based on the pure logic's decision
        if (isActive && !nextActiveState) {
            xEventGroupClearBits(systemEventGroup, EVENT_ACTIVE);
            if (xSemaphoreTake(serialMutex, portMAX_DELAY)) {
                ESP_LOGI(SERIALMONITOR_TAG, "Inactivity timeout (15s) reached! State changed: ACTIVE -> INACTIVE");
                xSemaphoreGive(serialMutex);
            }
        } else if (!isActive && nextActiveState) {
            xEventGroupSetBits(systemEventGroup, EVENT_ACTIVE);
            if (xSemaphoreTake(serialMutex, portMAX_DELAY)) {
                ESP_LOGI(SERIALMONITOR_TAG, "Motion Detected! State changed: INACTIVE -> ACTIVE");
                xSemaphoreGive(serialMutex);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100)); // Evaluate state every 100ms
    }
}

extern "C" void app_main() {
    ESP_LOGI(SERIALMONITOR_TAG, "\nBCA152 FreeRTOS Multi-sensor\nSystem Starting...");

    // Hardware LDR Initial Config
    ldrmodule_adc_setup();

    rtos_sync_init();
    rtos_queues_init();
    rtos_tasks_init();

    while(true) { // Free to use with FreeRTOS (Just avoid using delay that halts the CPU/Core/s)
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}