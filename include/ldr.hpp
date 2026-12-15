#ifndef LDR_H
#define LDR_H

/*
    This Wokwi LDR Module uses a fixed 10kΩ resistor.

    Circuit Setup:

             GPIO
              |
    LDR -> Midpoint -> Fixed-Resistor -> LDR-Gnd

    Lux-Raw Range:
    0.1lux = 32 raw value
    100klux = 4063 raw value

    The raw value is inverted because the GPIO reads a barely-dimmed LDR as 4063, which should actually be 32 for human intuition.
*/


// Function Declarations
esp_err_t ldrmodule_adc_setup(void);

// Encapsulated read function (Moved from main.cpp SensorTask)
esp_err_t ldrmodule_read_percentage(int *percentage, int *raw_value_out);

#endif