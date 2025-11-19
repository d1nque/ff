#include <math.h>
#include <string.h>

#include "unity.h"
#include "esp_err.h"
#include "fft_tdoa.h"
#include "config.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void fill_tone(float *buffer, size_t samples, float freq_hz, float phase)
{
    for (size_t i = 0; i < samples; ++i) {
        float t = (float)i / (float)SAMPLE_RATE_HZ;
        buffer[i] = sinf(2.0f * (float)M_PI * freq_hz * t + phase);
    }
}

TEST_CASE("FFT TDOA estimates sample delay", "[fft][tdoa]")
{
    TEST_ASSERT_EQUAL(ESP_OK, fft_tdoa_init());
    float sig_a[FFT_SIZE];
    float sig_b[FFT_SIZE];
    fill_tone(sig_a, FFT_SIZE, 400.0f, 0.0f);
    const int expected_delay = 12;
    for (size_t i = 0; i < FFT_SIZE; ++i) {
        size_t src_idx = (i + FFT_SIZE - expected_delay) % FFT_SIZE;
        sig_b[i] = sig_a[src_idx];
    }
    tdoa_result_t result = fft_tdoa_compute(sig_a, sig_b, FFT_SIZE);
    TEST_ASSERT_INT_WITHIN(2, expected_delay, result.sample_offset);
    TEST_ASSERT_FLOAT_WITHIN(2.0f / SAMPLE_RATE_HZ, (float)expected_delay / SAMPLE_RATE_HZ, result.delta_time_s);
}

