/**
 * @file    control_task.h
 * @brief   FreeRTOS control loop — ties PID + process model together.
 */

#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifdef __cplusplus
extern "C" {
#endif

void control_task(void *pvParameters);

#ifdef __cplusplus
}
#endif