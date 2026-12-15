#include "driver/gpio.h"
#include "driver/ledc.h"

#include "buzzer.hpp"

static AlarmState currentTemperatureMode;

void buzzer_setup()
{
    ledc_timer_config_t tim_cfg =
    {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 2000,
        .clk_cfg = LEDC_AUTO_CLK
    };

    ledc_channel_config_t chan_cfg =
    {
        .gpio_num = 1ULL << GPIO_NUM_17,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 127,
        .hpoint = 0,
    };

    ESP_ERROR_CHECK(ledc_timer_config(&tim_cfg));
    ESP_ERROR_CHECK(ledc_channel_config(&chan_cfg));
}

AlarmState evaluateTemperature(float temperature)
{
    if(temperature <= 18.0f) {
        return currentTemperatureMode = AlarmState::LOW_TEMPERATURE;
    } else if(temperature >= 30.0f) {
        return currentTemperatureMode = AlarmState::HIGH_TEMPERATURE;
    }
    return currentTemperatureMode = AlarmState::NORMAL;
}

void buzzer_Update(AlarmState currentResult)
{
    switch(currentResult) {
        case AlarmState::NORMAL:
            ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
            ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
            break;
        case AlarmState::LOW_TEMPERATURE:
        case AlarmState::HIGH_TEMPERATURE:
            ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 127);
            ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
            break;
    }
}