#ifndef MAIN_H
#define MAIN_H

#include "compass.h"
#include "lsm303agr.h"

typedef enum
{
    APP_MAGNETOMETER_CALIBRATION,
    APP_NORMAL
} app_state_t;

void enter_magnetometer_calibration(app_state_t *state,
                                    mag_calibration_t *calibration);
int read_magnetometer_sample(lsm303agr_axes_t *mag_sample);

#endif
