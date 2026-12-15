#ifndef RTOS_OBJECTS_H
#define RTOS_OBJECTS_H

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/event_groups.h>
#include <freertos/semphr.h>

#include <esp_err.h> // Required for esp_err_t

// --- System Data Structures ---
typedef struct {
    float dht22_temp;
    float dht22_humid;
    int lightLevel;
    bool motionDetected;
} SensorData;

// --- Event Group Bits ---
#define EVENT_ACTIVE BIT0
#define EVENT_MOTION BIT1
#define EVENT_ALARM  BIT2

// --- Extern Global Handles ---
extern QueueHandle_t sensorQueue;
extern QueueHandle_t inputQueue;
extern QueueHandle_t alarmQueue;
extern QueueSetHandle_t displayQueueSet;
extern SemaphoreHandle_t serialMutex;
extern EventGroupHandle_t systemEventGroup;

void rtos_objects_init(void);

// --- Task Function Declarations (Definitions in main.cpp) ---
void SensorTask(void *pvParameters);
void DisplayTask(void *pvParameters);
void InputTask(void *pvParameters);
void AlarmTask(void *pvParameters);
void MotionTask(void *pvParameters);
void StateTask(void *pvParameters);

// --- Queue Interaction Functions ---
void rtos_send_sensor_data(esp_err_t dht_status, float temp, float humid, esp_err_t ldr_status, int lightLevel);

#endif // RTOS_OBJECTS_H