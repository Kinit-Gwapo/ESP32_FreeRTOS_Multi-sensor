#pragma once

#include "esp_err.h"

namespace app
{
    class AppTasks;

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
        esp_err_t dht_begin(float *temp, float *humid);
        esp_err_t ldr_evaluate_percentage(int *percentage, int *raw_value_out);
        bool pir_read(void);
        DisplayMode encoder_state(void);
        AlarmState evaluate_temperature(float temp);
        void buzzer_update(AlarmState new_result);
        void ssd1306_screen_update(SensorData *data, uint8_t current_mode, bool is_system_active);

    private:
        friend class AppTasks;

        static constexpr uint8_t BUZZER_PIN = 17;
        static constexpr uint8_t DHT_PIN    = 23;
        static constexpr uint8_t PIR_PIN    = 16;
        static constexpr uint8_t CLK_PIN    = 18;
        static constexpr uint8_t DT_PIN     = 19;

        void *ldr_handle = nullptr;

        void *ssd1306_bus_handle     = nullptr;
        void *ssd1306_display_handle = nullptr;

        AlarmState current_temperature_mode = {};
        DisplayMode current_display_mode    = DisplayMode::TEMPERATURE;
        volatile bool encoder_new           = false;
        volatile int encoder_course         = 0;
        uint8_t timeout = 0;

        void buzzer_setup(void);
        void dht_setup(void);
        void encoder_setup(void);
        void ldr_adc_setup(void);
        void ssd1306_setup(void);
        void pir_setup(void);

        esp_err_t dht_signal_dht(float *temp, float *humid);
        esp_err_t dht_signal_bits(uint8_t *data);

        static void isr(void *arg);
        void encoder_clockwise(void);
        void encoder_counterclockwise(void);
    };
}
