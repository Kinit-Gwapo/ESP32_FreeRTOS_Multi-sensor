#include "esp_adc/adc_oneshot.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/i2c_master.h"

#include "ssd1306/ssd1306.h"

#include "AppSensor.hpp"

namespace app
{
    void AppSensor::buzzer_setup(void)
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
            .gpio_num = (1ULL << BUZZER_PIN),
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

    void AppSensor::dht_setup(void)
    {
        gpio_config_t cfg =
        {
            .pin_bit_mask = (1ULL << DHT_PIN),
            .mode = GPIO_MODE_INPUT_OUTPUT_OD,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE
        };

        ESP_ERROR_CHECK(gpio_config(&cfg));
    }

    void AppSensor::ldr_adc_setup(void)
    {
        adc_oneshot_unit_init_cfg_t init_cfg = {
            .unit_id = ADC_UNIT_2,
            .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
            .ulp_mode = ADC_ULP_MODE_DISABLE
        };

        adc_oneshot_chan_cfg_t chan_cfg = {
            .atten = ADC_ATTEN_DB_12,
            .bitwidth = ADC_BITWIDTH_12
        };

        ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_cfg, reinterpret_cast<adc_oneshot_unit_handle_t *>(&ldr_handle)));
        ESP_ERROR_CHECK(adc_oneshot_config_channel(static_cast<adc_oneshot_unit_handle_t>(ldr_handle), ADC_CHANNEL_0, &chan_cfg));
    }

    void AppSensor::ssd1306_setup(void)
    {
        i2c_master_bus_config_t bus_cfg = {};
        bus_cfg.i2c_port = I2C_NUM_0;
        bus_cfg.sda_io_num = GPIO_NUM_21;
        bus_cfg.scl_io_num = GPIO_NUM_22;
        bus_cfg.clk_source = I2C_CLK_SRC_DEFAULT;
        bus_cfg.glitch_ignore_cnt = 7;
        bus_cfg.flags.enable_internal_pullup = true;

        ssd1306_config_t cfg = {};
        cfg.bus = SSD1306_I2C;
        cfg.width = 128;
        cfg.height = 64;
        cfg.iface.i2c.port = I2C_NUM_0;
        cfg.iface.i2c.addr = 0x3C;

        ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, reinterpret_cast<i2c_master_bus_handle_t *>(&ssd1306_bus_handle)));
        ESP_ERROR_CHECK(ssd1306_new_i2c(&cfg, reinterpret_cast<ssd1306_handle_t *>(&ssd1306_display_handle)));
    }

    void AppSensor::pir_setup(void)
    {
        gpio_config_t cfg =
        {
            .pin_bit_mask = 1ULL << PIR_PIN,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE
        };

        ESP_ERROR_CHECK(gpio_config(&cfg));
    }

    AppSensor::AlarmState AppSensor::evaluate_temperature(float temp)
    {
        if(temp <= 18.0f) {
            return current_temperature_mode = AlarmState::LOW_TEMPERATURE;
        } else if(temp >= 30.0f) {
            return current_temperature_mode = AlarmState::HIGH_TEMPERATURE;
        }
        return current_temperature_mode = AlarmState::NORMAL;
    }

    void AppSensor::buzzer_update(AlarmState new_result)
    {
        switch(new_result) {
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

    esp_err_t AppSensor::ldr_evaluate_percentage(int *percentage, int *raw_value_out)
    {
        int raw_value = 0;

        esp_err_t err = adc_oneshot_read(static_cast<adc_oneshot_unit_handle_t>(ldr_handle), ADC_CHANNEL_0, &raw_value);
        
        if(err == ESP_OK) {
            const int raw_dark = 4063;
            const int raw_bright = 32;

            if(raw_value > raw_dark) raw_value = raw_dark;
            if(raw_value < raw_bright) raw_value = raw_bright;

            *percentage = ((raw_dark - raw_value) * 100) / (raw_dark - raw_bright);

            if(raw_value_out != NULL) *raw_value_out = raw_value;
        }

        return err;
    }

    void AppSensor::ssd1306_screen_update(SensorData *data, uint8_t current_mode, bool is_system_active)
    {
        char temp_text[16];

        if (is_system_active)
        {
            ssd1306_clear(static_cast<ssd1306_handle_t>(ssd1306_display_handle));
            ssd1306_draw_text(
                static_cast<ssd1306_handle_t>(ssd1306_display_handle),
                0,
                0,
                "ROOM MONITOR",
                true
            );

            switch((DisplayMode)current_mode) {
                case DisplayMode::TEMPERATURE:
                    ssd1306_draw_text(
                        static_cast<ssd1306_handle_t>(ssd1306_display_handle),
                        0,
                        20,
                        "TEMPERATURE",
                        true
                    );

                    snprintf(
                        temp_text,
                        sizeof(temp_text),
                        "%.1f C", data->dht22_temp
                    );
                    break;

                case DisplayMode::HUMIDITY:
                    ssd1306_draw_text(
                        static_cast<ssd1306_handle_t>(ssd1306_display_handle),
                        0,
                        20,
                        "HUMIDITY",
                        true
                    );

                    snprintf(
                        temp_text,
                        sizeof(temp_text),
                        "%.1f RH",
                        data->dht22_humid
                    );     
                    break;

                case DisplayMode::LIGHT:
                    ssd1306_draw_text(
                        static_cast<ssd1306_handle_t>(ssd1306_display_handle),
                        0,
                        20,
                        "LIGHT",
                        true
                    );

                    snprintf(
                        temp_text,
                        sizeof(temp_text),
                        "%d%%",
                        data->lightLevel
                    );
                    break;

                case DisplayMode::MOTION:
                    ssd1306_draw_text(
                        static_cast<ssd1306_handle_t>(ssd1306_display_handle),
                        0,
                        20,
                        "MOTION",
                        true
                    );

                    snprintf(
                        temp_text,
                        sizeof(temp_text),
                        "%s",
                        data->motionDetected ? "DETECTED" : "CLEAR"
                    );
                    break;
            }

            ssd1306_draw_text(
                static_cast<ssd1306_handle_t>(ssd1306_display_handle),
                0,
                32,
                temp_text,
                true
            );

            ssd1306_display(static_cast<ssd1306_handle_t>(ssd1306_display_handle));
        } else {
            ssd1306_clear(static_cast<ssd1306_handle_t>(ssd1306_display_handle));

            ssd1306_display(static_cast<ssd1306_handle_t>(ssd1306_display_handle));
        }
    }

    void AppSensor::sensor_init(void)
    {
        buzzer_setup();
        dht_setup();
        ldr_adc_setup();
        ssd1306_setup();
        pir_setup();
    }
}