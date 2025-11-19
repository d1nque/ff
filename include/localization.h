#pragma once

#include "fft_tdoa.h"
#include "config.h"

typedef struct {
    float angle_rad;
    float distance_m;
    float delta_x_s;
    float delta_y_s;
} localization_result_t;

void localization_set_mode(range_mode_t mode);
localization_result_t localization_solve(const tdoa_result_t *x_axis,
                                         const tdoa_result_t *y_axis,
                                         float speed_of_sound);

