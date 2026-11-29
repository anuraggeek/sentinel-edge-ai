/* Src/app/patrol.c - see patrol.h. Mirrored in docs/index.html (function patrolStep). */
#include "app/patrol.h"
#include <stddef.h>

static const char *const state_names[PATROL_STATE_COUNT] = {
    "IDLE", "PATROL", "AVOID", "EDGE", "INVESTIGATE", "HOLD", "MANUAL",
};

const char *patrol_state_name(patrol_state_e s)
{
    return (s < PATROL_STATE_COUNT) ? state_names[s] : "?";
}

static void enter(struct patrol *p, patrol_state_e s, uint32_t now)
{
    p->wall_lost = false;
    p->state = s;
    p->state_since_ms = now;
    p->step = 0;
    p->step_since_ms = now;
}

static struct patrol_output out_stop(void)
{
    const struct patrol_output o = { .stop = true,
                                     .dir = DRIVE_DIR_FORWARD,
                                     .speed = DRIVE_SPEED_SLOW };
    return o;
}

static struct patrol_output out_drive(drive_dir_e dir, drive_speed_e speed)
{
    const struct patrol_output o = { .stop = false, .dir = dir, .speed = speed };
    return o;
}

static bool edge_on_left(line_e e)
{
    return e == LINE_LEFT || e == LINE_FRONT_LEFT || e == LINE_BACK_LEFT || e == LINE_DIAGONAL_LEFT;
}

static bool edge_at_back(line_e e)
{
    return e == LINE_BACK || e == LINE_BACK_LEFT || e == LINE_BACK_RIGHT;
}

void patrol_init(struct patrol *p, uint32_t now_ms)
{
    enter(p, PATROL_STATE_IDLE, now_ms);
    p->turn_left = true;
    p->manual = out_stop();
}

/* Right-hand wall following: keeps the wall at PATROL_WALL_TARGET_MM on the right.
 * Wall lost: arc right (around a corner or into a doorway); still lost after
 * PATROL_WALL_SEEK_MS means open space, so drive straight until something is in front. */
static struct patrol_output wall_follow(struct patrol *p, const struct patrol_input *in)
{
    const uint16_t r = in->range_right_mm;
    if (r == PATROL_NO_RANGE || r > PATROL_WALL_LOST_MM) {
        if (!p->wall_lost) {
            p->wall_lost = true;
            p->wall_lost_since_ms = in->now_ms;
        }
        if (in->now_ms - p->wall_lost_since_ms > PATROL_WALL_SEEK_MS) {
            return out_drive(DRIVE_DIR_FORWARD, DRIVE_SPEED_MEDIUM);
        }
        return out_drive(DRIVE_DIR_ARCTURN_WIDE_RIGHT, DRIVE_SPEED_MEDIUM);
    }
    p->wall_lost = false;
    if (r > PATROL_WALL_TARGET_MM + PATROL_WALL_BAND_MM) {
        return out_drive(DRIVE_DIR_ARCTURN_WIDE_RIGHT, DRIVE_SPEED_MEDIUM);
    }
    if (r + PATROL_WALL_BAND_MM < PATROL_WALL_TARGET_MM) {
        return out_drive(DRIVE_DIR_ARCTURN_WIDE_LEFT, DRIVE_SPEED_MEDIUM);
    }
    return out_drive(DRIVE_DIR_FORWARD, DRIVE_SPEED_MEDIUM);
}

static bool handle_command(struct patrol *p, const struct patrol_input *in)
{
    const uint32_t now = in->now_ms;
    switch (in->cmd) {
    case PATROL_CMD_NONE:
        return false;
    case PATROL_CMD_START:
        enter(p, PATROL_STATE_PATROL, now);
        return true;
    case PATROL_CMD_STOP:
        enter(p, PATROL_STATE_IDLE, now);
        return true;
    case PATROL_CMD_HOLD:
        if (p->state != PATROL_STATE_IDLE) {
            enter(p, PATROL_STATE_HOLD, now); /* re-arms the hold timer */
        }
        return true;
    case PATROL_CMD_INVESTIGATE:
        if (p->state == PATROL_STATE_PATROL || p->state == PATROL_STATE_AVOID) {
            enter(p, PATROL_STATE_INVESTIGATE, now);
        }
        return true;
    case PATROL_CMD_MANUAL_FORWARD:
    case PATROL_CMD_MANUAL_REVERSE:
    case PATROL_CMD_MANUAL_LEFT:
    case PATROL_CMD_MANUAL_RIGHT:
    {
        static const drive_dir_e dirs[] = { DRIVE_DIR_FORWARD, DRIVE_DIR_REVERSE,
                                            DRIVE_DIR_ROTATE_LEFT, DRIVE_DIR_ROTATE_RIGHT };
        p->manual = out_drive(dirs[in->cmd - PATROL_CMD_MANUAL_FORWARD], DRIVE_SPEED_MEDIUM);
        enter(p, PATROL_STATE_MANUAL, now);
        return true;
    }
    }
    return false;
}

struct patrol_output patrol_step(struct patrol *p, const struct patrol_input *in)
{
    const uint32_t now = in->now_ms;
    handle_command(p, in);

    /* Safety first: a floor edge overrides everything except IDLE and MANUAL. */
    if (in->edge != LINE_NONE && p->state != PATROL_STATE_IDLE && p->state != PATROL_STATE_MANUAL
        && p->state != PATROL_STATE_EDGE) {
        p->turn_left = !edge_on_left(in->edge);
        enter(p, PATROL_STATE_EDGE, now);
        p->step = edge_at_back(in->edge) ? 1U : 0U; /* edge behind: skip reversing */
    }

    const uint32_t in_state = now - p->state_since_ms;
    const uint32_t in_step = now - p->step_since_ms;

    switch (p->state) {
    case PATROL_STATE_IDLE:
        return out_stop();

    case PATROL_STATE_MANUAL:
        if (in_state > PATROL_MANUAL_TIMEOUT_MS) { /* key released */
            enter(p, PATROL_STATE_IDLE, now);
            return out_stop();
        }
        return p->manual;

    case PATROL_STATE_PATROL:
        if (in->range_front_mm < PATROL_FRONT_BLOCKED_MM) {
            /* Turn away from the closer side; with a wall on the right that means left. */
            p->turn_left = in->range_left_mm >= in->range_right_mm;
            enter(p, PATROL_STATE_AVOID, now);
            return out_drive(p->turn_left ? DRIVE_DIR_ROTATE_LEFT : DRIVE_DIR_ROTATE_RIGHT,
                             DRIVE_SPEED_MEDIUM);
        }
        return wall_follow(p, in);

    case PATROL_STATE_AVOID:
        if (in->range_front_mm > PATROL_FRONT_CLEAR_MM || in_state > PATROL_AVOID_MAX_MS) {
            enter(p, PATROL_STATE_PATROL, now);
            return wall_follow(p, in);
        }
        return out_drive(p->turn_left ? DRIVE_DIR_ROTATE_LEFT : DRIVE_DIR_ROTATE_RIGHT,
                         DRIVE_SPEED_MEDIUM);

    case PATROL_STATE_EDGE:
        if (p->step == 0U) {
            if (in_step < PATROL_EDGE_REVERSE_MS) {
                return out_drive(DRIVE_DIR_REVERSE, DRIVE_SPEED_MEDIUM);
            }
            p->step = 1U;
            p->step_since_ms = now;
        }
        if (now - p->step_since_ms < PATROL_EDGE_TURN_MS) {
            return out_drive(p->turn_left ? DRIVE_DIR_ROTATE_LEFT : DRIVE_DIR_ROTATE_RIGHT,
                             DRIVE_SPEED_MEDIUM);
        }
        enter(p, PATROL_STATE_PATROL, now);
        return wall_follow(p, in);

    case PATROL_STATE_INVESTIGATE:
    {
        /* Turn ~45 degrees, stop and let the camera look, repeat for a full circle. */
        const uint32_t phase = PATROL_INVESTIGATE_TURN_MS + PATROL_INVESTIGATE_LOOK_MS;
        if (in_step >= phase) {
            p->step++;
            p->step_since_ms = now;
        }
        if (p->step >= PATROL_INVESTIGATE_STEPS) {
            enter(p, PATROL_STATE_PATROL, now);
            return wall_follow(p, in);
        }
        if (now - p->step_since_ms < PATROL_INVESTIGATE_TURN_MS) {
            return out_drive(DRIVE_DIR_ROTATE_LEFT, DRIVE_SPEED_SLOW);
        }
        return out_stop();
    }

    case PATROL_STATE_HOLD:
        if (in_state > PATROL_HOLD_MS) {
            enter(p, PATROL_STATE_PATROL, now);
            return wall_follow(p, in);
        }
        return out_stop();

    case PATROL_STATE_COUNT:
        break;
    }
    return out_stop();
}
