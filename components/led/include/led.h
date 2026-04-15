#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the LED GPIO.
 *
 * @param gpio_num The GPIO number where the LED is connected (e.g., 33 for ESP32-CAM red LED).
 * @return esp_err_t ESP_OK on success, otherwise an error code.
 */
esp_err_t led_init(int gpio_num);

/**
 * @brief Set the LED state.
 *
 * @param gpio_num The GPIO number of the LED.
 * @param state true to turn the LED on, false to turn it off.
 *              Note: For the ESP32-CAM built-in red LED (GPIO 33), logic is inverted (LOW = ON).
 *              This function handles the inversion internally so `true` means ON.
 * @return esp_err_t ESP_OK on success, otherwise an error code.
 */
esp_err_t led_set_state(int gpio_num, bool state);

/**
 * @brief Toggle the LED state.
 *
 * @param gpio_num The GPIO number of the LED.
 * @return esp_err_t ESP_OK on success, otherwise an error code.
 */
esp_err_t led_toggle(int gpio_num);

#ifdef __cplusplus
}
#endif
