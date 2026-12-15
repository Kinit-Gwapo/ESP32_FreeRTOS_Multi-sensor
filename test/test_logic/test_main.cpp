#include <stdint.h>
#include <unity.h>
#include "AppSensor.hpp"
#include "AppTasks.hpp"

using app::AppSensor;
using app::AppTasks;
using Alarm = AppSensor::AlarmState;

void setUp() {}
void tearDown() {}

void active_before_timeout()
{
    TEST_ASSERT_TRUE(AppTasks::evaluate_system_state(true, false, 14999, 15000));
}

void active_at_timeout()
{
    TEST_ASSERT_TRUE(AppTasks::evaluate_system_state(true, false, 15000, 15000));
}

void active_after_timeout()
{
    TEST_ASSERT_FALSE(AppTasks::evaluate_system_state(true, false, 15001, 15000));
}

void active_with_motion()
{
    TEST_ASSERT_TRUE(AppTasks::evaluate_system_state(true, true, 0, 15000));
}

void inactive_without_motion()
{
    TEST_ASSERT_FALSE(AppTasks::evaluate_system_state(false, false, 20000, 15000));
}

void inactive_with_motion()
{
    TEST_ASSERT_TRUE(AppTasks::evaluate_system_state(false, true, 20000, 15000));
}

void temperature_below_low()
{
    AppSensor s; TEST_ASSERT_EQUAL_INT((int)Alarm::LOW_TEMPERATURE, (int)s.evaluate_temperature(17.9f));
}

void temperature_at_low()
{
    AppSensor s; TEST_ASSERT_EQUAL_INT((int)Alarm::LOW_TEMPERATURE, (int)s.evaluate_temperature(18.0f));
}

void temperature_above_low()
{
    AppSensor s; TEST_ASSERT_EQUAL_INT((int)Alarm::NORMAL, (int)s.evaluate_temperature(18.1f));
}

void temperature_below_high()
{
    AppSensor s; TEST_ASSERT_EQUAL_INT((int)Alarm::NORMAL, (int)s.evaluate_temperature(29.9f));
}

void temperature_at_high()
{
    AppSensor s; TEST_ASSERT_EQUAL_INT((int)Alarm::HIGH_TEMPERATURE, (int)s.evaluate_temperature(30.0f));
}

void temperature_above_high()
{
    AppSensor s; TEST_ASSERT_EQUAL_INT((int)Alarm::HIGH_TEMPERATURE, (int)s.evaluate_temperature(30.1f));
}

void temperature_recovers()
{
    AppSensor s; s.evaluate_temperature(35.0f); TEST_ASSERT_EQUAL_INT((int)Alarm::NORMAL, (int)s.evaluate_temperature(24.0f));
}

extern "C" void app_main() {
    UNITY_BEGIN();

    RUN_TEST(active_before_timeout);
    RUN_TEST(active_at_timeout);
    RUN_TEST(active_after_timeout);
    RUN_TEST(active_with_motion);
    RUN_TEST(inactive_without_motion);
    RUN_TEST(inactive_with_motion);
    RUN_TEST(temperature_below_low);
    RUN_TEST(temperature_at_low);
    RUN_TEST(temperature_above_low);
    RUN_TEST(temperature_below_high);
    RUN_TEST(temperature_at_high);
    RUN_TEST(temperature_above_high);
    RUN_TEST(temperature_recovers);

    UNITY_END();
}
