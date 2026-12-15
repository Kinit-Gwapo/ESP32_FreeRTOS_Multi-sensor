#include <myESP_SSD1306_I2C_Setup.h>


static i2c_master_bus_handle_t bus_handle = NULL;
static ssd1306_handle_t display_handle = NULL;

void myI2C_Config(void) {

}

void display_update_screen(SensorData *data, uint8_t currentMode, bool isSystemActive) {
    char temporaryText[16];

    if(isSystemActive) {
        ssd1306_clear(display_handle);
        ssd1306_draw_text(display_handle, 0, 0, "ROOM MONITOR", true);

        switch((DisplayMode)currentMode) {
            case DisplayMode::TEMPERATURE:
                ssd1306_draw_text(display_handle, 0, 20, "TEMPERATURE", true);
                snprintf(temporaryText, sizeof(temporaryText), "%.1f C", data->dht22_temp);
                break;
            case DisplayMode::HUMIDITY:
                ssd1306_draw_text(display_handle, 0, 20, "HUMIDITY", true);
                snprintf(temporaryText, sizeof(temporaryText), "%.1f RH", data->dht22_humid);     
                break;
            case DisplayMode::LIGHT:
                ssd1306_draw_text(display_handle, 0, 20, "LIGHT", true);
                snprintf(temporaryText, sizeof(temporaryText), "%d%%", data->lightLevel);
                break;
            case DisplayMode::MOTION:
                ssd1306_draw_text(display_handle, 0, 20, "MOTION", true);
                snprintf(temporaryText, sizeof(temporaryText), "%s", data->motionDetected ? "DETECTED" : "CLEAR");
                break;
        }
        ssd1306_draw_text(display_handle, 0, 32, temporaryText, true);
        ssd1306_display(display_handle);
    } else {
        ssd1306_clear(display_handle);
        ssd1306_display(display_handle);
    }
}