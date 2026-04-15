#include "cam.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "CAM";

// ─── AI-Thinker ESP32-CAM Pin Map ────────────────────────────────────────────
#define CAM_PIN_PWDN    32
#define CAM_PIN_RESET   -1  // Software reset; no dedicated reset GPIO on AI-Thinker
#define CAM_PIN_XCLK     0
#define CAM_PIN_SIOD    26  // SDA (SCCB)
#define CAM_PIN_SIOC    27  // SCL (SCCB)

// Data bus — verified against official Espressif camera_pins.h (CAMERA_MODEL_AI_THINKER)
// Source: https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/
//         examples/Camera/CameraWebServer/camera_pins.h
#define CAM_PIN_D7      35   // Y9
#define CAM_PIN_D6      34   // Y8
#define CAM_PIN_D5      39   // Y7
#define CAM_PIN_D4      36   // Y6
#define CAM_PIN_D3      21   // Y5  ← was 19 (WRONG)
#define CAM_PIN_D2      19   // Y4  ← was 18 (WRONG)
#define CAM_PIN_D1      18   // Y3  ← was  5 (WRONG)
#define CAM_PIN_D0       5   // Y2  ← was  4 (WRONG)
#define CAM_PIN_VSYNC   25
#define CAM_PIN_HREF    23
#define CAM_PIN_PCLK    22

// ─── XCLK / PCLK relationship ────────────────────────────────────────────────
//
// The ESP32 I2S parallel interface has a hard PCLK upper limit of 8 MHz
// (official Espressif documentation).  The OV2640 generates PCLK from XCLK
// via an internal PLL; at 10 MHz XCLK the resulting PCLK exceeds 8 MHz and
// causes the I2S receiver to lose sync — producing NO-SOI on every frame.
//
// Setting XCLK to 8 MHz keeps PCLK within the ESP32 limit and eliminates
// the NO-SOI / frame-timeout errors reliably across all AI-Thinker boards.
//
// Reference: https://docs.espressif.com/projects/esp-faq/en/latest/
//            application-solution/camera-application.html
//            "For ESP32, the upper limit of PCLK is 8 MHz."

#define CAM_XCLK_FREQ_HZ  8000000   // 8 MHz — safe for all AI-Thinker boards

esp_err_t camera_init(void)
{
    ESP_LOGI(TAG, "Initializing OV2640 camera for AI-Thinker board");

    // ── Step 1: Configure PWDN as OUTPUT and power-cycle the sensor ──────────
    // gpio_set_level() silently fails if the pad is not configured as output.
    // This is a common silent failure mode on some AI-Thinker board revisions.
    gpio_config_t pwdn_cfg = {
        .pin_bit_mask = (1ULL << CAM_PIN_PWDN),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&pwdn_cfg);

    // Assert PWDN (active HIGH on AI-Thinker) to force sensor off, then release
    gpio_set_level(CAM_PIN_PWDN, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(CAM_PIN_PWDN, 0);
    vTaskDelay(pdMS_TO_TICKS(100));  // Give sensor time to stabilise after power-on

    // ── Step 2: esp_camera_init ───────────────────────────────────────────────
    camera_config_t camera_config = {
        .pin_pwdn       = CAM_PIN_PWDN,
        .pin_reset      = CAM_PIN_RESET,
        .pin_xclk       = CAM_PIN_XCLK,
        .pin_sccb_sda   = CAM_PIN_SIOD,
        .pin_sccb_scl   = CAM_PIN_SIOC,

        .pin_d7 = CAM_PIN_D7,
        .pin_d6 = CAM_PIN_D6,
        .pin_d5 = CAM_PIN_D5,
        .pin_d4 = CAM_PIN_D4,
        .pin_d3 = CAM_PIN_D3,
        .pin_d2 = CAM_PIN_D2,
        .pin_d1 = CAM_PIN_D1,
        .pin_d0 = CAM_PIN_D0,

        .pin_vsync = CAM_PIN_VSYNC,
        .pin_href  = CAM_PIN_HREF,
        .pin_pclk  = CAM_PIN_PCLK,

        // 8 MHz XCLK keeps OV2640 PCLK within the ESP32 I2S 8 MHz hard limit
        .xclk_freq_hz = CAM_XCLK_FREQ_HZ,

        .ledc_timer   = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,

        .pixel_format = PIXFORMAT_JPEG,

        // VGA (640×480) is the most reliable resolution for MJPEG streaming
        // on the original ESP32 with PSRAM at 8 MHz XCLK.
        .frame_size   = FRAMESIZE_VGA,

        .jpeg_quality = 12,  // 0-63; lower = higher quality

        // CAMERA_GRAB_LATEST: background driver always refreshes the newest
        // frame into one buffer; fb_count-1 buffers are available to the app.
        // This prevents queue stalls when the HTTP consumer is slower than
        // the camera producer.
        .fb_count  = 2,
        .grab_mode = CAMERA_GRAB_LATEST,

        // Explicitly place frame buffers in PSRAM
        .fb_location = CAMERA_FB_IN_PSRAM,
    };

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: 0x%x", err);
        return err;
    }

    // Optional sensor tweaks — uncomment as needed:
    // sensor_t *s = esp_camera_sensor_get();
    // s->set_vflip(s, 1);
    // s->set_hmirror(s, 1);
    // s->set_brightness(s, 1);
    // s->set_saturation(s, -2);

    ESP_LOGI(TAG, "Camera initialized successfully");
    return ESP_OK;
}

camera_fb_t* camera_capture_frame(void)
{
    // Espressif-recommended pattern to ensure a fresh frame is returned:
    // discard the currently buffered (potentially stale) frame, then fetch
    // the next one which the background driver has already refreshed.
    // Reference: https://docs.espressif.com/projects/esp-faq/en/latest/
    //            application-solution/camera-application.html
    //            "What is the difference between the two capture modes?"
    camera_fb_t *stale = esp_camera_fb_get();
    if (stale) {
        esp_camera_fb_return(stale);
    }

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        ESP_LOGE(TAG, "Camera capture failed");
    }
    return fb;
}

void camera_return_frame(camera_fb_t *fb)
{
    if (fb) {
        esp_camera_fb_return(fb);
    }
}
