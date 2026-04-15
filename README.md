# ESP32-CAM-MB Live Stream — ESP-IDF Project

A complete ESP-IDF project for the **AI-Thinker ESP32-CAM-MB** board. It connects to a Wi-Fi network, streams live MJPEG video from the OV2640 camera over HTTP, and blinks the on-board red LED.

---

## Project Structure

```
esp32_cam_stream/
├── CMakeLists.txt              # Top-level project CMake file
├── sdkconfig.defaults          # Default SDK configuration (PSRAM, Wi-Fi, camera)
├── README.md
├── main/
│   ├── CMakeLists.txt          # Main component registration
│   ├── Kconfig.projbuild       # menuconfig options (SSID, password, port, GPIO, etc.)
│   ├── idf_component.yml       # Pulls esp32-camera from the IDF component registry
│   └── main.c                  # App entry point: Wi-Fi init, LED task, HTTP server start
└── components/
    ├── led/
    │   ├── CMakeLists.txt
    │   ├── include/led.h       # LED API
    │   └── led.c               # GPIO LED implementation (active-LOW for GPIO 33)
    ├── cam/
    │   ├── CMakeLists.txt
    │   ├── include/cam.h       # Camera API
    │   └── cam.c               # OV2640 init & frame capture for AI-Thinker pin map
    └── http_server/
        ├── CMakeLists.txt
        ├── include/http_server.h  # HTTP server API
        └── http_server.c          # MJPEG stream handler at /stream
```

---

## Hardware

| Feature | Details |
|---|---|
| Board | AI-Thinker ESP32-CAM-MB |
| Camera | OV2640 (2 MP) |
| Flash LED | GPIO 4 (active HIGH) |
| Status LED | GPIO 33 (active LOW, red) |
| PSRAM | 4 MB (required for camera frame buffers) |

### Camera GPIO Map (AI-Thinker)

| Signal | GPIO |
|--------|------|
| PWDN | 32 |
| RESET | -1 (software) |
| XCLK | 0 |
| SDA (SIOD) | 26 |
| SCL (SIOC) | 27 |
| D7 | 35 |
| D6 | 34 |
| D5 | 39 |
| D4 | 36 |
| D3 | 19 |
| D2 | 18 |
| D1 | 5 |
| D0 | 4 |
| VSYNC | 25 |
| HREF | 23 |
| PCLK | 22 |

---

## Prerequisites

- [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/index.html) installed and sourced (`source $IDF_PATH/export.sh`)
- Python 3 with `idf.py` available in your PATH
- USB cable connected to the **MB** programmer board (handles auto-reset/boot)

---

## Quick Start

### 1. Clone / copy the project

```bash
cp -r esp32_cam_stream ~/my_projects/
cd ~/my_projects/esp32_cam_stream
```

### 2. Configure Wi-Fi credentials and settings

```bash
idf.py menuconfig
```

Navigate to **"ESP32-CAM Stream Configuration"** and set:

| Option | Default | Description |
|--------|---------|-------------|
| `WIFI_SSID` | `MyNetwork` | Your Wi-Fi network name |
| `WIFI_PASSWORD` | `MyPassword` | Your Wi-Fi password |
| `WIFI_MAX_RETRY` | `5` | Connection retry limit |
| `HTTP_SERVER_PORT` | `80` | HTTP port for the stream |
| `LED_BLINK_GPIO` | `33` | On-board red LED GPIO |
| `LED_BLINK_PERIOD_MS` | `500` | Blink half-period in ms |
| `CAM_XCLK_FREQ_HZ` | `20000000` | Camera clock frequency |

> **PSRAM must be enabled.** Go to `Component config → ESP32-specific → Support for external, SPI-connected RAM` and enable it.

### 3. Build

```bash
idf.py build
```

The IDF Component Manager will automatically download `espressif/esp32-camera` on the first build.

### 4. Flash & Monitor

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

Replace `/dev/ttyUSB0` with your actual serial port (e.g., `COM3` on Windows).

### 5. View the stream

Once connected, the serial monitor will print the assigned IP address:

```
I (xxxx) MAIN: got ip:192.168.1.42
I (xxxx) MAIN: Application started. Stream available at http://192.168.1.42:80/stream
```

Open a browser and navigate to:

```
http://<IP_ADDRESS>/stream
```

The live MJPEG stream will appear directly in the browser. You can also use VLC (`Media → Open Network Stream`) or any MJPEG-capable player.

---

## Module Overview

### `led` Component

Provides a simple GPIO LED API with active-LOW inversion handling for the ESP32-CAM's built-in red LED.

| Function | Description |
|----------|-------------|
| `led_init(gpio)` | Configure the GPIO as output |
| `led_set_state(gpio, state)` | Set ON (`true`) or OFF (`false`) |
| `led_toggle(gpio)` | Toggle current state |

### `cam` Component

Wraps the `esp32-camera` driver with the AI-Thinker pin map pre-configured. Streams JPEG at SVGA resolution.

| Function | Description |
|----------|-------------|
| `cam_init()` | Initialize the OV2640 sensor |
| `cam_capture_frame()` | Grab a JPEG frame buffer |
| `cam_return_frame(fb)` | Return the buffer to the driver |

### `http_server` Component

Registers a single `GET /stream` endpoint that pushes a continuous `multipart/x-mixed-replace` MJPEG stream to any connected client.

| Function | Description |
|----------|-------------|
| `start_camera_server()` | Start the HTTP server and register `/stream` |

### `main`

- Initializes NVS flash
- Calls `cam_init()` to power up the camera
- Connects to Wi-Fi via `wifi_init_sta()`
- Starts the HTTP server via `start_camera_server()`
- Spawns `led_blink_task` which toggles GPIO 33 every `LED_BLINK_PERIOD_MS` ms

---

## Customization Tips

- **Resolution**: Change `FRAMESIZE_SVGA` in `cam.c` to `FRAMESIZE_VGA`, `FRAMESIZE_HD`, etc.
- **JPEG quality**: Lower `jpeg_quality` value = higher quality (range 0–63).
- **Frame rate**: Reduce the `vTaskDelay` in `http_server.c` for higher FPS (at the cost of CPU load).
- **Vertical flip / mirror**: Uncomment `s->set_vflip(s, 1)` / `s->set_hmirror(s, 1)` in `cam.c`.
- **Flash LED**: Use `led_set_state(4, true)` to turn on the bright white flash LED (GPIO 4).

---

## Acesso

- 192.168.0.111 (ou 112)/stream
