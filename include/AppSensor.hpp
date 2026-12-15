#pragma once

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
    };
}
