/**
 * @file    rtos_handles.h
 * @brief   Global RTOS object handles shared across tasks.
 */

#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Event bits */
#define EVT_WIFI_CONNECTED   BIT0
#define EVT_MQTT_CONNECTED   BIT1

/* Queues */
extern QueueHandle_t    g_mqtt_queue;
extern QueueHandle_t    g_cmd_queue;
extern QueueHandle_t    g_alarm_queue;
extern QueueHandle_t    g_log_queue;

/* Mutexes */
extern SemaphoreHandle_t g_log_file_mutex;

/* Event group */
extern EventGroupHandle_t g_system_events;

void rtos_handles_init(void);

#ifdef __cplusplus
}
#endif