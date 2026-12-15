#pragma once

#include "esp_err.h"

namespace app
{
    class AppSensor
    {
    public:
        enum class AlarmState
        {
            NORMAL,
            LOW_TEMPERATURE,
            HIGH_TEMPERATURE
        };

        typedef struct
        {
            float dht22_temp;
            float dht22_humid;
            int lightLevel;
            bool motionDetected;
        } SensorData;

        enum class DisplayMode
        {
            TEMPERATURE,
            HUMIDITY,
            LIGHT,
            MOTION
        };

        void sensor_init(void);

    private:
        static constexpr uint8_t BUZZER_PIN = 17;
        static constexpr uint8_t DHT_PIN = 23;
        static constexpr uint8_t PIR_PIN = 16;

        void *ldr_handle = nullptr;

        void *ssd1306_bus_handle = nullptr;
        void *ssd1306_display_handle = nullptr;

        AlarmState current_temperature_mode = {};

        void buzzer_setup(void);
        void dht_setup(void);
        void ldr_adc_setup(void);
        void ssd1306_setup(void);
        void pir_setup(void);

        AlarmState evaluate_temperature(float temp);
        void buzzer_update(AlarmState new_result);

        esp_err_t ldr_evaluate_percentage(int *percentage, int *raw_value_out);

        void ssd1306_screen_update(SensorData *data, uint8_t current_mode, bool is_system_active);
    };
}
