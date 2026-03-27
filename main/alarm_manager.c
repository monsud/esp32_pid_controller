/**
 * @file    alarm_manager.c
 * @brief   Monitors PV from g_alarm_queue, fires alarms after
 *          ALARM_CONFIRM_SAMPLES consecutive threshold violations.
 */

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_log.h"

#include "config.h"
#include "types.h"
#include "rtos_handles.h"
#include "logger_task.h"
#include "alarm_manager.h"

static const char *TAG = "ALARM";

static void publish_alarm(alarm_type_t type, float pv,
                          float threshold, bool active)
{
    mqtt_message_t msg = {0};
    snprintf(msg.topic, sizeof(msg.topic), "%s", TOPIC_ALARM);
    snprintf(msg.payload, sizeof(msg.payload),
             "{\"type\":\"%s\",\"pv\":%.2f,\"threshold\":%.2f,\"active\":%s}",
             type == ALARM_HIGH ? "HIGH" : "LOW",
             pv, threshold,
             active ? "true" : "false");
    msg.qos    = 2;
    msg.retain = false;
    xQueueSend(g_mqtt_queue, &msg, 0);

    char log_msg[LOG_MSG_MAX_LEN];
    snprintf(log_msg, sizeof(log_msg),
             "ALARM %s %s PV=%.2f",
             type == ALARM_HIGH ? "HIGH" : "LOW",
             active ? "ACTIVE" : "CLEARED",
             pv);
    logger_post(active ? LOG_LEVEL_ERROR : LOG_LEVEL_WARNING, TAG, log_msg);
}

void alarm_manager_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Task started.");

    int  high_count    = 0;
    int  low_count     = 0;
    bool high_active   = false;
    bool low_active    = false;
    float pv           = 0.0f;

    for (;;) {
        if (xQueueReceive(g_alarm_queue, &pv, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        /* ── HIGH alarm ── */
        if (pv > (float)ALARM_THRESHOLD_HIGH) {
            if (++high_count >= ALARM_CONFIRM_SAMPLES && !high_active) {
                high_active = true;
                ESP_LOGE(TAG, "HIGH alarm! PV=%.2f", pv);
                publish_alarm(ALARM_HIGH, pv,
                              (float)ALARM_THRESHOLD_HIGH, true);
            }
        } else {
            if (high_active) {
                high_active = false;
                publish_alarm(ALARM_HIGH, pv,
                              (float)ALARM_THRESHOLD_HIGH, false);
            }
            high_count = 0;
        }

        /* ── LOW alarm ── */
        if (pv < (float)ALARM_THRESHOLD_LOW) {
            if (++low_count >= ALARM_CONFIRM_SAMPLES && !low_active) {
                low_active = true;
                ESP_LOGE(TAG, "LOW alarm! PV=%.2f", pv);
                publish_alarm(ALARM_LOW, pv,
                              (float)ALARM_THRESHOLD_LOW, true);
            }
        } else {
            if (low_active) {
                low_active = false;
                publish_alarm(ALARM_LOW, pv,
                              (float)ALARM_THRESHOLD_LOW, false);
            }
            low_count = 0;
        }
    }
}