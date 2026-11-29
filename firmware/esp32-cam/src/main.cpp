// Sentinel camera node (ESP32-CAM, AI-Thinker)
//
// - Runs TensorFlow Lite Micro person detection on 96x96 grayscale frames (~1-2 fps)
// - On a confirmed person: tells the hub over UART ("PERSON <pct>"), takes a VGA JPEG,
//   sends it to Telegram and keeps it for the dashboard at http://sentinel-cam.local/photo.jpg
//
// Wiring to the hub: CAM GPIO14 (TX) -> hub GPIO18 (RX), CAM GPIO15 (RX) <- hub GPIO19 (TX), GND-GND
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFiClientSecure.h>
#include "esp_camera.h"

#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"

#include "person_detect_model_data.h"
#include "sentinel_config.h"
#include "telegram.h"

// ---- AI-Thinker ESP32-CAM pin map ---------------------------------------------------------
#define PWDN_GPIO_NUM 32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22
#define FLASH_LED_GPIO 4
#define LINK_TX_GPIO 14
#define LINK_RX_GPIO 15

// ---- Detection tuning ------------------------------------------------------------------------
static constexpr int kImageSize = 96;
static constexpr float kPersonThreshold = 0.70f; // probability for a "person" frame
static constexpr int kConfirmFrames = 2; // consecutive person frames needed
static constexpr uint32_t kAlertCooldownMs = 15000; // no repeated alerts within this time

namespace {
tflite::ErrorReporter *error_reporter = nullptr;
tflite::MicroInterpreter *interpreter = nullptr;
TfLiteTensor *input = nullptr;
constexpr int kTensorArenaSize = 81 * 1024;
uint8_t *tensor_arena = nullptr;

WebServer server(80);
HardwareSerial hubLink(1);

uint8_t *last_jpg = nullptr;
size_t last_jpg_len = 0;
float last_score = 0.0f;
uint32_t frames = 0;
uint32_t detections = 0;
uint32_t last_alert_ms = 0;
int streak = 0;
} // namespace

static bool camera_start(bool jpeg)
{
    camera_config_t c = {};
    c.ledc_channel = LEDC_CHANNEL_0;
    c.ledc_timer = LEDC_TIMER_0;
    c.pin_d0 = Y2_GPIO_NUM;
    c.pin_d1 = Y3_GPIO_NUM;
    c.pin_d2 = Y4_GPIO_NUM;
    c.pin_d3 = Y5_GPIO_NUM;
    c.pin_d4 = Y6_GPIO_NUM;
    c.pin_d5 = Y7_GPIO_NUM;
    c.pin_d6 = Y8_GPIO_NUM;
    c.pin_d7 = Y9_GPIO_NUM;
    c.pin_xclk = XCLK_GPIO_NUM;
    c.pin_pclk = PCLK_GPIO_NUM;
    c.pin_vsync = VSYNC_GPIO_NUM;
    c.pin_href = HREF_GPIO_NUM;
    c.pin_sccb_sda = SIOD_GPIO_NUM;
    c.pin_sccb_scl = SIOC_GPIO_NUM;
    c.pin_pwdn = PWDN_GPIO_NUM;
    c.pin_reset = RESET_GPIO_NUM;
    c.xclk_freq_hz = 20000000;
    c.pixel_format = jpeg ? PIXFORMAT_JPEG : PIXFORMAT_GRAYSCALE;
    c.frame_size = jpeg ? FRAMESIZE_VGA : FRAMESIZE_96X96;
    c.jpeg_quality = 12;
    c.fb_count = 1;
    c.fb_location = CAMERA_FB_IN_PSRAM;
    c.grab_mode = CAMERA_GRAB_LATEST;
    return esp_camera_init(&c) == ESP_OK;
}

// Switch to VGA JPEG, grab one photo, switch back to grayscale for detection.
static void capture_photo()
{
    esp_camera_deinit();
    if (camera_start(true)) {
        camera_fb_t *fb = esp_camera_fb_get();
        if (fb) {
            free(last_jpg);
            last_jpg = (uint8_t *)ps_malloc(fb->len);
            if (last_jpg) {
                memcpy(last_jpg, fb->buf, fb->len);
                last_jpg_len = fb->len;
            }
            esp_camera_fb_return(fb);
        }
        esp_camera_deinit();
    }
    camera_start(false);
}

static void handle_photo()
{
    if (!last_jpg) {
        server.send(404, "text/plain", "no photo yet");
        return;
    }
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "image/jpeg", (const char *)last_jpg, last_jpg_len);
}

static void handle_status()
{
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json",
                String("{\"score\":") + String(last_score, 2) + ",\"frames\":" + frames
                    + ",\"detections\":" + detections + ",\"uptime_s\":" + millis() / 1000 + "}");
}

static bool model_start()
{
    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;
    const tflite::Model *model = tflite::GetModel(g_person_detect_model_data);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        return false;
    }
    tensor_arena = (uint8_t *)heap_caps_malloc(kTensorArenaSize, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!tensor_arena) {
        return false;
    }
    static tflite::MicroMutableOpResolver<5> resolver;
    resolver.AddAveragePool2D();
    resolver.AddConv2D();
    resolver.AddDepthwiseConv2D();
    resolver.AddReshape();
    resolver.AddSoftmax();
    static tflite::MicroInterpreter static_interpreter(model, resolver, tensor_arena,
                                                       kTensorArenaSize, error_reporter);
    interpreter = &static_interpreter;
    if (interpreter->AllocateTensors() != kTfLiteOk) {
        return false;
    }
    input = interpreter->input(0);
    return true;
}

void setup()
{
    Serial.begin(115200);
    hubLink.begin(SENTINEL_LINK_BAUD, SERIAL_8N1, LINK_RX_GPIO, LINK_TX_GPIO);
    pinMode(FLASH_LED_GPIO, OUTPUT);
    digitalWrite(FLASH_LED_GPIO, LOW);

    if (!camera_start(false)) {
        Serial.println("camera init failed");
    }
    if (!model_start()) {
        Serial.println("model init failed");
    }

    WiFi.mode(WIFI_STA);
    WiFi.setHostname(SENTINEL_CAM_HOSTNAME);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
        delay(250);
    }
    if (WiFi.status() == WL_CONNECTED) {
        MDNS.begin(SENTINEL_CAM_HOSTNAME);
        Serial.printf("camera online: http://%s.local (%s)\n", SENTINEL_CAM_HOSTNAME,
                      WiFi.localIP().toString().c_str());
        hubLink.printf("CAMIP %s\n", WiFi.localIP().toString().c_str());
    }
    server.on("/photo.jpg", handle_photo);
    server.on("/status", handle_status);
    server.begin();
}

void loop()
{
    server.handleClient();
    if (!interpreter) {
        delay(1000);
        return;
    }

    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        return;
    }
    // uint8 grayscale -> int8 model input
    const size_t n = min((size_t)(kImageSize * kImageSize), fb->len);
    for (size_t i = 0; i < n; i++) {
        input->data.int8[i] = (int8_t)((int)fb->buf[i] - 128);
    }
    esp_camera_fb_return(fb);

    const uint32_t t0 = millis();
    if (interpreter->Invoke() != kTfLiteOk) {
        return;
    }
    const int8_t person = interpreter->output(0)->data.int8[1];
    last_score = (person + 128) / 255.0f;
    frames++;
    streak = (last_score >= kPersonThreshold) ? streak + 1 : 0;
    Serial.printf("person %.2f (%lu ms)\n", last_score, (unsigned long)(millis() - t0));

    if (streak >= kConfirmFrames && millis() - last_alert_ms > kAlertCooldownMs) {
        last_alert_ms = millis();
        detections++;
        const int pct = (int)(last_score * 100.0f);
        hubLink.printf("PERSON %d\n", pct);
        capture_photo();
        if (last_jpg && WiFi.status() == WL_CONNECTED) {
            telegram::sendPhoto(TELEGRAM_BOT_TOKEN, TELEGRAM_CHAT_ID, last_jpg, last_jpg_len,
                                String("Sentinel: person detected (") + pct + "%)");
        }
        streak = 0;
    }
}
