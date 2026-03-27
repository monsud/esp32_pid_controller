/**
 * @file    control_task.c
 * @brief   10Hz control loop. Reads commands from g_cmd_queue,
 *          runs PID, updates process model, publishes telemetry.
 */

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_log.h"

#include "config.h"
#include "types.h"
#include "rtos_handles.h"
#include "pid_controller.h"
#include "process_model.h"
#include "logger_task.h"
#include "control_task.h"

static const char *TAG = "CONTROL";

/* Publish telemetry every N control ticks */
#define PUBLISH_EVERY_N_TICKS  (TELEMETRY_PUBLISH_MS / PID_SAMPLE_PERIOD_MS)

static void publish_telemetry(const pid_state_t *pid)
{
    mqtt_message_t msg = {0};
    snprintf(msg.topic, sizeof(msg.topic), "%s", TOPIC_CONTROL_STATE);
    snprintf(msg.payload, sizeof(msg.payload),
             "{\"ts\":%lu,\"sp\":%.2f,\"pv\":%.2f,\"err\":%.2f,"
             "\"out\":%.2f,\"mode\":\"%s\","
             "\"kp\":%.2f,\"ki\":%.2f,\"kd\":%.2f}",
             (unsigned long)time(NULL),
             pid->setpoint,
             pid->process_var,
             pid->error,
             pid->output,
             pid->mode == CONTROL_MODE_AUTO ? "AUTO" : "MANUAL",
             pid->gains.kp,
             pid->gains.ki,
             pid->gains.kd);
    msg.qos    = 1;
    msg.retain = false;
    xQueueSend(g_mqtt_queue, &msg, 0);
}

void control_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Task started.");

    pid_gains_t default_gains = {
        .kp = PID_DEFAULT_KP,
        .ki = PID_DEFAULT_KI,
        .kd = PID_DEFAULT_KD,
    };

    pid_state_t pid;
    pid_init(&pid, default_gains, (float)PID_DEFAULT_SETPOINT,
             PID_SAMPLE_PERIOD_MS / 1000.0f);

    process_model_init(PROCESS_AMBIENT_TEMP);

    TickType_t last_wake    = xTaskGetTickCount();
    uint32_t   tick_count   = 0;
    control_cmd_t cmd;

    for (;;) {
        /* Drain command queue — non-blocking */
        while (xQueueReceive(g_cmd_queue, &cmd, 0) == pdTRUE) {
            switch (cmd.type) {
            case CMD_SET_SETPOINT:
                ESP_LOGI(TAG, "New setpoint: %.2f", cmd.setpoint);
                logger_post(LOG_LEVEL_INFO, TAG, "Setpoint changed.");
                pid_set_setpoint(&pid, cmd.setpoint);
                break;
            case CMD_SET_GAINS:
                ESP_LOGI(TAG, "New gains: Kp=%.2f Ki=%.2f Kd=%.2f",
                         cmd.gains.kp, cmd.gains.ki, cmd.gains.kd);
                logger_post(LOG_LEVEL_INFO, TAG, "PID gains updated.");
                pid_set_gains(&pid, cmd.gains);
                break;
            case CMD_SET_MODE:
                ESP_LOGI(TAG, "Mode: %s",
                         cmd.mode == CONTROL_MODE_AUTO ? "AUTO" : "MANUAL");
                logger_post(LOG_LEVEL_INFO, TAG,
                            cmd.mode == CONTROL_MODE_AUTO
                            ? "Mode → AUTO" : "Mode → MANUAL");
                pid_set_mode(&pid, cmd.mode);
                break;
            case CMD_SET_OUTPUT:
                pid_set_manual_output(&pid, cmd.manual_output);
                break;
            }
        }

        /* Run process model */
        float dt_s  = PID_SAMPLE_PERIOD_MS / 1000.0f;
        float pv    = process_model_update(pid.output, dt_s);

        /* Run PID */
        pid_compute(&pid, pv);

        /* Send PV to alarm manager */
        xQueueSend(g_alarm_queue, &pv, 0);

        /* Publish telemetry every 500ms */
        if (++tick_count >= PUBLISH_EVERY_N_TICKS) {
            tick_count = 0;
            publish_telemetry(&pid);
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(PID_SAMPLE_PERIOD_MS));
    }
}