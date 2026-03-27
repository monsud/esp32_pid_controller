/**
 * @file    mqtt_manager.c
 * @brief   Handles MQTT connection, outbound publish queue,
 *          and inbound command parsing via JSON.
 */

#include <string.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

#include "esp_log.h"
#include "mqtt_client.h"

#include "config.h"
#include "types.h"
#include "rtos_handles.h"
#include "logger_task.h"
#include "mqtt_manager.h"

static const char *TAG = "MQTT";
static esp_mqtt_client_handle_t s_client = NULL;

/* ─────────────────────────────────────────────────────────────────────────────
 * JSON helpers — minimal parser without external libs
 * ─────────────────────────────────────────────────────────────────────────── */
static float json_get_float(const char *json, const char *key, float fallback)
{
    char search[32];
    snprintf(search, sizeof(search), "\"%s\":", key);
    const char *p = strstr(json, search);
    if (!p) return fallback;
    p += strlen(search);
    return strtof(p, NULL);
}

static int json_get_int(const char *json, const char *key, int fallback)
{
    char search[32];
    snprintf(search, sizeof(search), "\"%s\":", key);
    const char *p = strstr(json, search);
    if (!p) return fallback;
    p += strlen(search);
    return (int)strtol(p, NULL, 10);
}

/* ─────────────────────────────────────────────────────────────────────────────
 * Subscribe handlers
 * ─────────────────────────────────────────────────────────────────────────── */
static void handle_setpoint(const char *payload)
{
    float sp = json_get_float(payload, "setpoint",
                              (float)PID_DEFAULT_SETPOINT);
    control_cmd_t cmd = { .type = CMD_SET_SETPOINT, .setpoint = sp };
    xQueueSend(g_cmd_queue, &cmd, 0);
}

static void handle_gains(const char *payload)
{
    control_cmd_t cmd = {
        .type = CMD_SET_GAINS,
        .gains = {
            .kp = json_get_float(payload, "kp", PID_DEFAULT_KP),
            .ki = json_get_float(payload, "ki", PID_DEFAULT_KI),
            .kd = json_get_float(payload, "kd", PID_DEFAULT_KD),
        }
    };
    xQueueSend(g_cmd_queue, &cmd, 0);
}

static void handle_mode(const char *payload)
{
    int m = json_get_int(payload, "mode", 0);
    control_cmd_t cmd = {
        .type = CMD_SET_MODE,
        .mode = (m == 1) ? CONTROL_MODE_MANUAL : CONTROL_MODE_AUTO,
    };
    xQueueSend(g_cmd_queue, &cmd, 0);
}

static void handle_output(const char *payload)
{
    float out = json_get_float(payload, "output", 0.0f);
    control_cmd_t cmd = { .type = CMD_SET_OUTPUT, .manual_output = out };
    xQueueSend(g_cmd_queue, &cmd, 0);
}

/* ─────────────────────────────────────────────────────────────────────────────
 * MQTT event handler
 * ─────────────────────────────────────────────────────────────────────────── */
static void mqtt_event_handler(void *arg, esp_event_base_t base,
                               int32_t id, void *event_data)
{
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch (id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "Connected to broker.");
        xEventGroupSetBits(g_system_events, EVT_MQTT_CONNECTED);
        logger_post(LOG_LEVEL_INFO, TAG, "MQTT broker connected.");

        esp_mqtt_client_subscribe(s_client, TOPIC_CONTROL_SETPOINT, 1);
        esp_mqtt_client_subscribe(s_client, TOPIC_CONTROL_GAINS,    1);
        esp_mqtt_client_subscribe(s_client, TOPIC_CONTROL_MODE,     1);
        esp_mqtt_client_subscribe(s_client, TOPIC_CONTROL_OUTPUT,   1);
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "Disconnected from broker.");
        xEventGroupClearBits(g_system_events, EVT_MQTT_CONNECTED);
        break;

    case MQTT_EVENT_DATA: {
        /* Null-terminate topic and payload */
        char topic[MQTT_TOPIC_MAX_LEN]     = {0};
        char payload[MQTT_PAYLOAD_MAX_LEN] = {0};
        int  tlen = event->topic_len   < (int)sizeof(topic)   - 1
                    ? event->topic_len   : (int)sizeof(topic)   - 1;
        int  plen = event->data_len    < (int)sizeof(payload)  - 1
                    ? event->data_len    : (int)sizeof(payload)  - 1;
        memcpy(topic,   event->topic, tlen);
        memcpy(payload, event->data,  plen);

        if      (strcmp(topic, TOPIC_CONTROL_SETPOINT) == 0) handle_setpoint(payload);
        else if (strcmp(topic, TOPIC_CONTROL_GAINS)    == 0) handle_gains(payload);
        else if (strcmp(topic, TOPIC_CONTROL_MODE)     == 0) handle_mode(payload);
        else if (strcmp(topic, TOPIC_CONTROL_OUTPUT)   == 0) handle_output(payload);
        break;
    }

    default:
        break;
    }
}

/* ─────────────────────────────────────────────────────────────────────────────
 * Task entry point
 * ─────────────────────────────────────────────────────────────────────────── */
void mqtt_manager_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Task started — waiting for WiFi.");

    xEventGroupWaitBits(g_system_events, EVT_WIFI_CONNECTED,
                        pdFALSE, pdTRUE, portMAX_DELAY);

    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = MQTT_BROKER_URL,
    };

    s_client = esp_mqtt_client_init(&cfg);
    esp_mqtt_client_register_event(s_client, ESP_EVENT_ANY_ID,
                                   mqtt_event_handler, NULL);
    esp_mqtt_client_start(s_client);

    mqtt_message_t msg;
    for (;;) {
        if (xQueueReceive(g_mqtt_queue, &msg, portMAX_DELAY) == pdTRUE) {
            EventBits_t bits = xEventGroupGetBits(g_system_events);
            if (bits & EVT_MQTT_CONNECTED) {
                esp_mqtt_client_publish(s_client, msg.topic,
                                        msg.payload, 0,
                                        msg.qos, msg.retain ? 1 : 0);
            }
        }
    }
}