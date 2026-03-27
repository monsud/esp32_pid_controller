/**
 * @file    pid_controller.c
 * @brief   Positional PID with anti-windup and bumpless transfer.
 *
 * Anti-windup: integral is clamped when output saturates.
 * Bumpless transfer: on AUTO←MANUAL, integral is pre-loaded so
 * the output starts from the current manual value without a bump.
 */

#include <math.h>
#include "pid_controller.h"
#include "config.h"

void pid_init(pid_state_t *pid, pid_gains_t gains, float setpoint, float ts)
{
    pid->gains        = gains;
    pid->setpoint     = setpoint;
    pid->process_var  = 0.0f;
    pid->error        = 0.0f;
    pid->prev_error   = 0.0f;
    pid->integral     = 0.0f;
    pid->output       = 0.0f;
    pid->manual_output = 0.0f;
    pid->mode         = CONTROL_MODE_AUTO;
    (void)ts; /* stored externally in control_task */
}

float pid_compute(pid_state_t *pid, float process_var)
{
    if (pid->mode == CONTROL_MODE_MANUAL) {
        pid->process_var = process_var;
        pid->output      = pid->manual_output;
        return pid->output;
    }

    pid->process_var = process_var;
    pid->error       = pid->setpoint - process_var;

    /* Proportional */
    float p_term = pid->gains.kp * pid->error;

    /* Integral with anti-windup */
    pid->integral += pid->gains.ki * pid->error;

    /* Clamp integral to output limits */
    if (pid->integral > PID_OUTPUT_MAX) pid->integral = PID_OUTPUT_MAX;
    if (pid->integral < PID_OUTPUT_MIN) pid->integral = PID_OUTPUT_MIN;

    /* Derivative on measurement (not error) to avoid derivative kick */
    float d_term = -pid->gains.kd * (process_var - pid->process_var);

    float output = p_term + pid->integral + d_term;

    /* Clamp output */
    if (output > PID_OUTPUT_MAX) output = PID_OUTPUT_MAX;
    if (output < PID_OUTPUT_MIN) output = PID_OUTPUT_MIN;

    pid->prev_error = pid->error;
    pid->output     = output;

    return output;
}

void pid_set_gains(pid_state_t *pid, pid_gains_t gains)
{
    pid->gains = gains;
}

void pid_set_setpoint(pid_state_t *pid, float setpoint)
{
    pid->setpoint = setpoint;
}

void pid_set_mode(pid_state_t *pid, control_mode_t mode)
{
    if (pid->mode == CONTROL_MODE_MANUAL && mode == CONTROL_MODE_AUTO) {
        /* Bumpless transfer: pre-load integral so output = manual_output */
        pid->integral   = pid->manual_output;
        pid->prev_error = pid->error;
    }
    pid->mode = mode;
}

void pid_set_manual_output(pid_state_t *pid, float output)
{
    if (output > PID_OUTPUT_MAX) output = PID_OUTPUT_MAX;
    if (output < PID_OUTPUT_MIN) output = PID_OUTPUT_MIN;
    pid->manual_output = output;
}

void pid_reset(pid_state_t *pid)
{
    pid->integral   = 0.0f;
    pid->prev_error = 0.0f;
    pid->error      = 0.0f;
    pid->output     = 0.0f;
}