#ifndef COMPASS_H
#define COMPASS_H

#include "lsm303agr.h"

typedef enum
{
    COMPASS_SIDE_USB = 0,
    COMPASS_SIDE_RIGHT,
    COMPASS_SIDE_STLINK,
    COMPASS_SIDE_LEFT,
    COMPASS_SIDE_INVALID = -1
} compass_side_t;

// Magnetometer extrema gathered while rotating the board for hard/soft-iron correction.
typedef struct
{
    int16_t min_x, max_x;
    int16_t min_y, max_y;
    int16_t min_z, max_z;
    uint32_t samples;
} mag_calibration_t;

void mag_calibration_reset(mag_calibration_t *calibration);
void mag_calibration_update(mag_calibration_t *calibration,
                            const lsm303agr_axes_t *mag);
int mag_calibration_ready(const mag_calibration_t *calibration);

// Returns the board side facing closest to north; east declination is positive.
compass_side_t compass_north_side_calibrated(const lsm303agr_axes_t *mag,
                                             float declination_degrees,
                                             const mag_calibration_t *calibration);

#endif
