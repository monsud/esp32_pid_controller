/**
 * @file    pid_controller.h
 * @brief   Pure PID algorithm — no FreeRTOS dependencies.
 */

#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void  pid_init(pid_state_t *pid, pid_gains_t gains, float setpoint, float ts);
float pid_compute(pid_state_t *pid, float process_var);
void  pid_set_gains(pid_state_t *pid, pid_gains_t gains);
void  pid_set_setpoint(pid_state_t *pid, float setpoint);
void  pid_set_mode(pid_state_t *pid, control_mode_t mode);
void  pid_set_manual_output(pid_state_t *pid, float output);
void  pid_reset(pid_state_t *pid);

#ifdef __cplusplus
}
#endif