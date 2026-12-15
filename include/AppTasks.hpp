#pragma once

#include "esp_err.h"

namespace app
{
    class AppSensor;

    class AppTasks
    {
    public:
        void task_init(AppSensor &app_sensor);
        static bool evaluate_system_state(bool is_active, bool motion_detected, uint32_t elapsed_ms, uint32_t timeout_ms);

    private:
        friend class AppSensor;

        struct rtos_objects;
        static rtos_objects rtos;
        AppSensor *sensor = nullptr;

        static void sensorTask(void *pvParameters);
        static void displayTask(void *pvParameters);
        static void inputTask(void *pvParameters);
        static void alarmTask(void *pvParameters);
        static void motionTask(void *pvParameters);
        static void stateTask(void *pvParameters);

        static void sensor_data_queue(esp_err_t dht_status, float temp, float humid, esp_err_t ldr_status, int light_level);
        static void encoder_data(uint8_t *current_encode_mode, uint8_t *prev_current_encode_mode);
        void pir_evaluate_motion(bool *old_status);

        static void dht_start_delay(void);
        static esp_err_t dht_receive_critical(AppSensor &sensor, uint8_t *data);
    };
}