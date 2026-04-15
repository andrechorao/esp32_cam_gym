#include "http_server.h"
#include "cam.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "HTTP_SERVER";

#define PART_BOUNDARY  "123456789000000000000987654321"

static const char* _STREAM_CONTENT_TYPE =
    "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY =
    "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART =
    "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static esp_err_t stream_handler(httpd_req_t *req)
{
    camera_fb_t *fb  = NULL;
    esp_err_t    res = ESP_OK;
    char         part_buf[64];

    res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    if (res != ESP_OK) {
        return res;
    }
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    ESP_LOGI(TAG, "Stream client connected");

    while (true) {
        // camera_capture_frame() internally discards the stale buffered frame
        // and fetches the freshest one (Espressif-recommended pattern).
        fb = camera_capture_frame();
        if (!fb) {
            ESP_LOGE(TAG, "Camera capture failed — closing stream");
            res = ESP_FAIL;
            break;
        }

        // Send MIME part header
        size_t hlen = snprintf(part_buf, sizeof(part_buf),
                               _STREAM_PART, fb->len);
        res = httpd_resp_send_chunk(req, part_buf, hlen);

        // Send JPEG payload
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
        }

        // Send multipart boundary
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY,
                                        strlen(_STREAM_BOUNDARY));
        }

        camera_return_frame(fb);
        fb = NULL;

        if (res != ESP_OK) {
            // Client disconnected
            break;
        }

        // Small delay to avoid starving other tasks (Wi-Fi, LED blink, etc.)
        vTaskDelay(pdMS_TO_TICKS(30));
    }

    ESP_LOGI(TAG, "Stream handler ended (res=0x%x)", res);
    return res;
}

esp_err_t start_camera_server(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port      = CONFIG_HTTP_SERVER_PORT;
    config.max_uri_handlers = 8;
    config.stack_size       = 8192;

    httpd_uri_t stream_uri = {
        .uri      = "/stream",
        .method   = HTTP_GET,
        .handler  = stream_handler,
        .user_ctx = NULL
    };

    ESP_LOGI(TAG, "Starting HTTP server on port %d", config.server_port);

    httpd_handle_t server = NULL;
    esp_err_t err = httpd_start(&server, &config);
    if (err == ESP_OK) {
        httpd_register_uri_handler(server, &stream_uri);
        ESP_LOGI(TAG, "URI handler registered: GET /stream");
    } else {
        ESP_LOGE(TAG, "Failed to start HTTP server: 0x%x", err);
    }

    return err;
}
