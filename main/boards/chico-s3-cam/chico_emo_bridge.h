#ifndef _CHICO_EMO_BRIDGE_H_
#define _CHICO_EMO_BRIDGE_H_

#include <driver/uart.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <string>
#include <cJSON.h>
#include "config.h"

enum EmoMood {
    MOOD_NEUTRAL = 0,
    MOOD_HAPPY,
    MOOD_LOVE,
    MOOD_SAD,
    MOOD_ANGRY,
    MOOD_SURPRISED,
    MOOD_SLEEPY,
    MOOD_DIZZY,
    MOOD_SKEPTICAL
};

struct EmoEyeState {
    EmoMood mood = MOOD_NEUTRAL;
    int gaze_x = 0;       // -25 to +25
    int gaze_y = 0;       // -15 to +15
    int overlay = 0;      // 0=none, 1=hearts, 2=sweat, 3=notes, 4=zzz
    uint16_t color = 0x07FF; // Cyan default
    bool blinking = false;
};

class ChicoEmoBridge {
public:
    static ChicoEmoBridge& GetInstance() {
        static ChicoEmoBridge instance;
        return instance;
    }

    EmoEyeState eye_state;

    void Init() {
        uart_config_t uart_config = {
            .baud_rate = BODY_UART_BAUD,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
            .source_clk = UART_SCLK_DEFAULT,
        };
        uart_driver_install(BODY_UART_NUM, 1024, 1024, 0, NULL, 0);
        uart_param_config(BODY_UART_NUM, &uart_config);
        uart_set_pin(BODY_UART_NUM, BODY_UART_TX_PIN, BODY_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

        // Start UART Listener & Autonomous Pet Engine on Core 1
        xTaskCreatePinnedToCore(PetEngineTask, "chico_pet", 4096, this, 5, NULL, 1);
        ESP_LOGI("CHICO", "EMO Bridge & Pet Engine Initialized on Core 1");
    }

    void SendBodyCmd(const char* cmd, int head_angle = -1) {
        cJSON* root = cJSON_CreateObject();
        if (cmd && strlen(cmd) > 0) cJSON_AddStringToObject(root, "cmd", cmd);
        if (head_angle >= 0) cJSON_AddNumberToObject(root, "head_angle", head_angle);
        char* out = cJSON_PrintUnformatted(root);
        if (out) {
            uart_write_bytes(BODY_UART_NUM, out, strlen(out));
            uart_write_bytes(BODY_UART_NUM, "\n", 1);
            free(out);
        }
        cJSON_Delete(root);
    }

    void SetExpression(EmoMood m, int overlay = 0, const char* body_cmd = "") {
        eye_state.mood = m;
        eye_state.overlay = overlay;
        last_interaction_ms_ = esp_log_timestamp();
        if (body_cmd && strlen(body_cmd) > 0) {
            SendBodyCmd(body_cmd);
        }
    }

private:
    uint32_t last_interaction_ms_ = 0;

    static void PetEngineTask(void* arg) {
        ChicoEmoBridge* self = static_cast<ChicoEmoBridge*>(arg);
        uint8_t rx_buf[256];
        uint32_t last_blink = 0;
        uint32_t last_look = 0;

        while (true) {
            uint32_t now = esp_log_timestamp();

            // 1. Read Sensor Events from Board B
            int len = uart_read_bytes(BODY_UART_NUM, rx_buf, sizeof(rx_buf) - 1, pdMS_TO_TICKS(20));
            if (len > 0) {
                rx_buf[len] = '\0';
                self->HandleBodyEvent((const char*)rx_buf);
            }

            // 2. Natural Blinking every 3.5 seconds
            if (now - last_blink > 3500) {
                self->eye_state.blinking = true;
                vTaskDelay(pdMS_TO_TICKS(120));
                self->eye_state.blinking = false;
                last_blink = now;
            }

            // 3. Autonomous Idle Behavior (Look around & Sleep after 3 mins)
            uint32_t idle_time = now - self->last_interaction_ms_;
            if (idle_time > 180000) {
                self->eye_state.mood = MOOD_SLEEPY;
                self->eye_state.overlay = 4; // Zzz
            } else if (now - last_look > 4000) {
                self->eye_state.gaze_x = (esp_random() % 41) - 20;
                self->eye_state.gaze_y = (esp_random() % 21) - 10;
                last_look = now;
            }
        }
    }

    void HandleBodyEvent(const char* json_str) {
        cJSON* root = cJSON_Parse(json_str);
        if (!root) return;
        cJSON* ev = cJSON_GetObjectItem(root, "event");
        if (cJSON_IsString(ev)) {
            last_interaction_ms_ = esp_log_timestamp();
            std::string event = ev->valuestring;
            if (event == "touch_head") {
                SetExpression(MOOD_LOVE, 1, "nod");
            } else if (event == "touch_cheek") {
                SetExpression(MOOD_HAPPY, 3, "dance");
            } else if (event == "picked_up") {
                SetExpression(MOOD_DIZZY, 2, "");
            } else if (event == "cliff_edge") {
                SetExpression(MOOD_SURPRISED, 2, "stop");
            } else if (event == "put_down") {
                SetExpression(MOOD_NEUTRAL, 0, "");
            }
        }
        cJSON_Delete(root);
    }
};

#endif // _CHICO_EMO_BRIDGE_H_
