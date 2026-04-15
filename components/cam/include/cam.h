#pragma once

#include "esp_camera.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the ESP32-CAM AI-Thinker camera sensor (OV2640).
 *
 * Wraps esp_camera_init() with the AI-Thinker GPIO pin map pre-configured.
 * Applies the following stability fixes:
 *   - XCLK set to 10 MHz (vs 20 MHz) to prevent NO-SOI on AI-Thinker boards.
 *   - FRAMESIZE_VGA for reliable MJPEG streaming on original ESP32.
 *   - CAMERA_GRAB_LATEST to prevent queue stalls and frame timeouts.
 *   - PWDN power-cycle before init to ensure a clean sensor reset.
 *
 * NOTE: Public API uses "camera_" prefix to avoid symbol collision with the
 * internal cam_init() in the espressif/esp32-camera driver (cam_hal.c).
 *
 * @return esp_err_t ESP_OK on success, otherwise an error code.
 */
esp_err_t camera_init(void);

/**
 * @brief Capture a JPEG frame from the camera.
 *
 * @return camera_fb_t* Pointer to the frame buffer, or NULL on failure.
 *                      Must be released with camera_return_frame() after use.
 */
camera_fb_t* camera_capture_frame(void);

/**
 * @brief Return a captured frame buffer to the camera driver.
 *
 * @param fb Pointer to the frame buffer previously obtained from camera_capture_frame().
 */
void camera_return_frame(camera_fb_t *fb);

#ifdef __cplusplus
}
#endif
