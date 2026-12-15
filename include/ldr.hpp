#ifndef LDR_H
#define LDR_H

// Encapsulated read function (Moved from main.cpp SensorTask)
esp_err_t ldr_read_percentage(int *percentage, int *raw_value_out);

#endif