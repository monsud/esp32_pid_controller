/**
 * @file    mqtt_manager.h
 * @brief   MQTT client — publish queue + subscribe command routing.
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void mqtt_manager_task(void *pvParameters);

#ifdef __cplusplus
}
#endif