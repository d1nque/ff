#pragma once

#include <stddef.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "driver/gpio.h"
#include "driver/i2s.h"
#include "esp_err.h"
#include "config.h"

typedef enum {
    MIC_AXIS_X = 0,
    MIC_AXIS_Y = 1,
    MIC_AXIS_MAX,
} mic_axis_t;

typedef struct {
    float channel_a[DMA_FRAME_SAMPLES];
    float channel_b[DMA_FRAME_SAMPLES];
    size_t samples;
} mic_frame_t;

typedef struct {
    mic_axis_t axis;
    gpio_num_t bclk;
    gpio_num_t ws;
    gpio_num_t data;
    i2s_port_t port;
} mic_axis_config_t;

esp_err_t mics_init(void);
esp_err_t mics_read_axis(mic_axis_t axis, mic_frame_t *frame, TickType_t timeout);
float mics_get_temperature_c(void);
void mics_set_temperature_c(float temp);

