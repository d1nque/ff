#include <math.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"
#include "config.h"
#include "i2s_mics.h"
#include "signal_processing.h"
#include "fft_tdoa.h"
#include "localization.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const char *TAG = "app";

static void log_tdoa(const char *label, const tdoa_result_t *tdoa)
{
    ESP_LOGI(TAG, "%s: dt=%.6fs (%d samples) conf=%.3f",
             label, tdoa->delta_time_s, tdoa->sample_offset, tdoa->confidence);
}

void app_main(void)
{
    ESP_ERROR_CHECK(mics_init());
    ESP_ERROR_CHECK(fft_tdoa_init());
    localization_set_mode(RANGE_MODE_NEAR);

    mic_frame_t x_frame = {.samples = DMA_FRAME_SAMPLES};
    mic_frame_t y_frame = {.samples = DMA_FRAME_SAMPLES};
    signal_metrics_t x_metrics = {0};
    signal_metrics_t y_metrics = {0};

    while (true) {
        if (mics_read_axis(MIC_AXIS_X, &x_frame, portMAX_DELAY) != ESP_OK) {
            ESP_LOGW(TAG, "Failed to read X axis");
            continue;
        }
        if (mics_read_axis(MIC_AXIS_Y, &y_frame, portMAX_DELAY) != ESP_OK) {
            ESP_LOGW(TAG, "Failed to read Y axis");
            continue;
        }

        signal_prepare_frame(&x_frame, &x_metrics);
        signal_prepare_frame(&y_frame, &y_metrics);

        if (!signal_detect_motor(&x_metrics) && !signal_detect_motor(&y_metrics)) {
            ESP_LOGD(TAG, "Motor not detected (rms x=%.3f y=%.3f)",
                     x_metrics.band_energy, y_metrics.band_energy);
            continue;
        }

        tdoa_result_t x_tdoa = fft_tdoa_compute(x_frame.channel_a, x_frame.channel_b, x_frame.samples);
        tdoa_result_t y_tdoa = fft_tdoa_compute(y_frame.channel_a, y_frame.channel_b, y_frame.samples);

        float speed = config_speed_of_sound(mics_get_temperature_c());
        localization_result_t pose = localization_solve(&x_tdoa, &y_tdoa, speed);
        float angle_deg = pose.angle_rad * 180.0f / (float)M_PI;

        log_tdoa("X", &x_tdoa);
        log_tdoa("Y", &y_tdoa);
        ESP_LOGI(TAG, "Angle=%.2f deg Distance=%.2f m (speed=%.1f m/s)",
                 angle_deg, pose.distance_m, speed);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}