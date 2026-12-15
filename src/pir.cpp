#include <esp_log.h>

#include "driver/gpio.h"

#include "pir.hpp"
#include "rtos_objects.h"

static const char *PIR_TAG = "PIR";

void pir_evaluate_motion(bool *old_status)
{
    bool status = gpio_get_level(GPIO_NUM_16);

    if (status)
    {
        xEventGroupSetBits(systemEventGroup, EVENT_MOTION);

        if (*old_status == false)
        {
            if (xSemaphoreTake(serialMutex, portMAX_DELAY))
            {
                ESP_LOGI(PIR_TAG, "Motion Sensor Triggered!");
                xSemaphoreGive(serialMutex);
            }
        }
    }
    else
    {
        xEventGroupClearBits(systemEventGroup, EVENT_MOTION);
    }

    *old_status = status;
}