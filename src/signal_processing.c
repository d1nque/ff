#include "signal_processing.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void apply_hann(float *buffer, size_t samples)
{
    for (size_t i = 0; i < samples; ++i) {
        float w = 0.5f * (1.0f - cosf((2.0f * (float)M_PI * (float)i) / (float)(samples - 1)));
        buffer[i] *= w;
    }
}

static float compute_rms(const float *buffer, size_t samples)
{
    float acc = 0.0f;
    for (size_t i = 0; i < samples; ++i) {
        acc += buffer[i] * buffer[i];
    }
    return sqrtf(acc / (float)samples);
}

void signal_prepare_frame(mic_frame_t *frame, signal_metrics_t *metrics)
{
    if (!frame || !metrics) {
        return;
    }
    apply_hann(frame->channel_a, frame->samples);
    apply_hann(frame->channel_b, frame->samples);
    metrics->rms_a = compute_rms(frame->channel_a, frame->samples);
    metrics->rms_b = compute_rms(frame->channel_b, frame->samples);
    metrics->band_energy = 0.5f * (metrics->rms_a + metrics->rms_b);
}

bool signal_detect_motor(const signal_metrics_t *metrics)
{
    if (!metrics) {
        return false;
    }
    return metrics->band_energy > DETECTION_RMS_THRESHOLD;
}

