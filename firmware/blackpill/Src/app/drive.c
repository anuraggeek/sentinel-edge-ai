/* src/app/drive.c */
#include "drive.h"

#include "tb6612fng.h"

static const uint8_t speed_map[] = {
    [DRIVE_SPEED_SLOW] = 35,
    [DRIVE_SPEED_MEDIUM] = 55,
    [DRIVE_SPEED_FAST] = 80,
    [DRIVE_SPEED_MAX] = 100,
};

void drive_init(void)
{
    tb6612fng_init();
}
void drive_stop(void)
{
    tb6612fng_stop();
}

void drive_set(drive_dir_e dir, drive_speed_e speed)
{
    uint8_t base = speed_map[speed];
    uint8_t left_pwm = base, right_pwm = base;
    tb6612fng_mode_e left_mode = TB6612FNG_MODE_FORWARD, right_mode = TB6612FNG_MODE_FORWARD;

    switch (dir) {
    case DRIVE_DIR_FORWARD:
        break;
    case DRIVE_DIR_REVERSE:
        left_mode = TB6612FNG_MODE_REVERSE;
        right_mode = TB6612FNG_MODE_REVERSE;
        break;
    case DRIVE_DIR_ROTATE_LEFT:
        left_mode = TB6612FNG_MODE_REVERSE;
        right_mode = TB6612FNG_MODE_FORWARD;
        break;
    case DRIVE_DIR_ROTATE_RIGHT:
        left_mode = TB6612FNG_MODE_FORWARD;
        right_mode = TB6612FNG_MODE_REVERSE;
        break;
    case DRIVE_DIR_ARCTURN_SHARP_LEFT:
        left_pwm = base / 4U;
        break;
    case DRIVE_DIR_ARCTURN_SHARP_RIGHT:
        right_pwm = base / 4U;
        break;
    case DRIVE_DIR_ARCTURN_MID_LEFT:
        left_pwm = base / 2U;
        break;
    case DRIVE_DIR_ARCTURN_MID_RIGHT:
        right_pwm = base / 2U;
        break;
    case DRIVE_DIR_ARCTURN_WIDE_LEFT:
        left_pwm = (base * 3U) / 4U;
        break;
    case DRIVE_DIR_ARCTURN_WIDE_RIGHT:
        right_pwm = (base * 3U) / 4U;
        break;
    }
    tb6612fng_set_mode(TB6612FNG_LEFT, left_mode);
    tb6612fng_set_mode(TB6612FNG_RIGHT, right_mode);
    tb6612fng_set_pwm(TB6612FNG_LEFT, left_pwm);
    tb6612fng_set_pwm(TB6612FNG_RIGHT, right_pwm);
}
