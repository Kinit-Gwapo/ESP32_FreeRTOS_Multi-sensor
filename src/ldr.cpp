#include <esp_adc/adc_oneshot.h>

#include "ldr.hpp"

adc_oneshot_unit_handle_t ldr_handle = NULL;

esp_err_t ldrmodule_adc_setup(void) {
    adc_oneshot_unit_init_cfg_t init_cfg = {
        .unit_id = ADC_UNIT_2,
        .clk_src = ADC_RTC_CLK_SRC_DEFAULT,
        .ulp_mode = ADC_ULP_MODE_DISABLE
    };

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12
    };

    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_cfg, &ldr_handle));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(ldr_handle, ADC_CHANNEL_0, &chan_cfg));

    return ESP_OK;
}

esp_err_t ldrmodule_read_percentage(int *percentage, int *raw_value_out) {
    int raw_value = 0;
    esp_err_t err = adc_oneshot_read(ldr_handle, ADC_CHANNEL_0, &raw_value);
    
    if(err == ESP_OK) {
        // Range
        const int raw_dark = 4063;
        const int raw_bright = 32;

        // out-of-range Fix
        if(raw_value > raw_dark) raw_value = raw_dark;
        if(raw_value < raw_bright) raw_value = raw_bright;

        // Conversion & Inversion
        *percentage = ((raw_dark - raw_value) * 100) / (raw_dark - raw_bright);
        
        // Pass out the raw value for logging purposes if requested
        if(raw_value_out != NULL) {
            *raw_value_out = raw_value;
        }
    }
    return err;
}