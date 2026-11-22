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

static float compass_sqrt(float value)
{
    union
    {
        float f;
        uint32_t u;
    } estimate = { .f = value };

    if (value <= 0.0f) return 0.0f;
    estimate.u = (estimate.u >> 1) + 0x1FC00000U;
    for (uint32_t i = 0U; i < 5U; i++)
    {
        estimate.f = 0.5f * (estimate.f + value / estimate.f);
    }
    return estimate.f;
}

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

compass_side_t compass_north_side(
    const lsm303agr_axes_t *mag,
    const lsm303agr_axes_t *accel,
    float east_declination_degrees,
    const mag_calibration_t *mag_calibration)
{
    if (mag == 0 || accel == 0) return COMPASS_SIDE_INVALID;

    float x = (float)mag->x;
    float y = (float)mag->y;
    float z = (float)mag->z;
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
        z = (z - ((float)mag_calibration->max_z + mag_calibration->min_z) * 0.5f) *
            (mean_radius / rz);
    }

    // Estimate device roll and pitch from gravity in the accelerometer frame.
    float ax = (float)accel->x;
    float ay = (float)accel->y;
    float az = (float)accel->z;
    if (ax == 0.0f && ay == 0.0f && az == 0.0f) return COMPASS_SIDE_INVALID;

    float roll = atan2f(ay, az);
    float pitch = atan2f(-ax, compass_sqrt(ay * ay + az * az));
    float sin_roll = sinf(roll);
    float cos_roll = cosf(roll);
    float sin_pitch = sinf(pitch);
    float cos_pitch = cosf(pitch);

    // Rotate the calibrated magnetic vector into the horizontal plane.
    float horizontal_x = x * cos_pitch + z * sin_pitch;
    float horizontal_y = x * sin_roll * sin_pitch + y * cos_roll -
                         z * sin_roll * cos_pitch;

    float forward = MAG_FORWARD_X * horizontal_x + MAG_FORWARD_Y * horizontal_y;
    float right = -(MAG_RIGHT_X * horizontal_x + MAG_RIGHT_Y * horizontal_y);
    if (forward == 0.0f && right == 0.0f) return COMPASS_SIDE_INVALID;

    float magnetic_bearing = atan2f(right, forward) * RAD_TO_DEG;
    // East declination is added to convert magnetic bearing to true bearing.
    float true_bearing = magnetic_bearing + east_declination_degrees;
    while (true_bearing < 0.0f) true_bearing += 360.0f;
    while (true_bearing >= 360.0f) true_bearing -= 360.0f;

    uint32_t sector = (uint32_t)((true_bearing + 45.0f) / 90.0f);
    if (sector >= 4U) sector = 0U;
    return (compass_side_t)sector;
}
