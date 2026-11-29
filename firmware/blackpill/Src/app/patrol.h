/* Src/app/patrol.h
 *
 * Sentinel's patrol brain. Pure C with no hardware access: it takes one snapshot of the
 * inputs and returns what the motors should do. That makes it testable on a PC
 * (tests/test_patrol.c) and lets the browser simulator mirror it line by line.
 */
#ifndef PATROL_H
#define PATROL_H

#include <stdbool.h>
#include <stdint.h>
#include "app/drive.h"
#include "app/line.h"

#define PATROL_NO_RANGE (0xFFFFU) /* sensor saw nothing */

typedef enum {
    PATROL_STATE_IDLE,
    PATROL_STATE_PATROL,
    PATROL_STATE_AVOID,
    PATROL_STATE_EDGE,
    PATROL_STATE_INVESTIGATE,
    PATROL_STATE_HOLD,
    PATROL_STATE_MANUAL,
    PATROL_STATE_COUNT
} patrol_state_e;

/* Commands from the ESP32 hub (UART) or the IR remote */
typedef enum {
    PATROL_CMD_NONE,
    PATROL_CMD_START, /* begin / resume patrolling */
    PATROL_CMD_STOP, /* stop and stay idle */
    PATROL_CMD_HOLD, /* person seen: stop and watch */
    PATROL_CMD_INVESTIGATE, /* suspicious sound: turn around slowly so the camera can look */
    PATROL_CMD_MANUAL_FORWARD,
    PATROL_CMD_MANUAL_REVERSE,
    PATROL_CMD_MANUAL_LEFT,
    PATROL_CMD_MANUAL_RIGHT,
} patrol_cmd_e;

struct patrol_input
{
    uint32_t now_ms;
    uint16_t range_front_mm;
    uint16_t range_left_mm;
    uint16_t range_right_mm;
    line_e edge; /* floor edge / tape seen by the TCRT5000s */
    patrol_cmd_e cmd;
};

struct patrol_output
{
    bool stop;
    drive_dir_e dir;
    drive_speed_e speed;
};

/* Tunables (mm / ms) */
#define PATROL_WALL_TARGET_MM (180U)
#define PATROL_WALL_BAND_MM (60U)
#define PATROL_WALL_LOST_MM (450U)
#define PATROL_WALL_SEEK_MS (3000U) /* wall lost this long: stop circling, drive straight */
#define PATROL_FRONT_BLOCKED_MM (220U)
#define PATROL_FRONT_CLEAR_MM (400U)
#define PATROL_AVOID_MAX_MS (1500U)
#define PATROL_EDGE_REVERSE_MS (400U)
#define PATROL_EDGE_TURN_MS (550U)
#define PATROL_HOLD_MS (10000U)
#define PATROL_INVESTIGATE_STEPS (8U) /* 8 x ~45 degrees = one full turn */
#define PATROL_INVESTIGATE_TURN_MS (250U)
#define PATROL_INVESTIGATE_LOOK_MS (900U)
#define PATROL_MANUAL_TIMEOUT_MS (600U)

struct patrol
{
    patrol_state_e state;
    uint32_t state_since_ms;
    uint8_t step; /* sub-step inside EDGE / INVESTIGATE */
    uint32_t step_since_ms;
    bool turn_left; /* direction chosen when entering EDGE or AVOID */
    bool wall_lost;
    uint32_t wall_lost_since_ms;
    struct patrol_output manual;
};

void patrol_init(struct patrol *p, uint32_t now_ms);
struct patrol_output patrol_step(struct patrol *p, const struct patrol_input *in);
const char *patrol_state_name(patrol_state_e s);

#endif
