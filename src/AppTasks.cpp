#include "AppTasks.hpp"
#include "AppSensor.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"
#include "esp_attr.h"
#include "esp_log.h"

namespace app
{
    namespace
    {
        const char *SERIALMONITOR_TAG = "MAIN APP";
        const char *RTOS_TAG = "RTOS_SETUP";
        const char *ROTARY_TAG = "Rotary Encoder";
        const char *PIR_TAG = "PIR";

        constexpr EventBits_t EVENT_ACTIVE = BIT0;
        constexpr EventBits_t EVENT_MOTION = BIT1;
        constexpr EventBits_t EVENT_ALARM = BIT2;
    }

    // Original single-system RTOS handles, now private to AppTasks.
    struct AppTasks::rtos_objects
    {
        QueueHandle_t sensorQueue = NULL;
        QueueHandle_t inputQueue = NULL;
        QueueHandle_t alarmQueue = NULL;
        QueueSetHandle_t displayQueueSet = NULL;
        SemaphoreHandle_t serialMutex = NULL;
        EventGroupHandle_t systemEventGroup = NULL;
    };

    AppTasks::rtos_objects AppTasks::rtos;

    void AppTasks::dht_start_delay(void)
    {
        vTaskDelay(pdMS_TO_TICKS(18));
    }

    // The original local spinlock protects only the 40-bit reception.
    esp_err_t IRAM_ATTR AppTasks::dht_receive_critical(AppSensor &sensor, uint8_t *data)
    {
        portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
        portENTER_CRITICAL(&mux);
        esp_err_t status = sensor.dht_signal_bits(data);
        portEXIT_CRITICAL(&mux);
        return status;
    }

    void AppTasks::task_init(AppSensor &app_sensor)
    {
        sensor = &app_sensor;

        rtos.systemEventGroup = xEventGroupCreate();
        if(rtos.systemEventGroup == NULL) {
            ESP_LOGE(RTOS_TAG, "Failed to create system event group!");
        } else {
            xEventGroupSetBits(rtos.systemEventGroup, EVENT_ACTIVE); // Initial System State
        }

        rtos.serialMutex = xSemaphoreCreateMutex();
        if(rtos.serialMutex == NULL) {
            ESP_LOGE(RTOS_TAG, "Failed to create serial mutex!");
        }

        if((rtos.sensorQueue = xQueueCreate(5, sizeof(AppSensor::SensorData))) == NULL) ESP_LOGE(RTOS_TAG, "Failed to create sensorQueue!");
        if((rtos.inputQueue = xQueueCreate(5, sizeof(uint8_t))) == NULL) ESP_LOGE(RTOS_TAG, "Failed to create InputTask Queue!");
        if((rtos.alarmQueue = xQueueCreate(5, sizeof(AppSensor::SensorData))) == NULL) ESP_LOGE(RTOS_TAG, "Failed to create alarmQueue!");

        rtos.displayQueueSet = xQueueCreateSet(5 + 5);
        if(rtos.displayQueueSet != NULL) {
            xQueueAddToSet(rtos.sensorQueue, rtos.displayQueueSet);
            xQueueAddToSet(rtos.inputQueue, rtos.displayQueueSet);
        } else {
            ESP_LOGE(RTOS_TAG, "Failed to create displayQueueSet!");
        }

        xTaskCreate(sensorTask, "DHT22 & LDR", 3072, this, 2, NULL);
        xTaskCreate(displayTask, "SSD1306 OLED Display", 4096, this, 1, NULL);
        xTaskCreate(inputTask, "Rotary Encoder", 2048, this, 3, NULL);
        xTaskCreate(alarmTask, "Buzzer", 2048, this, 2, NULL);
        xTaskCreate(motionTask, "PIR", 2048, this, 3, NULL);
        xTaskCreate(stateTask, "Centralized System State", 2048, this, 3, NULL);
    }

    // --- Queue Interaction Functions ---
    void AppTasks::sensor_data_queue(esp_err_t dht_status, float temp, float humid, esp_err_t ldr_status, int lightLevel) {
        AppSensor::SensorData data;
    
        // Apply fallback values if sensors failed directly during assignment
        data.dht22_temp = (dht_status == ESP_OK) ? temp : 0.0f;
        data.dht22_humid = (dht_status == ESP_OK) ? humid : 0.0f;
        data.lightLevel = (ldr_status == ESP_OK) ? lightLevel : 0;
    
        // Automatically grab the latest motion state from the event group
        data.motionDetected = (xEventGroupGetBits(rtos.systemEventGroup) & EVENT_MOTION) ? true : false;

        // Dispatch to both queues
        xQueueSend(rtos.sensorQueue, &data, portMAX_DELAY);
        xQueueSend(rtos.alarmQueue, &data, portMAX_DELAY);
    }

    void AppTasks::sensorTask(void *pvParameters)
    {
        AppTasks *self = static_cast<AppTasks *>(pvParameters);
        TickType_t xLastWakeTime = xTaskGetTickCount();

        float temperature = 0.0f;
        float humidity    = 0.0f;
        int raw_value     = 0;
        int percentage    = 0;

        while (true)
        {
            temperature = 0.0f;
            humidity    = 0.0f;
            raw_value   = 0;
            percentage  = 0;
        
            esp_err_t DHT22 = self->sensor->dht_begin(&temperature, &humidity);
            esp_err_t LDR   = self->sensor->ldr_evaluate_percentage(&percentage, &raw_value);

            if (LDR == ESP_OK || DHT22 == ESP_OK)
            {
                if (xSemaphoreTake(rtos.serialMutex, portMAX_DELAY) == pdPASS)
                {
                    ESP_LOGI(SERIALMONITOR_TAG,
                        "Temp: %.1f C, Humidity: %.1f%% "
                        "LDR Percentage: %d%% (Raw: %d)",
                        temperature, humidity, percentage, raw_value
                    );

                    xSemaphoreGive(rtos.serialMutex);
                }
            }
        
            sensor_data_queue(DHT22, temperature, humidity, LDR, percentage);

            vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(2000));
        }
    }

    void AppTasks::displayTask(void *pvParameters)
    {
        AppTasks *self = static_cast<AppTasks *>(pvParameters);
        AppSensor::SensorData receivedDataforDisplayTask = {0.0f, 0.0f, 0, false};
        uint8_t currentMode = 0;

        while (true)
        {
            QueueSetMemberHandle_t activeMember = xQueueSelectFromSet(rtos.displayQueueSet, portMAX_DELAY);

            if(activeMember == rtos.sensorQueue) xQueueReceive(rtos.sensorQueue, &receivedDataforDisplayTask, 0);
            if(activeMember == rtos.inputQueue) xQueueReceive(rtos.inputQueue, &currentMode, 0);

            bool isActive = (xEventGroupGetBits(rtos.systemEventGroup) & EVENT_ACTIVE) != 0;

            // Hand off everything to the hardware module function
            self->sensor->ssd1306_screen_update(&receivedDataforDisplayTask, currentMode, isActive);
        }
    }

    void AppTasks::inputTask(void *pvParameters)
    {
        AppTasks *self = static_cast<AppTasks *>(pvParameters);
        TickType_t xLastWakeTime = xTaskGetTickCount();
        self->sensor->encoder_setup();
        uint8_t prev_current_encode_mode = 0;

        while (true)
        {
            uint8_t currentEncodeMode = (uint8_t)self->sensor->encoder_state();
            encoder_data(&currentEncodeMode, &prev_current_encode_mode);

            vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(10));
        }
    }

    void AppTasks::alarmTask(void *pvParameters)
    {
        AppTasks *self = static_cast<AppTasks *>(pvParameters);
        AppSensor::SensorData sensor_data = {};

        while (true)
        {
            if (xQueueReceive(rtos.alarmQueue, &sensor_data, portMAX_DELAY) == pdPASS)
            {
                AppSensor::AlarmState currentResult = self->sensor->evaluate_temperature(sensor_data.dht22_temp);
                self->sensor->buzzer_update(currentResult);
            }
        }
    }

    void AppTasks::motionTask(void *pvParameters)
    {
        AppTasks *self = static_cast<AppTasks *>(pvParameters);
        bool old_status = false;

        while(true) {
            self->pir_evaluate_motion(&old_status);

            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }

    void AppTasks::stateTask(void *pvParameters)
    {
        (void)pvParameters;
        TickType_t xLastWaketime = xTaskGetTickCount();
        const uint32_t TIMEOUT_MS = 15000;

        while(true) {
            EventBits_t bits = xEventGroupGetBits(rtos.systemEventGroup);
            bool isActive = (bits & EVENT_ACTIVE) != 0;
            bool isMotion = (bits & EVENT_MOTION) != 0;

            if (isMotion) {
                xLastWaketime = xTaskGetTickCount();
            }

            uint32_t elapsedMs = pdTICKS_TO_MS(xTaskGetTickCount() - xLastWaketime);

            // Call the pure logic function (100% unit-testable)
            bool nextActiveState = evaluate_system_state(isActive, isMotion, elapsedMs, TIMEOUT_MS);

            // Handle transitions based on the pure logic's decision
            if (isActive && !nextActiveState) {
                xEventGroupClearBits(rtos.systemEventGroup, EVENT_ACTIVE);
                if (xSemaphoreTake(rtos.serialMutex, portMAX_DELAY)) {
                    ESP_LOGI(SERIALMONITOR_TAG, "Inactivity timeout (15s) reached! State changed: ACTIVE -> INACTIVE");
                    xSemaphoreGive(rtos.serialMutex);
                }
            } else if (!isActive && nextActiveState) {
                xEventGroupSetBits(rtos.systemEventGroup, EVENT_ACTIVE);
                if (xSemaphoreTake(rtos.serialMutex, portMAX_DELAY)) {
                    ESP_LOGI(SERIALMONITOR_TAG, "Motion Detected! State changed: INACTIVE -> ACTIVE");
                    xSemaphoreGive(rtos.serialMutex);
                }
            }

            vTaskDelay(pdMS_TO_TICKS(100)); // Evaluate state every 100ms
        }
    }

    void AppTasks::encoder_data(uint8_t *current_encode_mode, uint8_t *prev_current_encode_mode)
    {
        if(*current_encode_mode != *prev_current_encode_mode) {
            xQueueSend(rtos.inputQueue, current_encode_mode, 0);
            if(xSemaphoreTake(rtos.serialMutex, portMAX_DELAY)) {
                ESP_LOGI(ROTARY_TAG, "Input Produced Mode: %d", *current_encode_mode);
                xSemaphoreGive(rtos.serialMutex);
            }
            *prev_current_encode_mode = *current_encode_mode;
        }
    }

    void AppTasks::pir_evaluate_motion(bool *old_status)
    {
        bool status = sensor->pir_read();

        if (status)
        {
            xEventGroupSetBits(rtos.systemEventGroup, EVENT_MOTION);

            if (*old_status == false)
            {
                if (xSemaphoreTake(rtos.serialMutex, portMAX_DELAY))
                {
                    ESP_LOGI(PIR_TAG, "Motion Sensor Triggered!");
                    xSemaphoreGive(rtos.serialMutex);
                }
            }
        }
        else
        {
            xEventGroupClearBits(rtos.systemEventGroup, EVENT_MOTION);
        }

        *old_status = status;
    }

    bool AppTasks::evaluate_system_state(bool is_active, bool motion_detected, uint32_t elapsed_ms, uint32_t timeout_ms)
    {
        if(is_active) {
            if(elapsed_ms > timeout_ms) {
                return false;
            }
            return true;
        } else {
            if(motion_detected) {
                return true;
            }
            return false;
        }
    }
}
