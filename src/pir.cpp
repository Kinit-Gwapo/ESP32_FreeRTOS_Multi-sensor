#include <esp_log.h>

#include "driver/gpio.h"

#include "pir.hpp"
#include "rtos_objects.h"

static const char *PIR_TAG = "PIR";

void pir_setup()
{
    gpio_config_t cfg =
    {
        .pin_bit_mask = 1ULL << GPIO_NUM_16,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&cfg));
}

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