#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <esp_rom_sys.h>

#include "driver/gpio.h"

#include "dht.hpp"

static uint8_t timeout;

// IRAM_ATTR puts function in Internal RAM (Instruction RAM) to avoid cache misses, aiding the critical section
static esp_err_t IRAM_ATTR receive_DHT22_Signal(float *temp, float *humid) {
    uint8_t data[5] = {0};
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED; // Declaration of Spinlock 

    portENTER_CRITICAL(&mux); // Disables core local interrupts
    for(int i = 0; i < 40; i++) { // Iterate 40 times for 40-bits of data
        timeout = 0;
        while(gpio_get_level(DHT_PIN) == 0) {
            esp_rom_delay_us(1);
            if(++timeout > 50) {
                portEXIT_CRITICAL(&mux); // Enables local interrupts
                return ESP_ERR_FLASH_BASE;
            }
        }

        uint8_t high_duration = 0;
        while(gpio_get_level(DHT_PIN) != 0) {
            esp_rom_delay_us(1);
            if(++high_duration > 70) {
                portEXIT_CRITICAL(&mux); // Enables local interrupts
                return ESP_ERR_INVALID_STATE;
            }
        }

        // 3. Threshold using 28µs
        if (high_duration > 28) {
            data[i / 8] |= (1 << (7 - (i % 8)));
        }
    }
    portEXIT_CRITICAL(&mux); // Enables local interrupts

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

esp_err_t dht22_start(float *temp, float *humid) {
    gpio_set_level(DHT_PIN, 1);
    gpio_set_level(DHT_PIN, 0);
    vTaskDelay(pdMS_TO_TICKS(18));
    gpio_set_level(DHT_PIN, 1);
    esp_rom_delay_us(40);

    timeout = 0;
    while(gpio_get_level(DHT_PIN) != 0) {
        esp_rom_delay_us(1);
        if(++timeout > 50) {
            return ESP_ERR_TIMEOUT;
        }
    }

    timeout = 0;
    while(gpio_get_level(DHT_PIN) == 0) {
        esp_rom_delay_us(1);
        if(++timeout > 80) {
            return ESP_ERR_TIMEOUT;
        }
    }

    timeout = 0;
    while(gpio_get_level(DHT_PIN) != 0) {
        esp_rom_delay_us(1);
        if(++timeout > 80) {
            return ESP_ERR_TIMEOUT;
        }
    }

    return receive_DHT22_Signal(temp, humid);
}

void dht_setup() {
    gpio_config_t cfg =
    {
        .pin_bit_mask = 1ULL << DHT_PIN,
        .mode = GPIO_MODE_INPUT_OUTPUT_OD,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&cfg));
}