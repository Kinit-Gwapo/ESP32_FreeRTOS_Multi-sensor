#include "esp_rom_sys.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/i2c_master.h"

#include "ssd1306.h"

#include "AppSensor.hpp"
#include "AppTasks.hpp"

namespace app
{
    void AppSensor::buzzer_setup(void)
    {
        ledc_timer_config_t tim_cfg = {};
        tim_cfg.speed_mode = LEDC_LOW_SPEED_MODE;
        tim_cfg.duty_resolution = LEDC_TIMER_8_BIT;
        tim_cfg.timer_num = LEDC_TIMER_0;
        tim_cfg.freq_hz = 2000;
        tim_cfg.clk_cfg = LEDC_AUTO_CLK;

        ledc_channel_config_t chan_cfg = {};
        chan_cfg.gpio_num = BUZZER_PIN;
        chan_cfg.speed_mode = LEDC_LOW_SPEED_MODE;
        chan_cfg.channel = LEDC_CHANNEL_0;
        chan_cfg.timer_sel = LEDC_TIMER_0;
        chan_cfg.duty = 127;
        chan_cfg.hpoint = 0;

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

    void AppSensor::encoder_setup(void) {
        gpio_config_t clk_cfg =
        {
            .pin_bit_mask = 1ULL << CLK_PIN,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_POSEDGE
        };

        gpio_config_t dt_cfg =
        {
            .pin_bit_mask = 1ULL << DT_PIN,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE
        };

        ESP_ERROR_CHECK(gpio_config(&clk_cfg));
        ESP_ERROR_CHECK(gpio_config(&dt_cfg));

        gpio_install_isr_service(0);
        gpio_isr_handler_add(static_cast<gpio_num_t>(CLK_PIN), isr, this);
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
        if (is_system_active)
        {
            char temp_text[16];
            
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

    esp_err_t IRAM_ATTR AppSensor::dht_signal_bits(uint8_t *data)
    {
        for (int i = 0; i < 40; i++)
        {
            timeout = 0;

            while (gpio_get_level(static_cast<gpio_num_t>(DHT_PIN)) == 0)
            {
                esp_rom_delay_us(1);

                if (++timeout > 50)
                {
                    return ESP_ERR_FLASH_BASE;
                }
            }

            uint8_t high_duration = 0;

            while (gpio_get_level(static_cast<gpio_num_t>(DHT_PIN)) != 0)
            {
                esp_rom_delay_us(1);

                if (++high_duration > 70)
                {
                    return ESP_ERR_INVALID_STATE;
                }
            }

            if (high_duration > 28)
            {
                data[i / 8] |= (1 << (7 - (i % 8)));
            }
        }

        return ESP_OK;
    }

    esp_err_t IRAM_ATTR AppSensor::dht_signal_dht(float *temp, float *humid) {
        uint8_t data[5] = {0};
        esp_err_t status = AppTasks::dht_receive_critical(*this, data);
        if (status != ESP_OK) {
            return status;
        }

        // Checksum for data
        if((uint8_t)(data[0] + data[1] + data[2] + data[3]) != data[4]) {
            return ESP_ERR_NO_MEM;
        }

        // Combines integer and decimal point data into a 16 bit integer
        int16_t raw_humidity = (data[0] << 8) | data[1];
        int16_t raw_temperature = (data[2] << 8) | data[3];

        // Negative Temperature Handling
        if (raw_temperature & 0x8000) {
            raw_temperature &= 0x7FFF;
            *temp = ((float)raw_temperature / 10.0) * -1.0;
        } else {
            *temp = (float)raw_temperature / 10.0;
        }

        // Humidity
        *humid = (float)raw_humidity / 10.0;
        return ESP_OK;
    }

    esp_err_t AppSensor::dht_begin(float *temp, float *humid) {
        gpio_set_level(static_cast<gpio_num_t>(DHT_PIN), 1);
        gpio_set_level(static_cast<gpio_num_t>(DHT_PIN), 0);
        AppTasks::dht_start_delay();
        gpio_set_level(static_cast<gpio_num_t>(DHT_PIN), 1);
        esp_rom_delay_us(40);

        timeout = 0;
        while(gpio_get_level(static_cast<gpio_num_t>(DHT_PIN)) != 0) {
            esp_rom_delay_us(1);
            if(++timeout > 50) {
                return ESP_ERR_TIMEOUT;
            }
        }

        timeout = 0;
        while(gpio_get_level(static_cast<gpio_num_t>(DHT_PIN)) == 0) {
            esp_rom_delay_us(1);
            if(++timeout > 80) {
                return ESP_ERR_TIMEOUT;
            }
        }

        timeout = 0;
        while(gpio_get_level(static_cast<gpio_num_t>(DHT_PIN)) != 0) {
            esp_rom_delay_us(1);
            if(++timeout > 80) {
                return ESP_ERR_TIMEOUT;
            }
        }

        return dht_signal_dht(temp, humid);
    }

    bool AppSensor::pir_read(void)
    {
        return gpio_get_level(static_cast<gpio_num_t>(PIR_PIN));
    }

    // ISR Handler for Led & Buzzer Controller
    void IRAM_ATTR AppSensor::isr(void *arg) {
        AppSensor *self = static_cast<AppSensor *>(arg);
        // Only CLK triggers this. We just check what DT is doing right now.
        int dt_level = !gpio_get_level(static_cast<gpio_num_t>(DT_PIN));
    
        if (dt_level == 1) {
            self->encoder_course = 1;   // Clockwise
        } else {
            self->encoder_course = -1;  // Counter-clockwise
        }
        self->encoder_new = true;
    }

    void AppSensor::encoder_clockwise(void) {
        switch (current_display_mode) {
            case DisplayMode::TEMPERATURE: current_display_mode = DisplayMode::HUMIDITY; break;
            case DisplayMode::HUMIDITY:    current_display_mode = DisplayMode::LIGHT; break;
            case DisplayMode::LIGHT:       current_display_mode = DisplayMode::MOTION; break;
            case DisplayMode::MOTION:      current_display_mode = DisplayMode::TEMPERATURE; break;
        }
    }

    void AppSensor::encoder_counterclockwise(void) {
        switch (current_display_mode) {
            case DisplayMode::TEMPERATURE: current_display_mode = DisplayMode::MOTION; break;
            case DisplayMode::MOTION:      current_display_mode = DisplayMode::LIGHT; break;
            case DisplayMode::LIGHT:       current_display_mode = DisplayMode::HUMIDITY; break;
            case DisplayMode::HUMIDITY:    current_display_mode = DisplayMode::TEMPERATURE; break;
        }
    }

    AppSensor::DisplayMode AppSensor::encoder_state(void) {
        if(encoder_new) {
            if(encoder_course > 0) {
                encoder_clockwise();
            } else if(encoder_course < 0) {
                encoder_counterclockwise();
            }
            encoder_new = false;
            encoder_course = 0;
        }

        return current_display_mode;
    }

    void AppSensor::sensor_init(void)
    {
        buzzer_setup();
        dht_setup();
        encoder_setup();
        ldr_adc_setup();
        ssd1306_setup();
        pir_setup();
    }
}
