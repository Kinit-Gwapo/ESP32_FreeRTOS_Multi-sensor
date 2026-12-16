#ifndef PIO_UNIT_TESTING
#include "esp_log.h"
#include "AppSensor.hpp"
#include "AppTasks.hpp"

namespace
{
    app::AppSensor app_sensor;
    app::AppTasks  app_tasks;
}

extern "C" void app_main()
{
    ESP_LOGI("MAIN APP", "\nBCA152 FreeRTOS Multi-sensor\nSystem Starting...");

    app_sensor.sensor_init();
    app_tasks.task_init(app_sensor);
}
#endif