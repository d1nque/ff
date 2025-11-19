#include "localization.h"

#include <math.h>

static range_mode_t s_mode = RANGE_MODE_NEAR;

void localization_set_mode(range_mode_t mode)
{
    s_mode = mode;
}

localization_result_t localization_solve(const tdoa_result_t *x_axis,
                                         const tdoa_result_t *y_axis,
                                         float speed_of_sound)
{
    localization_result_t result = {
        .angle_rad = 0.0f,
        .distance_m = 0.0f,
        .delta_x_s = 0.0f,
        .delta_y_s = 0.0f,
    };
    if (!x_axis || !y_axis) {
        return result;
    }
    result.delta_x_s = x_axis->delta_time_s;
    result.delta_y_s = y_axis->delta_time_s;

    result.angle_rad = atan2f(result.delta_y_s, result.delta_x_s + 1e-9f);
    float mean_dt = 0.5f * (fabsf(result.delta_x_s) + fabsf(result.delta_y_s));
    float distance = speed_of_sound * mean_dt;
    float max_range = (s_mode == RANGE_MODE_NEAR) ? RANGE_NEAR_MAX_M : RANGE_FAR_MAX_M;
    if (distance > max_range) {
        distance = max_range;
    }
    result.distance_m = distance;
    return result;
}

