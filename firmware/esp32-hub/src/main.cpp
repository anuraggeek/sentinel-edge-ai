// Sentinel hub (ESP32 DevKit + INMP441 microphone)
//
// - Listens all the time and classifies 1 s of audio every 0.5 s with a TFLite Micro model
//   (glass_break, knock, alarm, dog_bark, footsteps, background) trained in ml/train_audio.py
// - Sound event  -> robot "INVESTIGATE" (turns around so the camera can look) + Telegram
// - Camera "PERSON" -> robot "HOLD" (stops and watches) + Telegram
// - Serves the dashboard at http://sentinel.local and relays START / STOP to the robot
//
// Wiring
//   INMP441: SCK->GPIO26, WS->GPIO25, SD->GPIO33, L/R->GND, VDD->3V3, GND->GND
//   Robot (Black Pill USART6): hub GPIO17 (TX) -> PA12 (RX), hub GPIO16 (RX) <- PA11 (TX)
//   Camera (ESP32-CAM):        hub GPIO19 (TX) -> CAM GPIO15, hub GPIO18 (RX) <- CAM GPIO14
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <time.h>
#include <driver/i2s.h>

#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"

#include "audio_features.h"
#include "audio_model_data.h"
#include "dashboard.h"
#include "sentinel_config.h"
#include "telegram.h"

#define I2S_SCK_GPIO 26
#define I2S_WS_GPIO 25
#define I2S_SD_GPIO 33
#define ROBOT_RX_GPIO 16
#define ROBOT_TX_GPIO 17
#define CAM_RX_GPIO 18
#define CAM_TX_GPIO 19
#define TZ_OFFSET_S (5 * 3600 + 1800) // IST; change for your time zone

// ---- Sound detection tuning ------------------------------------------------------------------
static constexpr float kSoundThreshold = 0.60f;
static constexpr int kConfirmWindows = 2; // consecutive 0.5 s windows that must agree
static constexpr uint32_t kSoundCooldownMs = 15000;
static constexpr uint32_t kInferencePeriodMs = 500;

namespace {
// Audio ring buffer, filled by a FreeRTOS task on core 0
// Audio ring buffer as 16-bit samples (32 KB); the float working buffers live on the heap
int16_t audio_ring[FEAT_WINDOW_SAMPLES];
volatile uint32_t audio_write = 0;
float *window_buf = nullptr; // FEAT_WINDOW_SAMPLES floats
float *features = nullptr; // FEAT_N_FRAMES * FEAT_N_MELS floats

tflite::MicroInterpreter *interpreter = nullptr;
constexpr int kArenaSize = 48 * 1024;
uint8_t *arena = nullptr;
float probs[FEAT_N_CLASSES] = { 1.0f };
int streak_class = 0;
int streak = 0;
uint32_t last_sound_alert[FEAT_N_CLASSES] = { 0 };

HardwareSerial robotLink(2);
HardwareSerial camLink(1);
WebServer server(80);

struct
{
    String state = "OFFLINE";
    uint16_t front = 65535, left = 65535, right = 65535;
    uint32_t last_seen = 0;
} robot;
String cam_ip;
uint32_t person_count = 0;

struct Event
{
    String time, kind, text;
};
Event events[20];
int event_count = 0;
} // namespace

// ---- helpers ---------------------------------------------------------------------------------
static String now_text()
{
    struct tm t;
    if (getLocalTime(&t, 10)) {
        char buf[16];
        strftime(buf, sizeof(buf), "%H:%M:%S", &t);
        return buf;
    }
    return String(millis() / 1000) + "s";
}

static void add_event(const String &kind, const String &text)
{
    for (int i = min(event_count, 19); i > 0; i--) {
        events[i] = events[i - 1];
    }
    events[0] = { now_text(), kind, text };
    event_count = min(event_count + 1, 20);
    Serial.printf("[event] %s %s\n", kind.c_str(), text.c_str());
}

static void alert(const String &text)
{
    if (WiFi.status() == WL_CONNECTED) {
        telegram::sendMessage(TELEGRAM_BOT_TOKEN, TELEGRAM_CHAT_ID, "Sentinel: " + text);
    }
}

// ---- microphone ------------------------------------------------------------------------------
static void mic_task(void *)
{
    static int32_t raw[256];
    while (true) {
        size_t bytes = 0;
        i2s_read(I2S_NUM_0, raw, sizeof(raw), &bytes, portMAX_DELAY);
        const size_t n = bytes / sizeof(int32_t);
        for (size_t i = 0; i < n; i++) {
            // INMP441: 24-bit sample left-aligned in 32 bits. Keep 16 bits with 4x (12 dB)
            // digital gain, since room sounds sit far below full scale; clip instead of wrap.
            const int32_t v = raw[i] >> 14;
            audio_ring[audio_write] = (int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v));
            audio_write = (audio_write + 1) % FEAT_WINDOW_SAMPLES;
        }
    }
}

static void mic_start()
{
    const i2s_config_t cfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
        .sample_rate = FEAT_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 256,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0,
    };
    const i2s_pin_config_t pins = {
        .mck_io_num = I2S_PIN_NO_CHANGE,
        .bck_io_num = I2S_SCK_GPIO,
        .ws_io_num = I2S_WS_GPIO,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = I2S_SD_GPIO,
    };
    i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr);
    i2s_set_pin(I2S_NUM_0, &pins);
    xTaskCreatePinnedToCore(mic_task, "mic", 4096, nullptr, 2, nullptr, 0);
}

// ---- sound model -----------------------------------------------------------------------------
static bool model_start()
{
    static tflite::MicroErrorReporter reporter;
    const tflite::Model *model = tflite::GetModel(g_audio_model_data);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        return false;
    }
    arena = (uint8_t *)heap_caps_malloc(kArenaSize, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!arena) {
        return false;
    }
    static tflite::MicroMutableOpResolver<6> resolver;
    resolver.AddConv2D();
    resolver.AddMaxPool2D();
    resolver.AddMean();
    resolver.AddFullyConnected();
    resolver.AddSoftmax();
    resolver.AddReshape();
    static tflite::MicroInterpreter interp(model, resolver, arena, kArenaSize, &reporter);
    interpreter = &interp;
    return interpreter->AllocateTensors() == kTfLiteOk;
}

static void classify_sound()
{
    // Oldest-to-newest copy of the last second
    const uint32_t start = audio_write;
    for (int i = 0; i < FEAT_WINDOW_SAMPLES; i++) {
        window_buf[i] = audio_ring[(start + i) % FEAT_WINDOW_SAMPLES] / 32768.0f;
    }
    features_logmel(window_buf, features);

    TfLiteTensor *in = interpreter->input(0);
    const float s = in->params.scale;
    const int z = in->params.zero_point;
    for (int i = 0; i < FEAT_N_FRAMES * FEAT_N_MELS; i++) {
        const int q = (int)lroundf(features[i] / s) + z;
        in->data.int8[i] = (int8_t)max(-128, min(127, q));
    }
    if (interpreter->Invoke() != kTfLiteOk) {
        return;
    }
    TfLiteTensor *out = interpreter->output(0);
    int best = 0;
    for (int c = 0; c < FEAT_N_CLASSES; c++) {
        probs[c] = (out->data.int8[c] - out->params.zero_point) * out->params.scale;
        if (probs[c] > probs[best]) {
            best = c;
        }
    }

    // Debounce: the same non-background class must win twice in a row
    if (best != 0 && probs[best] >= kSoundThreshold) {
        streak = (best == streak_class) ? streak + 1 : 1;
        streak_class = best;
    } else {
        streak = 0;
    }
    if (streak >= kConfirmWindows && millis() - last_sound_alert[best] > kSoundCooldownMs) {
        last_sound_alert[best] = millis();
        streak = 0;
        const String text = String("heard ") + FEAT_CLASSES[best] + " (" + (int)(probs[best] * 100) + "%)";
        add_event("sound", text);
        robotLink.print("INVESTIGATE\n");
        alert(text + ", robot is looking around");
    }
}

// ---- links -----------------------------------------------------------------------------------
static void read_line(HardwareSerial &port, String &buf, void (*handler)(const String &))
{
    while (port.available()) {
        const char c = (char)port.read();
        if (c == '\n') {
            buf.trim();
            if (buf.length()) {
                handler(buf);
            }
            buf = "";
        } else if (buf.length() < 80) {
            buf += c;
        }
    }
}

static void on_robot_line(const String &l)
{
    // TEL <state> <front> <left> <right> <edge>
    if (!l.startsWith("TEL ")) {
        return;
    }
    char state[16];
    unsigned f, le, r, e;
    if (sscanf(l.c_str(), "TEL %15s %u %u %u %u", state, &f, &le, &r, &e) == 5) {
        robot.state = state;
        robot.front = f;
        robot.left = le;
        robot.right = r;
        robot.last_seen = millis();
    }
}

static void on_cam_line(const String &l)
{
    if (l.startsWith("CAMIP ")) {
        cam_ip = l.substring(6);
    } else if (l.startsWith("PERSON ")) {
        person_count++;
        const String text = "person detected (" + l.substring(7) + "%)";
        add_event("person", text);
        robotLink.print("HOLD\n");
        alert(text + ", photo sent by the camera");
    }
}

// ---- web -------------------------------------------------------------------------------------
static void handle_status()
{
    if (millis() - robot.last_seen > 2000) {
        robot.state = "OFFLINE";
    }
    String j = "{\"uptime_s\":" + String(millis() / 1000) + ",\"robot\":{\"state\":\"" + robot.state
        + "\",\"front\":" + robot.front + ",\"left\":" + robot.left + ",\"right\":" + robot.right
        + "},\"audio\":{\"classes\":[";
    for (int c = 0; c < FEAT_N_CLASSES; c++) {
        j += String(c ? "," : "") + "\"" + FEAT_CLASSES[c] + "\"";
    }
    j += "],\"probs\":[";
    for (int c = 0; c < FEAT_N_CLASSES; c++) {
        j += String(c ? "," : "") + String(probs[c], 3);
    }
    j += "]},\"cam_ip\":\"" + cam_ip + "\",\"person_count\":" + person_count + ",\"events\":[";
    for (int i = 0; i < event_count; i++) {
        j += String(i ? "," : "") + "{\"time\":\"" + events[i].time + "\",\"kind\":\"" + events[i].kind
            + "\",\"text\":\"" + events[i].text + "\"}";
    }
    j += "]}";
    server.send(200, "application/json", j);
}

static void handle_cmd()
{
    const String c = server.arg("c");
    if (c == "START" || c == "STOP" || c == "INVESTIGATE" || c == "HOLD") {
        robotLink.print(c + "\n");
        add_event("info", "dashboard: " + c);
        server.send(200, "text/plain", "ok");
    } else {
        server.send(400, "text/plain", "unknown command");
    }
}

void setup()
{
    Serial.begin(115200);
    robotLink.begin(SENTINEL_LINK_BAUD, SERIAL_8N1, ROBOT_RX_GPIO, ROBOT_TX_GPIO);
    camLink.begin(SENTINEL_LINK_BAUD, SERIAL_8N1, CAM_RX_GPIO, CAM_TX_GPIO);

    window_buf = (float *)malloc(FEAT_WINDOW_SAMPLES * sizeof(float));
    features = (float *)malloc(FEAT_N_FRAMES * FEAT_N_MELS * sizeof(float));
    if (!window_buf || !features || !model_start()) {
        Serial.println("audio model init failed");
        interpreter = nullptr;
    }
    mic_start();

    WiFi.mode(WIFI_STA);
    WiFi.setHostname(SENTINEL_HUB_HOSTNAME);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
        delay(250);
    }
    if (WiFi.status() == WL_CONNECTED) {
        configTime(TZ_OFFSET_S, 0, "pool.ntp.org");
        MDNS.begin(SENTINEL_HUB_HOSTNAME);
        Serial.printf("dashboard: http://%s.local (%s)\n", SENTINEL_HUB_HOSTNAME,
                      WiFi.localIP().toString().c_str());
        alert("online, dashboard at http://" + WiFi.localIP().toString());
    }
    server.on("/", [] { server.send_P(200, "text/html", DASHBOARD_HTML); });
    server.on("/api/status", handle_status);
    server.on("/api/cmd", handle_cmd);
    server.begin();
    add_event("info", "hub started");
}

void loop()
{
    static String robot_buf, cam_buf;
    static uint32_t next_inference = 0;

    server.handleClient();
    read_line(robotLink, robot_buf, on_robot_line);
    read_line(camLink, cam_buf, on_cam_line);

    if (interpreter && millis() >= next_inference) {
        next_inference = millis() + kInferencePeriodMs;
        classify_sound();
    }
}
