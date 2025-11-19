#include "i2s_mics.h"

#include <string.h>
#include <limits.h>

#include "driver/i2s.h"
#include "esp_check.h"
#include "esp_idf_version.h"
#include "esp_log.h"

static const char *TAG = "i2s_mics";

#ifndef MIC_X_BCLK
#define MIC_X_BCLK GPIO_NUM_26
#endif

#ifndef MIC_X_WS
#define MIC_X_WS GPIO_NUM_25
#endif

#ifndef MIC_X_DATA
#define MIC_X_DATA GPIO_NUM_34
#endif

#ifndef MIC_Y_BCLK
#define MIC_Y_BCLK GPIO_NUM_14
#endif

#ifndef MIC_Y_WS
#define MIC_Y_WS GPIO_NUM_32
#endif

#ifndef MIC_Y_DATA
#define MIC_Y_DATA GPIO_NUM_35
#endif

static mic_axis_config_t s_axis_cfg[MIC_AXIS_MAX] = {
    {
        .axis = MIC_AXIS_X,
        .bclk = MIC_X_BCLK,
        .ws = MIC_X_WS,
        .data = MIC_X_DATA,
        .port = I2S_NUM_0,
    },
    {
        .axis = MIC_AXIS_Y,
        .bclk = MIC_Y_BCLK,
        .ws = MIC_Y_WS,
        .data = MIC_Y_DATA,
        .port = I2S_NUM_1,
    },
};

static float s_temperature_c = DEFAULT_TEMPERATURE_C;
static bool s_initialized = false;

static esp_err_t setup_axis(const mic_axis_config_t *cfg)
{
    i2s_config_t i2s_cfg = {
        .mode = I2S_MODE_MASTER | I2S_MODE_RX,
        .sample_rate = SAMPLE_RATE_HZ,
        .bits_per_sample = MIC_BITS_PER_SAMPLE,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL2,
        .dma_buf_count = 4,
        .dma_buf_len = DMA_FRAME_SAMPLES,
        .use_apll = true,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0,
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(4, 4, 0)
        .mclk_multiple = I2S_MCLK_MULTIPLE_DEFAULT,
#endif
    };

    i2s_pin_config_t pin_cfg = {
        .mck_io_num = I2S_PIN_NO_CHANGE,
        .bck_io_num = cfg->bclk,
        .ws_io_num = cfg->ws,
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = cfg->data,
    };

    ESP_RETURN_ON_ERROR(i2s_driver_install(cfg->port, &i2s_cfg, 0, NULL), TAG, "driver install");
    ESP_RETURN_ON_ERROR(i2s_set_pin(cfg->port, &pin_cfg), TAG, "pin config");
    ESP_RETURN_ON_ERROR(i2s_zero_dma_buffer(cfg->port), TAG, "zero dma");
    return ESP_OK;
}

esp_err_t mics_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }
    for (size_t i = 0; i < MIC_AXIS_MAX; ++i) {
        ESP_RETURN_ON_ERROR(setup_axis(&s_axis_cfg[i]), TAG, "axis setup");
    }
    s_initialized = true;
    ESP_LOGI(TAG, "I2S microphones initialized at %d Hz", SAMPLE_RATE_HZ);
    return ESP_OK;
}

static inline float convert_sample(int32_t sample)
{
    return (float)sample / (float)INT32_MAX;
}

esp_err_t mics_read_axis(mic_axis_t axis, mic_frame_t *frame, TickType_t timeout)
{
    if (!frame || axis >= MIC_AXIS_MAX) {
        return ESP_ERR_INVALID_ARG;
    }
    size_t bytes_read = 0;
    int32_t temp_buffer[DMA_FRAME_SAMPLES * MIC_CHANNELS_PER_AXIS];
    const mic_axis_config_t *cfg = &s_axis_cfg[axis];
    esp_err_t err = i2s_read(cfg->port, temp_buffer, sizeof(temp_buffer), &bytes_read, timeout);
    if (err != ESP_OK) {
        return err;
    }
    size_t samples = bytes_read / (MIC_CHANNELS_PER_AXIS * sizeof(int32_t));
    if (samples > DMA_FRAME_SAMPLES) {
        samples = DMA_FRAME_SAMPLES;
    }
    for (size_t i = 0; i < samples; ++i) {
        frame->channel_a[i] = convert_sample(temp_buffer[2 * i]);
        frame->channel_b[i] = convert_sample(temp_buffer[2 * i + 1]);
    }
    frame->samples = samples;
    return ESP_OK;
}

float mics_get_temperature_c(void)
{
    return s_temperature_c;
}

void mics_set_temperature_c(float temp)
{
    s_temperature_c = temp;
}

