#include "fft_tdoa.h"

#include <math.h>
#include <string.h>

#include "esp_dsp.h"
#include "esp_log.h"
#include "config.h"

static const char *TAG = "fft_tdoa";

static float s_fft_a[FFT_SIZE * 2];
static float s_fft_b[FFT_SIZE * 2];
static float s_fft_cross[FFT_SIZE * 2];
static bool s_fft_ready = false;

esp_err_t fft_tdoa_init(void)
{
    if (s_fft_ready) {
        return ESP_OK;
    }
    esp_err_t err = dsps_fft2r_init_fc32(NULL, FFT_SIZE);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init FFT, err=0x%x", err);
        return err;
    }
    s_fft_ready = true;
    return ESP_OK;
}

static void load_samples(const float *src, float *dst, size_t samples)
{
    memset(dst, 0, sizeof(float) * FFT_SIZE * 2);
    for (size_t i = 0; i < FFT_SIZE; ++i) {
        float sample = (i < samples) ? src[i] : 0.0f;
        dst[2 * i] = sample;
        dst[2 * i + 1] = 0.0f;
    }
}

tdoa_result_t fft_tdoa_compute(const float *channel_a, const float *channel_b, size_t samples)
{
    tdoa_result_t result = {
        .delta_time_s = 0.0f,
        .sample_offset = 0,
        .confidence = 0.0f,
    };
    if (!channel_a || !channel_b || samples == 0) {
        return result;
    }
    load_samples(channel_a, s_fft_a, samples);
    load_samples(channel_b, s_fft_b, samples);

    dsps_fft2r_fc32(s_fft_a, FFT_SIZE);
    dsps_bit_rev2r_fc32(s_fft_a, FFT_SIZE);

    dsps_fft2r_fc32(s_fft_b, FFT_SIZE);
    dsps_bit_rev2r_fc32(s_fft_b, FFT_SIZE);

    for (size_t i = 0; i < FFT_SIZE; ++i) {
        float ar = s_fft_a[2 * i];
        float ai = s_fft_a[2 * i + 1];
        float br = s_fft_b[2 * i];
        float bi = s_fft_b[2 * i + 1];
        float xr = ar * br + ai * bi;
        float xi = ai * br - ar * bi;
        float mag = sqrtf(xr * xr + xi * xi) + 1e-9f;
        s_fft_cross[2 * i] = xr / mag;
        s_fft_cross[2 * i + 1] = xi / mag;
    }

    dsps_ifft2r_fc32(s_fft_cross, FFT_SIZE);
    dsps_bit_rev2r_fc32(s_fft_cross, FFT_SIZE);
    dsps_cplx2real_fc32(s_fft_cross, FFT_SIZE);

    float peak = -1.0f;
    int peak_index = 0;
    for (size_t i = 0; i < FFT_SIZE; ++i) {
        float value = s_fft_cross[i];
        if (value > peak) {
            peak = value;
            peak_index = (int)i;
        }
    }

    if (peak <= 0.0f) {
        return result;
    }

    int lag_samples = peak_index;
    if (lag_samples > (int)FFT_SIZE / 2) {
        lag_samples -= FFT_SIZE;
    }

    result.sample_offset = lag_samples;
    result.delta_time_s = (float)lag_samples / (float)SAMPLE_RATE_HZ;

    float energy = 0.0f;
    for (size_t i = 0; i < FFT_SIZE; ++i) {
        energy += fabsf(s_fft_cross[i]);
    }
    result.confidence = peak / (energy + 1e-6f);
    return result;
}

