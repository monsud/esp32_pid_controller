/**
 * @file    main.c
 * @brief   Application entry point — init and task spawn.
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "nvs_flash.h"

#include "config.h"
#include "rtos_handles.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "control_task.h"
#include "alarm_manager.h"
#include "logger_task.h"
#include "system_monitor.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32 PID Controller — Booting");

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
    ESP_LOGI(TAG, "NVS initialised.");

    rtos_handles_init();
    ESP_LOGI(TAG, "RTOS primitives created.");

    /* Logger prima di tutto — così logga anche gli eventi WiFi */
    xTaskCreate(logger_task, "logger", STACK_LOGGER, NULL, PRIORITY_LOGGER, NULL);

    /* WiFi — blocca fino alla connessione */
    wifi_manager_init();

    /* Resto dei task */
    xTaskCreate(mqtt_manager_task,   "mqtt",    STACK_MQTT,    NULL, PRIORITY_MQTT,    NULL);
    xTaskCreate(control_task,        "control", STACK_CONTROL, NULL, PRIORITY_CONTROL, NULL);
    xTaskCreate(alarm_manager_task,  "alarm",   STACK_ALARM,   NULL, PRIORITY_ALARM,   NULL);
    xTaskCreate(system_monitor_task, "monitor", STACK_MONITOR, NULL, PRIORITY_MONITOR, NULL);

    ESP_LOGI(TAG, "Boot complete — entering idle.");
}