/**
 * @file    types.h
 * @brief   Shared data types across all tasks.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ─────────────────────────────────────────────────────────────────────────────
 * PID Control Mode
 * ─────────────────────────────────────────────────────────────────────────── */
typedef enum {
    CONTROL_MODE_AUTO   = 0,
    CONTROL_MODE_MANUAL = 1,
} control_mode_t;

/* ─────────────────────────────────────────────────────────────────────────────
 * PID Gains
 * ─────────────────────────────────────────────────────────────────────────── */
typedef struct {
    float kp;
    float ki;
    float kd;
} pid_gains_t;

/* ─────────────────────────────────────────────────────────────────────────────
 * PID State — internal to pid_controller, exposed for logging/publish
 * ─────────────────────────────────────────────────────────────────────────── */
typedef struct {
    float    setpoint;     /* SP  — desired value              */
    float    process_var;  /* PV  — measured value             */
    float    error;        /* E   — SP - PV                    */
    float    output;       /* OUT — [0.0 .. 100.0]             */
    float    integral;     /* I   — accumulated integral term  */
    float    prev_error;   /* for derivative calculation       */
    pid_gains_t gains;
    control_mode_t mode;
    float    manual_output; /* output used in MANUAL mode      */
} pid_state_t;

/* ─────────────────────────────────────────────────────────────────────────────
 * Control Loop Telemetry — published via MQTT every 500ms
 * ─────────────────────────────────────────────────────────────────────────── */
typedef struct {
    uint32_t timestamp_s;
    float    setpoint;
    float    process_var;
    float    error;
    float    output;
    control_mode_t mode;
    pid_gains_t    gains;
} control_telemetry_t;

/* ─────────────────────────────────────────────────────────────────────────────
 * Alarm
 * ─────────────────────────────────────────────────────────────────────────── */
typedef enum {
    ALARM_NONE = 0,
    ALARM_HIGH = 1,
    ALARM_LOW  = 2,
} alarm_type_t;

typedef struct {
    alarm_type_t type;
    float        process_var;
    float        threshold;
    bool         active;
} alarm_event_t;

/* ─────────────────────────────────────────────────────────────────────────────
 * MQTT Inbound Command — from subscribe callbacks to control_task
 * ─────────────────────────────────────────────────────────────────────────── */
typedef enum {
    CMD_SET_SETPOINT = 0,
    CMD_SET_GAINS    = 1,
    CMD_SET_MODE     = 2,
    CMD_SET_OUTPUT   = 3,
} cmd_type_t;

typedef struct {
    cmd_type_t type;
    union {
        float        setpoint;
        pid_gains_t  gains;
        control_mode_t mode;
        float        manual_output;
    };
} control_cmd_t;

/* ─────────────────────────────────────────────────────────────────────────────
 * MQTT Outbound Message
 * ─────────────────────────────────────────────────────────────────────────── */
#define MQTT_TOPIC_MAX_LEN    128
#define MQTT_PAYLOAD_MAX_LEN  256

typedef struct {
    char  topic[MQTT_TOPIC_MAX_LEN];
    char  payload[MQTT_PAYLOAD_MAX_LEN];
    int   qos;
    bool  retain;
} mqtt_message_t;

/* ─────────────────────────────────────────────────────────────────────────────
 * Logger
 * ─────────────────────────────────────────────────────────────────────────── */
typedef enum {
    LOG_LEVEL_DEBUG   = 0,
    LOG_LEVEL_INFO    = 1,
    LOG_LEVEL_WARNING = 2,
    LOG_LEVEL_ERROR   = 3,
} log_level_t;

#define LOG_SOURCE_MAX_LEN   16
#define LOG_MSG_MAX_LEN      128

typedef struct {
    log_level_t level;
    uint32_t    timestamp_s;
    char        source[LOG_SOURCE_MAX_LEN];
    char        message[LOG_MSG_MAX_LEN];
} log_entry_t;

#ifdef __cplusplus
}
#endif