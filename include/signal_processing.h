#pragma once

#include <stdbool.h>

#include "i2s_mics.h"

typedef struct {
    float rms_a;
    float rms_b;
    float band_energy;
} signal_metrics_t;

void signal_prepare_frame(mic_frame_t *frame, signal_metrics_t *metrics);
bool signal_detect_motor(const signal_metrics_t *metrics);

