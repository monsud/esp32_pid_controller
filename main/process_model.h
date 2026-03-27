/**
 * @file    process_model.h
 * @brief   Simulated first-order thermal process.
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

void  process_model_init(float initial_temp);
float process_model_update(float heater_output_pct, float dt_s);

#ifdef __cplusplus
}
#endif