/**
 * @file    process_model.c
 * @brief   First-order thermal model with Gaussian noise.
 *
 * Model: dT/dt = (K * u - (T - T_amb)) / tau
 * Discretised with Euler forward method.
 *
 * K   = PROCESS_GAIN          (steady-state gain)
 * tau = PROCESS_TIME_CONSTANT_S
 * u   = heater output [0..100]
 * T   = current temperature
 */

#include <stdlib.h>
#include <math.h>
#include "process_model.h"
#include "config.h"

static float s_temperature = PROCESS_AMBIENT_TEMP;

/* Box-Muller transform for Gaussian noise */
static float gaussian_noise(float amplitude)
{
    float u1 = (float)(rand() + 1) / ((float)RAND_MAX + 1.0f);
    float u2 = (float)(rand() + 1) / ((float)RAND_MAX + 1.0f);
    float z  = sqrtf(-2.0f * logf(u1)) * cosf(2.0f * (float)M_PI * u2);
    return amplitude * z;
}

void process_model_init(float initial_temp)
{
    s_temperature = initial_temp;
}

float process_model_update(float heater_output_pct, float dt_s)
{
    float u = heater_output_pct / 100.0f * 100.0f; /* normalised [0..100] */

    float dT = (PROCESS_GAIN * u - (s_temperature - PROCESS_AMBIENT_TEMP))
               / PROCESS_TIME_CONSTANT_S * dt_s;

    s_temperature += dT;
    s_temperature += gaussian_noise(PROCESS_NOISE_AMPLITUDE);

    return s_temperature;
}