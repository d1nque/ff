#pragma once

#include <stdbool.h>
#include "sdkconfig.h"

#ifdef CONFIG_FFT_SAMPLE_RATE
#define SAMPLE_RATE_HZ              CONFIG_FFT_SAMPLE_RATE
#else
#define SAMPLE_RATE_HZ              24000
#endif
#define MIC_BITS_PER_SAMPLE         32
#define MIC_CHANNELS_PER_AXIS       2
#ifdef CONFIG_FFT_MIC_DISTANCE_M
#define MIC_DISTANCE_M              CONFIG_FFT_MIC_DISTANCE_M
#else
#define MIC_DISTANCE_M              0.5f
#endif

#ifdef CONFIG_FFT_SPEED_OF_SOUND_BASE
#define SPEED_OF_SOUND_BASE         CONFIG_FFT_SPEED_OF_SOUND_BASE
#else
#define SPEED_OF_SOUND_BASE         343.0f
#endif

#ifdef CONFIG_FFT_SPEED_TEMP_COEFF
#define SPEED_OF_SOUND_TEMP_COEFF   CONFIG_FFT_SPEED_TEMP_COEFF
#else
#define SPEED_OF_SOUND_TEMP_COEFF   0.6f
#endif

#ifdef CONFIG_FFT_SIZE
#define FFT_SIZE                    CONFIG_FFT_SIZE
#else
#define FFT_SIZE                    1024
#endif
#define DMA_FRAME_SAMPLES           FFT_SIZE
#define I2S_DMA_FRAME_BYTES         (DMA_FRAME_SAMPLES * MIC_CHANNELS_PER_AXIS * sizeof(int32_t))
#define CAPTURE_TASK_CORE           1
#define PROCESS_TASK_CORE           0
#ifdef CONFIG_FFT_DETECTION_THRESHOLD
#define DETECTION_RMS_THRESHOLD     CONFIG_FFT_DETECTION_THRESHOLD
#else
#define DETECTION_RMS_THRESHOLD     0.02f
#endif

#ifdef CONFIG_FFT_RANGE_NEAR_MAX_M
#define RANGE_NEAR_MAX_M            CONFIG_FFT_RANGE_NEAR_MAX_M
#else
#define RANGE_NEAR_MAX_M            20.0f
#endif

#ifdef CONFIG_FFT_RANGE_FAR_MAX_M
#define RANGE_FAR_MAX_M             CONFIG_FFT_RANGE_FAR_MAX_M
#else
#define RANGE_FAR_MAX_M             1200.0f
#endif

#ifdef CONFIG_FFT_DEFAULT_TEMPERATURE_C
#define DEFAULT_TEMPERATURE_C       CONFIG_FFT_DEFAULT_TEMPERATURE_C
#else
#define DEFAULT_TEMPERATURE_C       20.0f
#endif

typedef enum {
    RANGE_MODE_NEAR = 0,
    RANGE_MODE_FAR = 1,
} range_mode_t;

static inline float config_speed_of_sound(float temperature_c)
{
    return SPEED_OF_SOUND_BASE + SPEED_OF_SOUND_TEMP_COEFF * (temperature_c - 20.0f);
}

