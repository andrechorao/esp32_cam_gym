#include "led.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "LED";

esp_err_t led_init(int gpio_num)
{
    ESP_LOGI(TAG, "Initializing LED on GPIO %d", gpio_num);
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT_OUTPUT, // Need input to read current state for toggling
        .pin_bit_mask = (1ULL << gpio_num),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE
    };
    esp_err_t err = gpio_config(&io_conf);
    if (err == ESP_OK) {
        // Default to OFF (HIGH for ESP32-CAM red LED)
        gpio_set_level(gpio_num, 1);
    }
    return err;
}

esp_err_t led_set_state(int gpio_num, bool state)
{
    // ESP32-CAM built-in red LED on GPIO 33 is active LOW
    // so state == true -> LOW (0), state == false -> HIGH (1)
    return gpio_set_level(gpio_num, state ? 0 : 1);
}

esp_err_t led_toggle(int gpio_num)
{
    int current_level = gpio_get_level(gpio_num);
    return gpio_set_level(gpio_num, !current_level);
}
