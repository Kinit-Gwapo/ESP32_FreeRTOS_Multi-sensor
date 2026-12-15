#pragma once

enum class AlarmState {
    NORMAL,
    LOW_TEMPERATURE,
    HIGH_TEMPERATURE
};

void buzzer_setup();

AlarmState evaluateTemperature(float temperature);

void buzzer_Update(AlarmState currentResult);