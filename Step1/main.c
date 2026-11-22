#include "stm32f4xx.h"
#include "i2c.h"
#include "lsm303agr.h"
#include "leds.h"
#include "compass.h"
#include "user_button.h"

#define MAGNETIC_DECLINATION_DEGREES 0.0f

typedef enum
{
    APP_MAGNETOMETER_CALIBRATION,
    APP_NORMAL
} app_state_t;

volatile lsm303agr_axes_t mag;

static void enter_magnetometer_calibration(app_state_t *state,
                                           mag_calibration_t *calibration)
{
    mag_calibration_reset(calibration);
    leds_set(LED_ALL);
    *state = APP_MAGNETOMETER_CALIBRATION;
}

static void enter_normal(app_state_t *state)
{
    *state = APP_NORMAL;
}

static int read_magnetometer_sample(lsm303agr_axes_t *sample)
{
    uint8_t ready;
    if (lsm303agr_mag_data_ready(&ready) != I2C_OK || ready == 0U) return 0;
    if (lsm303agr_read_mag(&mag) != I2C_OK) return 0;

    sample->x = mag.x;
    sample->y = mag.y;
    sample->z = mag.z;
    return 1;
}

int main(void)
{
    leds_init();
    i2c_init();
    user_button_init();

    if (lsm303agr_init() != I2C_OK)
    {
        while (1) { }
    }

    mag_calibration_t mag_calibration;
    app_state_t state;
    lsm303agr_axes_t sample;
    enter_magnetometer_calibration(&state, &mag_calibration);

    while (1)
    {
        // B1 starts a fresh magnetometer calibration from normal mode.
        if (state == APP_NORMAL && user_button_pressed())
        {
            enter_magnetometer_calibration(&state, &mag_calibration);
        }

        if (!read_magnetometer_sample(&sample)) continue;

        switch (state)
        {
            case APP_MAGNETOMETER_CALIBRATION:
                mag_calibration_update(&mag_calibration, &sample);
                if (mag_calibration_ready(&mag_calibration))
                {
                    enter_normal(&state);
                }
                break;

            case APP_NORMAL:
                leds_show_north_side(compass_north_side_calibrated(
                    &sample, MAGNETIC_DECLINATION_DEGREES, &mag_calibration));
                break;

            default:
                enter_magnetometer_calibration(&state, &mag_calibration);
                break;
        }
    }
}
