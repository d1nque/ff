#pragma once

#include <stddef.h>

#include "esp_err.h"
#include "i2s_mics.h"

typedef struct {
    float delta_time_s;
    int sample_offset;
    float confidence;
} tdoa_result_t;

esp_err_t fft_tdoa_init(void);
tdoa_result_t fft_tdoa_compute(const float *channel_a, const float *channel_b, size_t samples);

