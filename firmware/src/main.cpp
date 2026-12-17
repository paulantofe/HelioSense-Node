/**
 * @file main.cpp
 * @brief Application entry point for HelioSense Node.
 */

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

/**
 * @brief Initialize board support, application state, and FreeRTOS tasks.
 */
void setup()
{
}

/**
 * @brief Yield while application work is handled by dedicated tasks.
 */
void loop()
{
    vTaskDelay(pdMS_TO_TICKS(1000));
}
