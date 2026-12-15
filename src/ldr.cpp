

#include "ldr.hpp"

adc_oneshot_unit_handle_t ldr_handle = NULL;

esp_err_t ldr_read_percentage(int *percentage, int *raw_value_out) {
    int raw_value = 0;

    esp_err_t err = adc_oneshot_read(ldr_handle, ADC_CHANNEL_0, &raw_value);
    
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