#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"

#include "config.h"
#include "types.h"
#include "rtos_handles.h"

QueueHandle_t     g_mqtt_queue    = NULL;
QueueHandle_t     g_cmd_queue     = NULL;
QueueHandle_t     g_alarm_queue   = NULL;
QueueHandle_t     g_log_queue     = NULL;
SemaphoreHandle_t g_log_file_mutex = NULL;
EventGroupHandle_t g_system_events = NULL;

void rtos_handles_init(void)
{
    g_mqtt_queue     = xQueueCreate(QUEUE_MQTT_DEPTH,  sizeof(mqtt_message_t));
    g_cmd_queue      = xQueueCreate(QUEUE_CMD_DEPTH,   sizeof(control_cmd_t));
    g_alarm_queue    = xQueueCreate(QUEUE_ALARM_DEPTH, sizeof(float));
    g_log_queue      = xQueueCreate(QUEUE_LOG_DEPTH,   sizeof(log_entry_t));
    g_log_file_mutex = xSemaphoreCreateMutex();
    g_system_events  = xEventGroupCreate();
}