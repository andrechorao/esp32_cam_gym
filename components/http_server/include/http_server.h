#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Start the HTTP server to stream MJPEG from the camera.
 *
 * This function initializes the ESP HTTP Server and registers the URI
 * handlers (e.g., `/stream` for MJPEG). It uses the `cam` component
 * internally to capture frames.
 *
 * @return esp_err_t ESP_OK on success, otherwise an error code.
 */
esp_err_t start_camera_server(void);

#ifdef __cplusplus
}
#endif
