#include <math.h>
#include "compass.h"

#define COMPASS_PI 3.14159265358979323846f
#define RAD_TO_DEG (180.0f / COMPASS_PI)
#define MIN_MAG_CALIBRATION_SAMPLES 200U
#define MIN_MAG_AXIS_SPAN 250.0f

// Original combined hard/soft-iron and board-axis calibration coefficients.
#define MAG_FORWARD_X (-0.0068779f)
#define MAG_FORWARD_Y (-0.0076707f)
#define MAG_RIGHT_X    (0.0058723f)
#define MAG_RIGHT_Y   (-0.0088351f)

void mag_calibration_reset(mag_calibration_t *calibration)
{
    if (calibration == 0) return;
    calibration->min_x = calibration->min_y = calibration->min_z = INT16_MAX;
    calibration->max_x = calibration->max_y = calibration->max_z = INT16_MIN;
    calibration->samples = 0U;
}

void mag_calibration_update(mag_calibration_t *calibration,
                            const lsm303agr_axes_t *mag)
{
    if (calibration == 0 || mag == 0) return;
    if (mag->x < calibration->min_x) calibration->min_x = mag->x;
    if (mag->x > calibration->max_x) calibration->max_x = mag->x;
    if (mag->y < calibration->min_y) calibration->min_y = mag->y;
    if (mag->y > calibration->max_y) calibration->max_y = mag->y;
    if (mag->z < calibration->min_z) calibration->min_z = mag->z;
    if (mag->z > calibration->max_z) calibration->max_z = mag->z;
    calibration->samples++;
}

int mag_calibration_ready(const mag_calibration_t *calibration)
{
    // Require sample count plus useful coverage on each magnetometer axis.
    return calibration != 0 && calibration->samples >= MIN_MAG_CALIBRATION_SAMPLES &&
           ((float)calibration->max_x - calibration->min_x) >= MIN_MAG_AXIS_SPAN &&
           ((float)calibration->max_y - calibration->min_y) >= MIN_MAG_AXIS_SPAN &&
           ((float)calibration->max_z - calibration->min_z) >= MIN_MAG_AXIS_SPAN;
}

compass_side_t compass_north_side_calibrated(const lsm303agr_axes_t *mag,
                                             float declination_degrees,
                                             const mag_calibration_t *mag_calibration)
{
    if (mag == 0) return COMPASS_SIDE_INVALID;

    float x = (float)mag->x;
    float y = (float)mag->y;
    if (mag_calibration_ready(mag_calibration))
    {
        float rx = ((float)mag_calibration->max_x - mag_calibration->min_x) * 0.5f;
        float ry = ((float)mag_calibration->max_y - mag_calibration->min_y) * 0.5f;
        float rz = ((float)mag_calibration->max_z - mag_calibration->min_z) * 0.5f;
        float mean_radius = (rx + ry + rz) / 3.0f;

        // Subtract magnetometer hard-iron offset and correct per-axis soft iron.
        x = (x - ((float)mag_calibration->max_x + mag_calibration->min_x) * 0.5f) *
            (mean_radius / rx);
        y = (y - ((float)mag_calibration->max_y + mag_calibration->min_y) * 0.5f) *
            (mean_radius / ry);
    }

    float forward = MAG_FORWARD_X * x + MAG_FORWARD_Y * y;
    float right = -(MAG_RIGHT_X * x + MAG_RIGHT_Y * y);
    if (forward == 0.0f && right == 0.0f) return COMPASS_SIDE_INVALID;

    float magnetic_bearing = atan2f(right, forward) * RAD_TO_DEG;
    float true_bearing = magnetic_bearing - declination_degrees;
    while (true_bearing < 0.0f) true_bearing += 360.0f;
    while (true_bearing >= 360.0f) true_bearing -= 360.0f;

    uint32_t sector = (uint32_t)((true_bearing + 45.0f) / 90.0f);
    if (sector >= 4U) sector = 0U;
    return (compass_side_t)sector;
}
