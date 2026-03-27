/**
 * @file    config.h
 * @brief   Global system configuration — single source of truth.
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* ─────────────────────────────────────────────────────────────────────────────
 * WiFi
 * ─────────────────────────────────────────────────────────────────────────── */
#define WIFI_SSID                CONFIG_ESP_WIFI_SSID
#define WIFI_PASSWORD            CONFIG_ESP_WIFI_PASSWORD
#define WIFI_MAX_RETRY           5
#define WIFI_RECONNECT_DELAY_MS  5000

/* ─────────────────────────────────────────────────────────────────────────────
 * MQTT
 * ─────────────────────────────────────────────────────────────────────────── */
#define MQTT_BROKER_URL          CONFIG_BROKER_URL
#define MQTT_TOPIC_PREFIX        CONFIG_MQTT_TOPIC_PREFIX
#define MQTT_RECONNECT_DELAY_MS  3000

/* Topic definitions */
#define TOPIC_CONTROL_STATE      MQTT_TOPIC_PREFIX "/control/state"
#define TOPIC_CONTROL_SETPOINT   MQTT_TOPIC_PREFIX "/control/setpoint"
#define TOPIC_CONTROL_GAINS      MQTT_TOPIC_PREFIX "/control/gains"
#define TOPIC_CONTROL_MODE       MQTT_TOPIC_PREFIX "/control/mode"
#define TOPIC_CONTROL_OUTPUT     MQTT_TOPIC_PREFIX "/control/output"
#define TOPIC_ALARM              MQTT_TOPIC_PREFIX "/alarm"

/* ─────────────────────────────────────────────────────────────────────────────
 * PID Default Parameters
 * ─────────────────────────────────────────────────────────────────────────── */
#define PID_DEFAULT_KP           CONFIG_PID_DEFAULT_KP_X100 / 100.0f
#define PID_DEFAULT_KI           CONFIG_PID_DEFAULT_KI_X100 / 100.0f
#define PID_DEFAULT_KD           CONFIG_PID_DEFAULT_KD_X100 / 100.0f
#define PID_DEFAULT_SETPOINT     CONFIG_PID_DEFAULT_SETPOINT
#define PID_OUTPUT_MIN           0.0f
#define PID_OUTPUT_MAX           100.0f
#define PID_SAMPLE_PERIOD_MS     100       /* 10 Hz control loop */

/* ─────────────────────────────────────────────────────────────────────────────
 * Process Model (simulated thermal system)
 * ─────────────────────────────────────────────────────────────────────────── */
#define PROCESS_AMBIENT_TEMP     20.0f     /* °C — ambient temperature       */
#define PROCESS_TIME_CONSTANT_S  10.0f     /* seconds — thermal inertia      */
#define PROCESS_GAIN             0.8f      /* steady-state gain              */
#define PROCESS_NOISE_AMPLITUDE  0.1f      /* °C — sensor noise              */

/* ─────────────────────────────────────────────────────────────────────────────
 * Alarm Thresholds
 * ─────────────────────────────────────────────────────────────────────────── */
#define ALARM_THRESHOLD_HIGH     CONFIG_ALARM_THRESHOLD_HIGH
#define ALARM_THRESHOLD_LOW      CONFIG_ALARM_THRESHOLD_LOW
#define ALARM_CONFIRM_SAMPLES    3         /* consecutive samples before alarm */

/* ─────────────────────────────────────────────────────────────────────────────
 * RTOS Task Priorities
 * ─────────────────────────────────────────────────────────────────────────── */
#define PRIORITY_MQTT            (configMAX_PRIORITIES - 2)  /* 23 */
#define PRIORITY_CONTROL         (configMAX_PRIORITIES - 3)  /* 22 */
#define PRIORITY_MONITOR         (configMAX_PRIORITIES - 4)  /* 21 */
#define PRIORITY_ALARM           (configMAX_PRIORITIES - 5)  /* 20 */
#define PRIORITY_LOGGER          (tskIDLE_PRIORITY + 2)      /*  2 */

/* ─────────────────────────────────────────────────────────────────────────────
 * RTOS Task Stack Sizes
 * ─────────────────────────────────────────────────────────────────────────── */
#define STACK_MQTT               (8192 / sizeof(StackType_t))
#define STACK_CONTROL            (4096 / sizeof(StackType_t))
#define STACK_MONITOR            (4096 / sizeof(StackType_t))
#define STACK_ALARM              (4096 / sizeof(StackType_t))
#define STACK_LOGGER             (4096 / sizeof(StackType_t))

/* ─────────────────────────────────────────────────────────────────────────────
 * Queue Depths
 * ─────────────────────────────────────────────────────────────────────────── */
#define QUEUE_MQTT_DEPTH         20
#define QUEUE_CMD_DEPTH          10
#define QUEUE_ALARM_DEPTH        5
#define QUEUE_LOG_DEPTH          30

/* ─────────────────────────────────────────────────────────────────────────────
 * Telemetry publish interval
 * ─────────────────────────────────────────────────────────────────────────── */
#define TELEMETRY_PUBLISH_MS     500
#define MONITOR_CHECK_INTERVAL_MS 5000

/* ─────────────────────────────────────────────────────────────────────────────
 * Logger / SPIFFS
 * ─────────────────────────────────────────────────────────────────────────── */
#define LOG_FILE_PATH            "/spiffs/pid.log"
#define LOG_FILE_MAX_SIZE_BYTES  (256 * 1024)

#ifdef __cplusplus
}
#endif